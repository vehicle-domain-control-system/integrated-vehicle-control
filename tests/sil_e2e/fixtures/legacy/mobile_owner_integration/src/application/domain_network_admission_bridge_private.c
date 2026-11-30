#include "domain_network_admission_bridge_private.h"

#include <string.h>

static DomainNetworkAdmissionBridgePrivate_t *g_boundBridge;

static DomainNetworkAdmissionBridgePrivate_Status_t Bridge_Invalidate(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    DomainRequestCoordinator_AdmissionInvalidation_t reason)
{
    DomainRequestCoordinator_Status_t status;

    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled)
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_NOT_INITIALIZED;
    }
    status = DomainRequestCoordinator_InvalidateAdmissionContext(
        bridge->coordinator, reason);
    (void)memset(&bridge->currentContext, 0,
                 sizeof(bridge->currentContext));
    bridge->contextValid = false;
    bridge->requestCaptured = false;
    bridge->connectionCaptured = false;
    bridge->proximityCaptured = false;
    bridge->receivingDevice = 0U;
    bridge->receivingSession = 0U;
    (void)memset(&bridge->receivedConnection, 0,
                 sizeof(bridge->receivedConnection));
    (void)memset(&bridge->receivedProximity, 0,
                 sizeof(bridge->receivedProximity));
    return (status == DOMAIN_REQUEST_COORDINATOR_OK)
               ? DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK
               : DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_REJECTED;
}

static uint32_t Bridge_NextRevision(
    DomainNetworkAdmissionBridgePrivate_t *bridge)
{
    bridge->nextContextRevision += 1U;
    if (bridge->nextContextRevision == 0U)
    {
        bridge->nextContextRevision = 1U;
    }
    return bridge->nextContextRevision;
}

static bool Bridge_SameSecurityContext(
    const DomainRequestCoordinator_ContextSnapshot_t *left,
    const DomainRequestCoordinator_ContextSnapshot_t *right)
{
    return (left->deviceContextId == right->deviceContextId) &&
           (left->sessionId == right->sessionId) &&
           (left->portEpoch == right->portEpoch) &&
           (left->networkBootId == right->networkBootId) &&
           (left->linkUp == right->linkUp) &&
           (left->registrationVerified == right->registrationVerified) &&
           (left->registered == right->registered) &&
           (left->connectionVerified == right->connectionVerified) &&
           (left->connected == right->connected) &&
           (left->sessionVerified == right->sessionVerified) &&
           (left->p6AuthorizationVerified ==
            right->p6AuthorizationVerified);
}

static NetStatus Bridge_MapCoordinatorStatus(
    DomainRequestCoordinator_Status_t status)
{
    switch (status)
    {
        case DOMAIN_REQUEST_COORDINATOR_OK:
            return NET_OK;
        case DOMAIN_REQUEST_COORDINATOR_CAPACITY_EXCEEDED:
            return NET_NO_CAPACITY;
        case DOMAIN_REQUEST_COORDINATOR_INVALID_ARGUMENT:
            return NET_INVALID_ARGUMENT;
        case DOMAIN_REQUEST_COORDINATOR_NOT_INITIALIZED:
            return NET_NOT_CONFIGURED;
        default:
            return NET_HOLD;
    }
}

static DomainIf_Status_t Bridge_CaptureRequest(
    const DomainIf_MobileRequest_t *request)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = g_boundBridge;

    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        !bridge->inOwnerCall || (request == NULL) ||
        bridge->requestCaptured)
    {
        return DOMAIN_IF_NOT_AVAILABLE;
    }
    bridge->capturedRequest = *request;
    bridge->requestCaptured = true;
    return DOMAIN_IF_OK;
}

static DomainIf_Status_t Bridge_CaptureConnection(
    DeviceContextId_t device, const DigitalKeyConnectionState_t *connection)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = g_boundBridge;
    DomainIf_Status_t status;
    if ((bridge == NULL) || !bridge->enabled || !bridge->inOwnerCall ||
        (connection == NULL) || bridge->connectionCaptured ||
        (device == 0U) || (device != bridge->receivingDevice) ||
        (connection->sessionId != bridge->receivingSession))
        return DOMAIN_IF_NOT_AVAILABLE;
    if (bridge->connectionOwner != NULL)
    {
        status = bridge->connectionOwner(device, connection);
        if (status != DOMAIN_IF_OK) return status;
    }
    bridge->receivedConnection = *connection;
    bridge->connectionCaptured = true;
    return DOMAIN_IF_OK;
}

static DomainIf_Status_t Bridge_CaptureProximity(
    DeviceContextId_t device, const ProximityInput_t *proximity)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = g_boundBridge;
    DomainIf_Status_t status;
    if ((bridge == NULL) || !bridge->enabled || !bridge->inOwnerCall ||
        (proximity == NULL) || !bridge->connectionCaptured ||
        bridge->proximityCaptured || (device != bridge->receivingDevice))
        return DOMAIN_IF_NOT_AVAILABLE;
    if (bridge->proximityOwner != NULL)
    {
        status = bridge->proximityOwner(device, proximity);
        if (status != DOMAIN_IF_OK) return status;
    }
    bridge->receivedProximity = *proximity;
    bridge->proximityCaptured = true;
    return DOMAIN_IF_OK;
}

static NetStatus Bridge_AcceptContext(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    const NetUpperUartDelivery *delivery,
    const NetUpperDelivery *metadata)
{
    DomainRequestCoordinator_ContextSnapshot_t snapshot;
    const NetWireMContext *wireContext;
    DomainRequestCoordinator_Status_t status;
    uint32_t observedAtMs;

    if (!bridge->connectionCaptured || !bridge->proximityCaptured ||
        (bridge->getContextEvidence == NULL) ||
        (bridge->mapNetworkTime == NULL) ||
        (delivery->port_epoch == 0U) ||
        (metadata->capture.port_epoch != delivery->port_epoch) ||
        !metadata->capture.timestamp_known ||
        !bridge->mapNetworkTime(bridge->providerContext,
                                metadata->capture.captured_at_ms,
                                &observedAtMs))
    {
        (void)Bridge_Invalidate(
            bridge,
            DOMAIN_REQUEST_ADMISSION_INVALIDATION_AUTHORIZATION_REVOKED);
        return NET_HOLD;
    }
    wireContext = &delivery->message.data.m_context;
    (void)memset(&snapshot, 0, sizeof(snapshot));
    if (!bridge->getContextEvidence(bridge->providerContext,
                                    wireContext->device_context_id,
                                    wireContext->session_id,
                                    &snapshot))
    {
        (void)Bridge_Invalidate(
            bridge,
            DOMAIN_REQUEST_ADMISSION_INVALIDATION_AUTHORIZATION_REVOKED);
        return NET_HOLD;
    }
    snapshot.deviceContextId = wireContext->device_context_id;
    snapshot.sessionId = wireContext->session_id;
    snapshot.portEpoch = delivery->port_epoch;
    snapshot.networkBootId = bridge->networkBootId;
    snapshot.observedAtMs = observedAtMs;
    snapshot.timestampKnown = true;
    if (!bridge->contextValid ||
        !Bridge_SameSecurityContext(&bridge->currentContext, &snapshot))
    {
        snapshot.contextRevision = Bridge_NextRevision(bridge);
    }
    else
    {
        snapshot.contextRevision =
            bridge->currentContext.contextRevision;
    }
    status = DomainRequestCoordinator_UpdateAdmissionContext(
        bridge->coordinator, &snapshot);
    if (status != DOMAIN_REQUEST_COORDINATOR_OK)
    {
        bridge->contextValid = false;
        return NET_HOLD;
    }
    bridge->currentContext = snapshot;
    bridge->contextValid = true;
    return NET_OK;
}

static NetStatus Bridge_DeliverRequest(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    const NetUpperUartDelivery *delivery,
    const NetUpperDelivery *metadata)
{
    const NetWireMRequest *wireRequest =
        &delivery->message.data.m_request;
    DomainRequestCoordinator_AdmissionEvidence_t evidence;
    DomainRequestCoordinator_Status_t status;
    uint32_t capturedAtMs;
    uint32_t nowMs;
    NetStatus delegateStatus;

    if (!bridge->contextValid ||
        !bridge->currentContext.p6AuthorizationVerified ||
        (wireRequest->device_context_id !=
         bridge->currentContext.deviceContextId) ||
        (wireRequest->session_id != bridge->currentContext.sessionId) ||
        (delivery->port_epoch != bridge->currentContext.portEpoch) ||
        (metadata->capture.port_epoch != delivery->port_epoch) ||
        !metadata->capture.timestamp_known ||
        (bridge->mapNetworkTime == NULL) ||
        (bridge->getNowMs == NULL) ||
        !bridge->mapNetworkTime(bridge->providerContext,
                                metadata->capture.captured_at_ms,
                                &capturedAtMs) ||
        !bridge->getNowMs(bridge->providerContext, &nowMs))
    {
        return NET_HOLD;
    }

    bridge->requestCaptured = false;
    delegateStatus = bridge->delegate.uart(
        bridge->delegate.context, delivery, metadata);
    if ((delegateStatus != NET_OK) || !bridge->requestCaptured)
    {
        bridge->requestCaptured = false;
        return (delegateStatus == NET_OK) ? NET_HOLD : delegateStatus;
    }

    (void)memset(&evidence, 0, sizeof(evidence));
    evidence.deviceContextId = bridge->capturedRequest.deviceContextId;
    evidence.sessionId = bridge->capturedRequest.context.sessionId;
    evidence.portEpoch = delivery->port_epoch;
    evidence.contextRevision = bridge->currentContext.contextRevision;
    evidence.networkBootId = bridge->networkBootId;
    evidence.linkSequence = delivery->message.sequence;
    evidence.capturedAtMs = capturedAtMs;
    evidence.timestampKnown = true;
    evidence.p6AuthorizationVerified = true;
    status = DomainRequestCoordinator_EnqueueWithAdmissionEvidence(
        bridge->coordinator, &bridge->capturedRequest, &evidence, nowMs);
    bridge->requestCaptured = false;
    if (status == DOMAIN_REQUEST_COORDINATOR_OK)
    {
        bridge->requestDeliveryCount += 1U;
    }
    return Bridge_MapCoordinatorStatus(status);
}

static NetStatus Bridge_Uart(
    void *context,
    const NetUpperUartDelivery *delivery,
    const NetUpperDelivery *metadata)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge =
        (DomainNetworkAdmissionBridgePrivate_t *)context;
    NetStatus status;

    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        (delivery == NULL) || (metadata == NULL) ||
        (bridge->delegate.uart == NULL) || bridge->inOwnerCall)
    {
        return NET_INVALID_ARGUMENT;
    }
    bridge->inOwnerCall = true;
    if ((delivery->message.link == NET_WIRE_UART_M) &&
        (delivery->message.type == 0x10U))
    {
        status = Bridge_DeliverRequest(bridge, delivery, metadata);
    }
    else
    {
        if ((delivery->message.link == NET_WIRE_UART_M) &&
            (delivery->message.type == 0x01U))
        {
            bridge->receivingDevice = delivery->message.data.m_context.device_context_id;
            bridge->receivingSession = delivery->message.data.m_context.session_id;
            bridge->connectionCaptured = false;
            bridge->proximityCaptured = false;
        }
        status = bridge->delegate.uart(
            bridge->delegate.context, delivery, metadata);
        if ((status == NET_OK) &&
            (delivery->message.link == NET_WIRE_UART_M) &&
            (delivery->message.type == 0x01U))
        {
            status = Bridge_AcceptContext(bridge, delivery, metadata);
        }
        else if ((delivery->message.link == NET_WIRE_UART_M) &&
                 (delivery->message.type == 0x01U))
        {
            (void)Bridge_Invalidate(bridge,
                DOMAIN_REQUEST_ADMISSION_INVALIDATION_AUTHORIZATION_REVOKED);
        }
    }
    bridge->inOwnerCall = false;
    return status;
}

static NetStatus Bridge_Rear(
    void *context,
    const NetUpperRear *rear,
    const NetUpperDelivery *metadata)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = context;
    return (bridge->delegate.rear == NULL)
               ? NET_HOLD
               : bridge->delegate.rear(
                     bridge->delegate.context, rear, metadata);
}

static NetStatus Bridge_Can(
    void *context,
    const NetUpperCanMessage *message,
    const NetUpperDelivery *metadata)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = context;
    return (bridge->delegate.can == NULL)
               ? NET_HOLD
               : bridge->delegate.can(
                     bridge->delegate.context, message, metadata);
}

static NetStatus Bridge_HeldCan(
    void *context,
    const NetUpperCanMessage *message,
    const NetUpperDelivery *metadata)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = context;
    return (bridge->delegate.held_can == NULL)
               ? NET_HOLD
               : bridge->delegate.held_can(
                     bridge->delegate.context, message, metadata);
}

static NetStatus Bridge_HeldUart(
    void *context,
    const NetUpperUartDelivery *delivery,
    const NetUpperDelivery *metadata)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = context;
    return (bridge->delegate.held_uart == NULL)
               ? NET_HOLD
               : bridge->delegate.held_uart(
                     bridge->delegate.context, delivery, metadata);
}

DomainNetworkAdmissionBridgePrivate_Status_t
DomainNetworkAdmissionBridgePrivate_Init(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    DomainRequestCoordinator_t *coordinator,
    uint32_t networkBootId,
    DomainNetworkAdmissionBridgePrivate_ContextProvider_t getContextEvidence,
    DomainNetworkAdmissionBridgePrivate_TimeMap_t mapNetworkTime,
    DomainNetworkAdmissionBridgePrivate_NowProvider_t getNowMs,
    void *providerContext)
{
    if ((bridge == NULL) || (coordinator == NULL) ||
        (networkBootId == 0U) || (getContextEvidence == NULL) ||
        (mapNetworkTime == NULL) || (getNowMs == NULL))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_INVALID_ARGUMENT;
    }
    (void)memset(bridge, 0, sizeof(*bridge));
    bridge->coordinator = coordinator;
    bridge->networkBootId = networkBootId;
    bridge->getContextEvidence = getContextEvidence;
    bridge->mapNetworkTime = mapNetworkTime;
    bridge->getNowMs = getNowMs;
    bridge->providerContext = providerContext;
    bridge->initialized = true;
    bridge->enabled = true;
    return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK;
}

bool DomainNetworkAdmissionBridgePrivate_IsEnabled(
    const DomainNetworkAdmissionBridgePrivate_t *bridge)
{
    return (bridge != NULL) && bridge->initialized && bridge->enabled;
}

DomainNetworkAdmissionBridgePrivate_Status_t
DomainNetworkAdmissionBridgePrivate_BindApi(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    NetDomainC2Api *api)
{
    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        (api == NULL))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_INVALID_ARGUMENT;
    }
    if ((g_boundBridge != NULL) && (g_boundBridge != bridge))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_ALREADY_BOUND;
    }
    g_boundBridge = bridge;
    if (api->RxDigitalKeyConnection != Bridge_CaptureConnection)
        bridge->connectionOwner = api->RxDigitalKeyConnection;
    if (api->RxProximity != Bridge_CaptureProximity)
        bridge->proximityOwner = api->RxProximity;
    api->RxDigitalKeyConnection = Bridge_CaptureConnection;
    api->RxProximity = Bridge_CaptureProximity;
    api->RxMobileRequest = Bridge_CaptureRequest;
    return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK;
}

NetUpperOwner DomainNetworkAdmissionBridgePrivate_WrapOwner(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    NetUpperOwner delegate)
{
    NetUpperOwner owner;

    (void)memset(&owner, 0, sizeof(owner));
    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        (delegate.uart == NULL))
    {
        return owner;
    }
    bridge->delegate = delegate;
    owner.context = bridge;
    owner.rear = Bridge_Rear;
    owner.can = Bridge_Can;
    owner.uart = Bridge_Uart;
    owner.held_can = Bridge_HeldCan;
    owner.held_uart = Bridge_HeldUart;
    return owner;
}

DomainNetworkAdmissionBridgePrivate_Status_t
DomainNetworkAdmissionBridgePrivate_OnLinkDown(
    DomainNetworkAdmissionBridgePrivate_t *bridge)
{
    return Bridge_Invalidate(
        bridge, DOMAIN_REQUEST_ADMISSION_INVALIDATION_LINK_DOWN);
}

DomainNetworkAdmissionBridgePrivate_Status_t
DomainNetworkAdmissionBridgePrivate_OnPortEpochChanged(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    uint64_t newPortEpoch)
{
    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        (newPortEpoch == 0U))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_INVALID_ARGUMENT;
    }
    if (bridge->contextValid &&
        (newPortEpoch == bridge->currentContext.portEpoch))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK;
    }
    return Bridge_Invalidate(
        bridge, DOMAIN_REQUEST_ADMISSION_INVALIDATION_PORT_EPOCH_CHANGED);
}

DomainNetworkAdmissionBridgePrivate_Status_t
DomainNetworkAdmissionBridgePrivate_OnNetworkBootChanged(
    DomainNetworkAdmissionBridgePrivate_t *bridge,
    uint32_t newNetworkBootId)
{
    DomainNetworkAdmissionBridgePrivate_Status_t status;

    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        (newNetworkBootId == 0U))
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_INVALID_ARGUMENT;
    }
    if (newNetworkBootId == bridge->networkBootId)
    {
        return DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK;
    }
    status = Bridge_Invalidate(
        bridge, DOMAIN_REQUEST_ADMISSION_INVALIDATION_NETWORK_BOOT_CHANGED);
    bridge->networkBootId = newNetworkBootId;
    return status;
}

void DomainNetworkAdmissionBridgePrivate_ResetBinding(void)
{
    g_boundBridge = NULL;
}

DomainIf_Status_t DomainIf_ValidatePassiveQueryContext(
    DeviceContextId_t deviceContextId,
    SessionId_t sessionId)
{
    DomainNetworkAdmissionBridgePrivate_t *bridge = g_boundBridge;
    DomainRequestCoordinator_ContextSnapshot_t evidence;

    if ((deviceContextId == 0U) || (sessionId == 0U))
    {
        return DOMAIN_IF_INVALID_ARGUMENT;
    }
    if ((bridge == NULL) || !bridge->initialized || !bridge->enabled ||
        !bridge->contextValid || (bridge->getContextEvidence == NULL))
    {
        return DOMAIN_IF_NOT_AVAILABLE;
    }
    if ((bridge->currentContext.deviceContextId != deviceContextId) ||
        (bridge->currentContext.sessionId != sessionId))
    {
        return DOMAIN_IF_REJECTED;
    }

    (void)memset(&evidence, 0, sizeof(evidence));
    if (!bridge->getContextEvidence(bridge->providerContext,
                                    deviceContextId,
                                    sessionId,
                                    &evidence) ||
        !evidence.linkUp || !evidence.registrationVerified ||
        !evidence.registered || !evidence.connectionVerified ||
        !evidence.connected || !evidence.sessionVerified ||
        !evidence.p6AuthorizationVerified)
    {
        return DOMAIN_IF_REJECTED;
    }
    return DOMAIN_IF_OK;
}



/* Reuse the existing real Network decoder/Domain inbox fixture. */
#include "domain_network_admission_bridge_private.h"
#define DOMAIN_NETWORK_ADMISSION_BRIDGE_HOST_H
#define DomainNetworkAdmissionBridgeHost_t DomainNetworkAdmissionBridgePrivate_t
#define DomainNetworkAdmissionBridgeHost_Init DomainNetworkAdmissionBridgePrivate_Init
#define DomainNetworkAdmissionBridgeHost_BindApi DomainNetworkAdmissionBridgePrivate_BindApi
#define DomainNetworkAdmissionBridgeHost_WrapOwner DomainNetworkAdmissionBridgePrivate_WrapOwner
#define DomainNetworkAdmissionBridgeHost_OnLinkDown DomainNetworkAdmissionBridgePrivate_OnLinkDown
#define DomainNetworkAdmissionBridgeHost_OnPortEpochChanged DomainNetworkAdmissionBridgePrivate_OnPortEpochChanged
#define DomainNetworkAdmissionBridgeHost_OnNetworkBootChanged DomainNetworkAdmissionBridgePrivate_OnNetworkBootChanged
#define DomainNetworkAdmissionBridgeHost_ResetBinding DomainNetworkAdmissionBridgePrivate_ResetBinding
#define DOMAIN_NETWORK_ADMISSION_BRIDGE_HOST_OK DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK
#define main ExistingPrivateBridgeMain
#include "test_domain_network_admission_bridge.c"
#undef main
#include "uart_m_codec.h"
#include "uart_m_frame.h"

static int EspContext(NetUpperUartDelivery *out)
{
    uart_m_message_t message = {0};
    uint8_t payload[UART_M_MAX_PAYLOAD_SIZE];
    size_t size;
    memset(out, 0, sizeof(*out));
    message.type = UART_M_TYPE_CONTEXT;
    message.body.context.context.device_context_id = TEST_DEVICE;
    message.body.context.context.session_id = TEST_SESSION;
    message.body.context.registration = UART_M_TRI_YES;
    message.body.context.connection = UART_M_TRI_YES;
    message.body.context.app_active = UART_M_TRI_YES;
    message.body.context.registration_connection_age_ms = 17U;
    message.body.context.registration_connection_update_sequence = 8U;
    message.body.context.proximity_validity = UART_M_VALIDITY_VALID;
    CHECK(uart_m_codec_encode(&message, payload, sizeof(payload), &size) == UART_M_CODEC_OK);
    CHECK(uart_m_frame_encode(UART_M_TYPE_CONTEXT, 1U, payload, size,
        out->frame.bytes, sizeof(out->frame.bytes), &out->frame.length) == UART_M_FRAME_STATUS_OK);
    CHECK(net_upper_uart_decode(NET_WIRE_CANDIDATE_ONLY, NET_WIRE_UART_M,
        NET_WIRE_UPLINK, &out->frame, &out->message) == NET_WIRE_OK);
    out->port_epoch = TEST_PORT_EPOCH;
    return 0;
}

int main(int argc, char **argv)
{
    NetDomainC2Api api;
    NetUpperUartDelivery context;
    NetUpperDelivery metadata;
    bool p6 = !(argc > 1 && strcmp(argv[1], "p6_absent") == 0);
    if (argc == 2 && strcmp(argv[1], "copy") != 0 &&
        strcmp(argv[1], "p6_absent") != 0)
        return ExistingPrivateBridgeMain(argc, argv);
    CHECK(TestStart(p6, 100U) == 0);
    api = g_adapter.api;
    api.RxDigitalKeyConnection = NULL;
    api.RxProximity = NULL;
    CHECK(DomainNetworkAdmissionBridgePrivate_BindApi(&g_bridge, &api) ==
          DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK);
    g_adapter.api = api;
    CHECK(api.RxDigitalKeyConnection != NULL && api.RxProximity != NULL);
    CHECK(EspContext(&context) == 0);
    metadata = TestMetadata(TEST_PORT_EPOCH, 100U, true);
    if (!p6)
    {
        CHECK(g_owner.uart(g_owner.context, &context, &metadata) == NET_HOLD);
        CHECK(!g_bridge.contextValid);
        CHECK(g_coordinator.inboxCount == 0U);
        puts("context_owner_without_p6: PASS");
        return 0;
    }
    CHECK(g_owner.uart(g_owner.context, &context, &metadata) == NET_OK);
    CHECK(g_bridge.connectionCaptured && g_bridge.proximityCaptured);
    CHECK(g_bridge.receivedConnection.sessionId == TEST_SESSION);
    CHECK(g_bridge.receivedConnection.meta.ageMs == 17U);
    CHECK(g_bridge.receivedConnection.meta.updateSequence == 8U);
    CHECK(g_bridge.contextValid);
    CHECK(TestDeliverRequest(TEST_DEVICE, TEST_SESSION, 77U, TEST_PORT_EPOCH,
                             2U, 100U, true) == NET_OK);
    CHECK(g_coordinator.inboxCount == 1U);
    CHECK(g_coordinator.inbox[0].request.meta.quality == DATA_QUALITY_NO_DATA);
    CHECK(g_coordinator.inbox[0].request.meta.ageMs == UINT32_MAX);
    CHECK(DomainNetworkAdmissionBridgePrivate_OnLinkDown(&g_bridge) ==
          DOMAIN_NETWORK_ADMISSION_BRIDGE_PRIVATE_OK);
    CHECK(!g_bridge.contextValid && !g_bridge.connectionCaptured);
    CHECK(g_coordinator.inboxCount == 0U);
    puts("context_owner_copy_request_handoff_linkdown: PASS");
    return 0;
}

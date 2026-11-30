#ifndef DOMAIN_REQUEST_COORDINATOR_H
#define DOMAIN_REQUEST_COORDINATOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "command_manager.h"
#include "result_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Single-owner, non-ISR coordinator for MOBILE Door Lock/Unlock requests.
 * Authentication/state providers must return verified snapshots; absence of
 * either provider is fail-closed. Network callbacks are integration ports,
 * not implementations of a CAN/UART transport.
 */

typedef enum
{
    DOMAIN_REQUEST_COORDINATOR_OK = 0,
    DOMAIN_REQUEST_COORDINATOR_DUPLICATE,
    DOMAIN_REQUEST_COORDINATOR_REJECTED,
    DOMAIN_REQUEST_COORDINATOR_UNAVAILABLE,
    DOMAIN_REQUEST_COORDINATOR_UNSUPPORTED,
    DOMAIN_REQUEST_COORDINATOR_INVALID_ARGUMENT,
    DOMAIN_REQUEST_COORDINATOR_NOT_INITIALIZED,
    DOMAIN_REQUEST_COORDINATOR_CAPACITY_EXCEEDED,
    DOMAIN_REQUEST_COORDINATOR_ID_CONFLICT,
    DOMAIN_REQUEST_COORDINATOR_TRANSPORT_FAILED,
    DOMAIN_REQUEST_COORDINATOR_INTERNAL_ERROR
} DomainRequestCoordinator_Status_t;

typedef bool (*DomainRequestCoordinator_ContextProvider_t)(
    void *context,
    const DomainIf_MobileRequest_t *request,
    uint32_t nowMs,
    RequestManager_AuthContext_t *outAuth,
    RequestManager_Context_t *outVehicleContext,
    RequestManager_Policy_t *outPolicy);

typedef bool (*DomainRequestCoordinator_TransportAvailable_t)(void *context);

typedef DomainIf_Status_t (*DomainRequestCoordinator_SubmitDoorCommand_t)(
    void *context,
    const DomainIf_BcmDoorCommand_t *command);

typedef DomainIf_Status_t (*DomainRequestCoordinator_PublishResult_t)(
    void *context,
    const DomainIf_MobileRequestResult_t *result);

typedef bool (*DomainRequestCoordinator_TimeProvider_t)(
    void *context,
    uint32_t *outNowMs);

typedef struct
{
    DomainRequestCoordinator_ContextProvider_t getContext;
    DomainRequestCoordinator_TransportAvailable_t isCommandTransportAvailable;
    DomainRequestCoordinator_SubmitDoorCommand_t submitDoorCommand;
    DomainRequestCoordinator_PublishResult_t publishResult;
    void *context;
} DomainRequestCoordinator_Ports_t;

typedef struct
{
    bool inUse;
    ResultManager_RequestKey_t request;
    bool hasCommand;
    DomainCommandId_t commandId;
} DomainRequestCoordinator_Track_t;

typedef struct
{
    CommandManager_t commandManager;
    ResultManager_t resultManager;
    DomainRequestCoordinator_Track_t *tracks;
    size_t trackCapacity;
    DomainRequestCoordinator_Ports_t ports;
    uint32_t submissionFailureCount;
    DomainIf_Status_t lastSubmissionStatus;
    DomainIf_Status_t lastPublishStatus;
    bool initialized;
} DomainRequestCoordinator_t;

DomainRequestCoordinator_Status_t DomainRequestCoordinator_Init(
    DomainRequestCoordinator_t *coordinator,
    CommandManager_Slot_t *commandSlots,
    size_t commandCapacity,
    ResultManager_Slot_t *resultSlots,
    size_t resultCapacity,
    DomainRequestCoordinator_Track_t *tracks,
    size_t trackCapacity,
    DomainCommandId_t firstCommandId,
    const ResultManager_Policy_t *resultPolicy,
    const DomainRequestCoordinator_Ports_t *ports);

DomainRequestCoordinator_Status_t DomainRequestCoordinator_HandleMobileRequest(
    DomainRequestCoordinator_t *coordinator,
    const DomainIf_MobileRequest_t *request,
    uint32_t nowMs);

DomainRequestCoordinator_Status_t DomainRequestCoordinator_HandleBcmResult(
    DomainRequestCoordinator_t *coordinator,
    const DomainIf_BcmCommandResult_t *result,
    uint32_t nowMs);

DomainRequestCoordinator_Status_t DomainRequestCoordinator_Poll(
    DomainRequestCoordinator_t *coordinator,
    uint32_t nowMs,
    size_t *outTimeoutCount);

/*
 * Optional C2 ingress binding. Configure only in the serialized Domain owner
 * before Network ingress. It does not enable a Network transport.
 */
DomainRequestCoordinator_Status_t DomainRequestCoordinator_BindIngress(
    DomainRequestCoordinator_t *coordinator,
    DomainRequestCoordinator_TimeProvider_t getNowMs,
    void *timeContext);

#ifdef __cplusplus
}
#endif

#endif /* DOMAIN_REQUEST_COORDINATOR_H */

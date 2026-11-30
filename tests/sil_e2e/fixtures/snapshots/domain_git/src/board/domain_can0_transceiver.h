#ifndef DOMAIN_CAN0_TRANSCEIVER_H
#define DOMAIN_CAN0_TRANSCEIVER_H

#include <stdbool.h>

typedef enum
{
    DOMAIN_CAN0_TRANSCEIVER_MODE_UNKNOWN = 0,
    DOMAIN_CAN0_TRANSCEIVER_MODE_STANDBY,
    DOMAIN_CAN0_TRANSCEIVER_MODE_NORMAL
} DomainCan0Transceiver_Mode_t;

typedef enum
{
    DOMAIN_CAN0_TRANSCEIVER_NOT_INITIALIZED = 0,
    DOMAIN_CAN0_TRANSCEIVER_REQUEST_ACCEPTED
} DomainCan0Transceiver_Status_t;

DomainCan0Transceiver_Status_t DomainCan0Transceiver_InitAfterPort(void);
DomainCan0Transceiver_Status_t DomainCan0Transceiver_RequestStandby(void);
DomainCan0Transceiver_Status_t DomainCan0Transceiver_RequestNormal(void);
bool DomainCan0Transceiver_IsControlAvailable(void);
DomainCan0Transceiver_Mode_t DomainCan0Transceiver_GetLastRequestedMode(void);

#endif /* DOMAIN_CAN0_TRANSCEIVER_H */

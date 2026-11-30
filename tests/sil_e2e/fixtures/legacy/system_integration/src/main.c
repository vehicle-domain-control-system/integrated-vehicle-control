/*==================================================================================================
* Project : RTD AUTOSAR 4.9
* Platform : CORTEXM
* Peripheral : S32K3XX
* Dependencies : none
*
* Autosar Version : 4.9.0
* Autosar Revision : ASR_REL_4_9_REV_0000
* Autosar Conf.Variant :
* SW Version : 7.0.1
* Build Version : S32K3_RTD_7_0_1_D2602_ASR_REL_4_9_REV_0000_20260206
*
* Copyright 2020 - 2026 NXP
*
* NXP Confidential and Proprietary. This software is owned or controlled by NXP and may only be
*   used strictly in accordance with the applicable license terms. By expressly
*   accepting such terms or by downloading, installing, activating and/or otherwise
*   using the software, you are agreeing that you have read, and that you agree to
*   comply with and are bound by, such license terms. If you do not agree to be
*   bound by the applicable license terms, then you may not retain, install,
*   activate or otherwise use the software.
==================================================================================================*/

/**
*   @file main.c
*
*   @addtogroup main_module main module documentation
*   @{
*/

#ifdef __cplusplus
extern "C"{
#endif

/* Including necessary configuration files. */
#include "Mcal.h"
#include "Clock_Ip.h"
#include "Clock_Ip_Cfg.h"
#include "Siul2_Port_Ip.h"
#include "Siul2_Port_Ip_Cfg.h"
#include "IntCtrl_Ip.h"
#include "IntCtrl_Ip_Cfg.h"
#include "domain_can0_transceiver.h"
#include "domain_network_bringup.h"
#include "domain_network_bootstrap.h"
#include "domain_uart_diagnostic_bootstrap.h"
#include "domain_application_entry.h"
#include "domain_network_transition_binding.h"
#include "network/app/net_if_entry.h"
#include "net_domain_board.h"

typedef enum
{
    DOMAIN_LOCAL_BOOTSTRAP_RESET = 0,
    DOMAIN_LOCAL_BOOTSTRAP_CLOCK_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_PORT_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_CAN0_TRANSCEIVER_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BRINGUP_INIT_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BRINGUP_STANDBY_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BOOTSTRAP_INIT_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_INTCTRL_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_APPLICATION_INIT_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_APPLICATION_NOT_READY,
    DOMAIN_LOCAL_BOOTSTRAP_RUNTIME_UNAVAILABLE,
    DOMAIN_LOCAL_BOOTSTRAP_NETWORK_INIT_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_UART_DIAGNOSTIC_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_TIME_FAILED,
    DOMAIN_LOCAL_BOOTSTRAP_RUNNING,
    DOMAIN_LOCAL_BOOTSTRAP_POLL_FAILED
} DomainLocalBootstrapState_t;

typedef enum
{
    DOMAIN_LOCAL_NETWORK_RESET = 0,
    DOMAIN_LOCAL_NETWORK_BINDING_REGISTERED,
    DOMAIN_LOCAL_NETWORK_DEFERRED_HARDWARE_GATE,
    DOMAIN_LOCAL_NETWORK_INITIALIZING,
    DOMAIN_LOCAL_NETWORK_PREPARED_NORMAL_BLOCKED,
    DOMAIN_LOCAL_NETWORK_ACTIVE,
    DOMAIN_LOCAL_NETWORK_INIT_FAILED,
    DOMAIN_LOCAL_NETWORK_TIME_FAILED,
    DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_RUNNING,
    DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_FAILED
} DomainLocalNetworkState_t;

/*
 * Local bring-up safety gate. FlexCAN0/LPUART0 pin mux is generated, but the
 * transceiver Enable/STB and physical board contract remain unverified. Keep
 * the complete product call path compiled, but do not let Net_Init() start the
 * peripherals until those board settings are formally confirmed.
 */
static const volatile bool g_domainLocalNetworkHardwareReady = false;

/*
 * Explicit bench-test approval. These values are diagnostic-only and are not
 * Production identity or scheduling policy. Keep approval false by default.
 */
static const volatile bool g_domainLocalUartDiagnosticApproved = false;
#define DOMAIN_LOCAL_UART_DIAGNOSTIC_BOOT_ID       (1U)
#define DOMAIN_LOCAL_UART_DIAGNOSTIC_PORT_EPOCH    (1ULL)
#define DOMAIN_LOCAL_UART_DIAGNOSTIC_INTERVAL_MS   (250U)

/* Bootstrap-owned, zero-initialized Coordinator context. */
static DomainNetworkBringup_t g_domainLocalNetworkBringup = {0};
static DomainNetworkBootstrap_t g_domainLocalNetworkBootstrap = {0};
static DomainUartDiagnosticBootstrap_t g_domainLocalUartDiagnostic = {0};

volatile int exit_code = 0;
/* Local Debug_FLASH diagnostics only; these are not Production public APIs. */
volatile DomainLocalBootstrapState_t g_domainLocalBootstrapState =
    DOMAIN_LOCAL_BOOTSTRAP_RESET;
volatile Clock_Ip_StatusType g_domainLocalClockStatus = CLOCK_IP_ERROR;
volatile Siul2_Port_Ip_PortStatusType g_domainLocalPortStatus =
    SIUL2_PORT_ERROR;
volatile DomainCan0Transceiver_Status_t g_domainLocalCan0TransceiverStatus =
    DOMAIN_CAN0_TRANSCEIVER_NOT_INITIALIZED;
volatile DomainNetworkBringup_Status_t g_domainLocalNetworkBringupStatus =
    DOMAIN_NETWORK_BRINGUP_NOT_INITIALIZED;
volatile DomainNetworkBootstrap_Status_t g_domainLocalNetworkBootstrapStatus =
    DOMAIN_NETWORK_BOOTSTRAP_NOT_INITIALIZED;
volatile DomainUartDiagnosticBootstrap_Status_t
    g_domainLocalUartDiagnosticStatus =
        DOMAIN_UART_DIAGNOSTIC_NOT_INITIALIZED;
volatile IntCtrl_Ip_StatusType g_domainLocalIntCtrlStatus =
    INTCTRL_IP_STATUS_ERROR;
volatile DomainApplicationEntry_Status_t g_domainLocalEntryStatus =
    DOMAIN_APPLICATION_ENTRY_NOT_INITIALIZED;
volatile DomainLocalNetworkState_t g_domainLocalNetworkState =
    DOMAIN_LOCAL_NETWORK_RESET;
volatile uint32_t g_domainLocalNetworkBootId = 0U;
/* User includes */

static bool DomainLocal_GetVssEventGeneration(
    void *context,
    SourceGeneration_t *outGeneration)
{
    uint32_t bootId;

    (void)context;
    if (outGeneration == NULL)
    {
        return false;
    }

    bootId = Net_GetBootId();
    if (bootId == 0U)
    {
        return false;
    }

    *outGeneration = (SourceGeneration_t)bootId;
    return true;
}

/*!
  \brief The main function for the project.
  \details The startup initialization sequence is the following:
 * - startup asm routine
 * - main()
*/
int main(void)
{
    DomainBoardRuntime_Config_t domainConfig = {0};
    DomainRuntime_t *domainRuntime = NULL;
    NetDomainC2TransitionBinding transitionBinding;
    DomainUartDiagnosticBootstrap_Config_t uartDiagnosticConfig = {0};
    uint32_t nowMs;

    domainConfig.stm0InputClockHz = DOMAIN_STM0_INPUT_CLOCK_HZ;
    domainConfig.runtimeConfig.firstCommandId = 1U;
    domainConfig.runtimeConfig.vssEventGenerationProvider =
        DomainLocal_GetVssEventGeneration;
    domainConfig.runtimeConfig.vssEventGenerationProviderContext = NULL;
    /*
     * Both optional paths remain startup-disabled. Their unresolved
     * Production TTL/policy values are deliberately not invented here.
     */
    domainConfig.runtimeConfig.permissionCoordinatorEnabled = false;
    domainConfig.runtimeConfig.cisOccupantEnabled = false;
    /* Read-only Pi vision relay storage. Warning/vehicle-use Provider stays
     * disabled; 1000 ms is the existing CIS vision/Domain Occupant age bound. */
    domainConfig.runtimeConfig.cisOccupantStorageEnabled = true;
    domainConfig.runtimeConfig.cisOccupantPolicy.presenceTtlMs = VSS_WARNING_MANAGER_OCCUPANT_TTL_MS;
    domainConfig.runtimeConfig.cisOccupantPolicy.countTtlMs = VSS_WARNING_MANAGER_OCCUPANT_TTL_MS;

    g_domainLocalClockStatus = Clock_Ip_Init(&Clock_Ip_aClockConfig[0]);
    if (g_domainLocalClockStatus != CLOCK_IP_SUCCESS)
    {
        g_domainLocalBootstrapState = DOMAIN_LOCAL_BOOTSTRAP_CLOCK_FAILED;
    }
    else
    {
        g_domainLocalPortStatus = Siul2_Port_Ip_Init(
            NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals,
            g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals);
        if (g_domainLocalPortStatus != SIUL2_PORT_SUCCESS)
        {
            g_domainLocalBootstrapState = DOMAIN_LOCAL_BOOTSTRAP_PORT_FAILED;
        }
        else
        {
            g_domainLocalCan0TransceiverStatus =
                DomainCan0Transceiver_InitAfterPort();
            if (g_domainLocalCan0TransceiverStatus !=
                DOMAIN_CAN0_TRANSCEIVER_REQUEST_ACCEPTED)
            {
                g_domainLocalBootstrapState =
                    DOMAIN_LOCAL_BOOTSTRAP_CAN0_TRANSCEIVER_FAILED;
            }
            else
            {
                g_domainLocalNetworkBringupStatus =
                    DomainNetworkBringup_Init(
                        &g_domainLocalNetworkBringup,
                        g_domainLocalNetworkHardwareReady);
                if (g_domainLocalNetworkBringupStatus !=
                    DOMAIN_NETWORK_BRINGUP_OK)
                {
                    g_domainLocalBootstrapState =
                        DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BRINGUP_INIT_FAILED;
                }
                else
                {
                    g_domainLocalNetworkBringupStatus =
                        DomainNetworkBringup_EnterStandby(
                            &g_domainLocalNetworkBringup);
                    if (g_domainLocalNetworkBringupStatus !=
                        DOMAIN_NETWORK_BRINGUP_OK)
                    {
                        g_domainLocalBootstrapState =
                            DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BRINGUP_STANDBY_FAILED;
                    }
                    else
                    {
                        g_domainLocalNetworkBootstrapStatus =
                            DomainNetworkBootstrap_Init(
                                &g_domainLocalNetworkBootstrap,
                                &g_domainLocalNetworkBringup);
                        if (g_domainLocalNetworkBootstrapStatus !=
                            DOMAIN_NETWORK_BOOTSTRAP_READY)
                        {
                            g_domainLocalBootstrapState =
                                DOMAIN_LOCAL_BOOTSTRAP_NETWORK_BOOTSTRAP_INIT_FAILED;
                        }
                        else
                        {
                            g_domainLocalIntCtrlStatus =
                                IntCtrl_Ip_Init(&IntCtrlConfig_0);
                            if (g_domainLocalIntCtrlStatus !=
                                INTCTRL_IP_STATUS_SUCCESS)
                            {
                                g_domainLocalBootstrapState =
                                    DOMAIN_LOCAL_BOOTSTRAP_INTCTRL_FAILED;
                            }
                            else
                            {
                            /* DomainBoardRuntime remains the single STM0 owner. */
                            g_domainLocalEntryStatus =
                                DomainApplicationEntry_Init(&domainConfig);
                            if (g_domainLocalEntryStatus !=
                                DOMAIN_APPLICATION_ENTRY_OK)
                            {
                                g_domainLocalBootstrapState =
                                    DOMAIN_LOCAL_BOOTSTRAP_APPLICATION_INIT_FAILED;
                            }
                            else if (!DomainApplicationEntry_IsReady())
                            {
                                g_domainLocalBootstrapState =
                                    DOMAIN_LOCAL_BOOTSTRAP_APPLICATION_NOT_READY;
                            }
                            else
                            {
                                domainRuntime =
                                    DomainApplicationEntry_GetRuntime();
                                if (domainRuntime == NULL)
                                {
                                    g_domainLocalBootstrapState =
                                        DOMAIN_LOCAL_BOOTSTRAP_RUNTIME_UNAVAILABLE;
                                }
                                else
                                {
                                    /*
                                     * NetDomainBoard_SetTransitionBinding copies
                                     * this value; its context points at
                                     * ApplicationEntry's static runtime.
                                     * Registration must precede one-shot Net_Init.
                                     */
                                    transitionBinding =
                                        domain_network_transition_binding(
                                            domainRuntime);
                                    NetDomainBoard_SetTransitionBinding(
                                        &transitionBinding);
                                    g_domainLocalNetworkState =
                                        DOMAIN_LOCAL_NETWORK_BINDING_REGISTERED;

                                    if (g_domainLocalUartDiagnosticApproved)
                                    {
                                        uartDiagnosticConfig.approved = true;
                                        uartDiagnosticConfig.domainBootId =
                                            DOMAIN_LOCAL_UART_DIAGNOSTIC_BOOT_ID;
                                        uartDiagnosticConfig.portEpoch =
                                            DOMAIN_LOCAL_UART_DIAGNOSTIC_PORT_EPOCH;
                                        uartDiagnosticConfig.aliveIntervalMs =
                                            DOMAIN_LOCAL_UART_DIAGNOSTIC_INTERVAL_MS;
                                        g_domainLocalUartDiagnosticStatus =
                                            DomainUartDiagnosticBootstrap_Init(
                                                &g_domainLocalUartDiagnostic,
                                                &uartDiagnosticConfig);
                                        if (g_domainLocalUartDiagnosticStatus ==
                                            DOMAIN_UART_DIAGNOSTIC_RUNNING)
                                        {
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_RUNNING;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_RUNNING;
                                        }
                                        else
                                        {
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_FAILED;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_UART_DIAGNOSTIC_FAILED;
                                        }
                                    }
                                    else
                                    {
                                        g_domainLocalNetworkBootstrapStatus =
                                            DomainNetworkBootstrap_Start(
                                                &g_domainLocalNetworkBootstrap,
                                                g_domainLocalNetworkHardwareReady);
                                        if (DomainNetworkBootstrap_WasNetInitCalled(
                                                &g_domainLocalNetworkBootstrap))
                                        {
                                            /* Identity only; never readiness evidence. */
                                            g_domainLocalNetworkBootId =
                                                Net_GetBootId();
                                        }

                                        if (g_domainLocalNetworkBootstrapStatus ==
                                            DOMAIN_NETWORK_BOOTSTRAP_DEFERRED_HARDWARE_GATE)
                                        {
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_DEFERRED_HARDWARE_GATE;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_RUNNING;
                                        }
                                        else if (g_domainLocalNetworkBootstrapStatus ==
                                                 DOMAIN_NETWORK_BOOTSTRAP_INITIALIZING)
                                        {
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_INITIALIZING;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_RUNNING;
                                        }
                                        else if (g_domainLocalNetworkBootstrapStatus ==
                                                 DOMAIN_NETWORK_BOOTSTRAP_PREPARED_NORMAL_BLOCKED)
                                        {
                                            /* Keep STB HIGH until ACTIVE evidence is approved. */
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_PREPARED_NORMAL_BLOCKED;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_RUNNING;
                                        }
                                        else
                                        {
                                            g_domainLocalNetworkState =
                                                DOMAIN_LOCAL_NETWORK_INIT_FAILED;
                                            g_domainLocalBootstrapState =
                                                DOMAIN_LOCAL_BOOTSTRAP_NETWORK_INIT_FAILED;
                                        }
                                    }
                                }
                            }
                            }
                        }
                    }
                }
            }
        }
    }

    for(;;)
    {
        if (g_domainLocalBootstrapState == DOMAIN_LOCAL_BOOTSTRAP_RUNNING)
        {
            if (g_domainLocalNetworkState ==
                DOMAIN_LOCAL_NETWORK_INITIALIZING)
            {
                g_domainLocalNetworkBootstrapStatus =
                    DomainNetworkBootstrap_Poll(
                        &g_domainLocalNetworkBootstrap);
                if (g_domainLocalNetworkBootstrapStatus ==
                    DOMAIN_NETWORK_BOOTSTRAP_PREPARED_NORMAL_BLOCKED)
                {
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_PREPARED_NORMAL_BLOCKED;
                }
                else if (g_domainLocalNetworkBootstrapStatus ==
                         DOMAIN_NETWORK_BOOTSTRAP_FAULT)
                {
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_INIT_FAILED;
                    g_domainLocalBootstrapState =
                        DOMAIN_LOCAL_BOOTSTRAP_NETWORK_INIT_FAILED;
                }
            }

            if (g_domainLocalNetworkState ==
                DOMAIN_LOCAL_NETWORK_ACTIVE)
            {
                if (!DomainApplicationEntry_GetNowMs(&nowMs))
                {
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_TIME_FAILED;
                    g_domainLocalBootstrapState =
                        DOMAIN_LOCAL_BOOTSTRAP_TIME_FAILED;
                    continue;
                }
                Net_MainFunction(nowMs);
            }
            else if (g_domainLocalNetworkState ==
                     DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_RUNNING)
            {
                if (!DomainApplicationEntry_GetNowMs(&nowMs))
                {
                    (void)DomainUartDiagnosticBootstrap_Stop(
                        &g_domainLocalUartDiagnostic);
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_FAILED;
                    g_domainLocalBootstrapState =
                        DOMAIN_LOCAL_BOOTSTRAP_TIME_FAILED;
                    continue;
                }
                g_domainLocalUartDiagnosticStatus =
                    DomainUartDiagnosticBootstrap_Poll(
                        &g_domainLocalUartDiagnostic,
                        nowMs);
                if (g_domainLocalUartDiagnosticStatus !=
                    DOMAIN_UART_DIAGNOSTIC_RUNNING)
                {
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_FAILED;
                    g_domainLocalBootstrapState =
                        DOMAIN_LOCAL_BOOTSTRAP_UART_DIAGNOSTIC_FAILED;
                    continue;
                }
            }

            g_domainLocalEntryStatus = DomainApplicationEntry_Poll();
            if (g_domainLocalEntryStatus != DOMAIN_APPLICATION_ENTRY_OK)
            {
                if (g_domainLocalNetworkState ==
                    DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_RUNNING)
                {
                    g_domainLocalUartDiagnosticStatus =
                        DomainUartDiagnosticBootstrap_Stop(
                            &g_domainLocalUartDiagnostic);
                    g_domainLocalNetworkState =
                        DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_FAILED;
                }
                g_domainLocalBootstrapState =
                    DOMAIN_LOCAL_BOOTSTRAP_POLL_FAILED;
            }
            else if (g_domainLocalNetworkState ==
                     DOMAIN_LOCAL_NETWORK_ACTIVE)
            {
                /* Same captured time axis and value as Net_MainFunction. */
                Net_TxFlush(nowMs);
            }
        }
        if(exit_code != 0)
        {
            if (g_domainLocalNetworkState ==
                DOMAIN_LOCAL_NETWORK_UART_DIAGNOSTIC_RUNNING)
            {
                g_domainLocalUartDiagnosticStatus =
                    DomainUartDiagnosticBootstrap_Stop(
                        &g_domainLocalUartDiagnostic);
            }
            break;
        }
    }
    return exit_code;
}

#ifdef __cplusplus
}
#endif

/** @} */

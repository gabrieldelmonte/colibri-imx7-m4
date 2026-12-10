/*
 * Copyright 2017-2020,2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Toradex Colibri iMX7D (i.MX 7Dual Cortex-M4) on the Aster carrier board.
 * Derived from the MCUXpresso SDK evkmimx8mq board.h: board name, RDC domain, debug UART clock,
 * RPMsg shared-memory address changed; i.MX 8M EVK I2C IO-expander support removed.
 */

#ifndef _BOARD_H_
#define _BOARD_H_

#include "clock_config.h"
#include "fsl_clock.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*! @brief The board name */
#define BOARD_NAME        "COLIBRI-IMX7D-ASTER"
#define MANUFACTURER_NAME "Toradex"

/* The M4 stays in RDC domain 0 (same as the Cortex-A7): U-Boot restricts several peripherals to domain 0,
 * see docs/01-overview.md. */
#define BOARD_DOMAIN_ID (0)

/* Debug console: Colibri UART_B = UART2, Aster X20 pin 8 (TX) / pin 10 (RX), 3.3 V, DTE mode. */
#define BOARD_DEBUG_UART_TYPE     kSerialPort_Uart
#define BOARD_DEBUG_UART_BAUDRATE 115200u
#define BOARD_DEBUG_UART_BASEADDR UART2_BASE
#define BOARD_DEBUG_UART_INSTANCE 2U
/* UART2 root = OSC 24M / 1 (set in BOARD_BootClockRUN) */
#define BOARD_DEBUG_UART_CLK_FREQ CLOCK_GetClockRootFreq(kCLOCK_Uart2ClkRoot)
#define BOARD_UART_IRQ            UART2_IRQn
#define BOARD_UART_IRQ_HANDLER    UART2_IRQHandler

/* RPMsg shared memory. Must match linux/overlays/colibri-imx7d-m4-rpmsg.dtso:
 * vdev0vring0 @ 0xAFF00000, vdev0vring1 @ 0xAFF08000, rsc-table @ 0xAFFFF000 (= VDEV0_VRING_BASE +
 * RESOURCE_TABLE_OFFSET), vdev0buffer @ 0xAFE00000. Below the Linux CMA area (0xB0000000-0xBFFFFFFF). */
#define VDEV0_VRING_BASE      (0xAFF00000U)
#define RESOURCE_TABLE_OFFSET (0xFF000)

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
 * API
 ******************************************************************************/

/*! @brief Common board init: RDC, pins, clocks, debug console, MPU. */
void BOARD_InitBoard(void);
void BOARD_InitDebugConsole(void);
void BOARD_InitMemory(void);
void BOARD_RdcInit(void);
/*!
 * @brief Re-enable the debug UART clock root and clock gate.
 *
 * When the M4 is started by U-Boot, Linux switches off clocks it does not use while it boots
 * (clk_disable_unused), including the UART2 clock. The debug console (common/fsl_debug_console.c) calls this
 * before every UART access.
 */
void BOARD_DebugConsoleKeepClock(void);

/*!
 * @brief Clear the MU-B interrupt enables left by a previously running firmware.
 *
 * Call before rpmsg_lite_remote_init(). Linux remoteproc does not reset the Messaging Unit when it restarts
 * the M4; without this, an early first kick from Linux can be lost and the RPMsg link never comes up.
 */
void BOARD_ResetRpmsgMu(void);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* _BOARD_H_ */

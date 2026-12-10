/*
 * Copyright 2017 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Toradex Colibri iMX7D (i.MX 7Dual Cortex-M4). Derived from the MCUXpresso SDK evkmimx8mq clock_config.c;
 * the Cortex-A7 (U-Boot/Linux) owns the PLLs and the ARM_M4 root (240 MHz with Toradex BSP 8.0):
 * the M4 must not program or switch off PLLs/bus roots here (the i.MX8MQ version de-initialised PLLs).
 */

#include "fsl_common.h"
#include "clock_config.h"

/*******************************************************************************
 ************************ BOARD_InitBootClocks function ************************
 ******************************************************************************/
void BOARD_InitBootClocks(void) {
    BOARD_BootClockRUN();
}

/*******************************************************************************
 * Code
 ******************************************************************************/

void BOARD_BootClockRUN(void) {
    /* ARM_M4_CLK_ROOT: left as configured by the Cortex-A7 (PLL_SYS_MAIN_240M). */

    /* Debug UART (UART2 / Colibri UART_B): root from OSC 24M, no division -> 24 MHz.
     * Same source as Linux uses for UART2 (imx7-colibri.dtsi assigned-clock-parents = OSC_24M). */
    CLOCK_SetRootMux(kCLOCK_RootUart2, kCLOCK_UartRootmuxOsc24M);
    CLOCK_SetRootDivider(kCLOCK_RootUart2, 1U, 1U);

    CLOCK_EnableClock(kCLOCK_Rdc); /* Enable RDC clock */

    /* Update core clock */
    SystemCoreClockUpdate();
}

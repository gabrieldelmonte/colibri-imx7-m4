/*
** ###################################################################
**     Processors:          MCIMX7D5_cm4 (Colibri iMX7D, i.MX 7Dual Cortex-M4)
**     Compiler:            GNU C Compiler
**     Reference manual:    IMX7DRM, Rev. 1, 01/2018
**
**     Abstract:
**         Provides a system configuration function and a global variable that
**         contains the system frequency. Derived from system_MIMX8MQ6_cm4.h.
**
**     Copyright 2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2024 NXP
**     SPDX-License-Identifier: BSD-3-Clause
** ###################################################################
*/

#ifndef _SYSTEM_MCIMX7D5_cm4_H_
#define _SYSTEM_MCIMX7D5_cm4_H_ /**< Symbol preventing repeated inclusion */

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* i.MX7D: the 24 MHz oscillator is the only fixed reference; PLLs are owned by the Cortex-A7 (U-Boot/Linux). */
#define CPU_XTAL_SOSC_CLK_24MHZ 24000000u /* External oscillator (OSC_24M) in Hz */
/* ARM_M4_CLK_ROOT = PLL_SYS_MAIN_240M as set up by U-Boot/Linux (measured on a Colibri iMX7D with Toradex BSP 8.0) */
#define DEFAULT_SYSTEM_CLOCK    240000000u /* Default System clock value */

/**
 * @brief System clock frequency (core clock)
 *
 * The system clock frequency supplied to the SysTick timer and the processor
 * core clock. This variable can be used by the user application to setup the
 * SysTick timer or configure other parameters. It may also be used by debugger to
 * query the frequency of the debug timer or configure the trace clock speed
 * SystemCoreClock is initialized with a correct predefined value.
 */
extern uint32_t SystemCoreClock;

/**
 * @brief Setup the microcontroller system.
 *
 * Typically this function configures the oscillator (PLL) that is part of the
 * microcontroller device. For systems with variable clock speed it also updates
 * the variable SystemCoreClock. SystemInit is called from startup_device file.
 */
void SystemInit(void);

/**
 * @brief Updates the SystemCoreClock variable.
 *
 * It must be called whenever the core clock is changed during program
 * execution. SystemCoreClockUpdate() evaluates the clock register settings and calculates
 * the current core clock. Only fixed-frequency sources are evaluated; for the others
 * SystemCoreClock is left unchanged.
 */
void SystemCoreClockUpdate(void);

/**
 * @brief SystemInit function hook.
 *
 * This weak function allows to call specific initialization code during the
 * SystemInit() execution.This can be used when an application specific code needs
 * to be called as close to the reset entry as possible (for example the Multicore
 * Manager MCMGR library calls this function to define the slave entry point).
 * This function is declared as weak so it can be overridden by the application.
 */
void SystemInitHook(void);

#ifdef __cplusplus
}
#endif

#endif /* _SYSTEM_MCIMX7D5_cm4_H_ */

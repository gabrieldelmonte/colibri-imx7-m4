/*
** ###################################################################
**     Processors:          MCIMX7D5_cm4 (Colibri iMX7D, i.MX 7Dual Cortex-M4)
**     Compiler:            GNU C Compiler
**     Reference manual:    IMX7DRM, Rev. 1, 01/2018
**
**     Abstract:
**         Provides a system configuration function and a global variable that
**         contains the system frequency. Derived from system_MIMX8MQ6_cm4.c:
**         same FPU/LMEM cache setup and .stacktop_and_pc record, i.MX7D clock tree.
**
**     Copyright 2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2024 NXP
**     SPDX-License-Identifier: BSD-3-Clause
** ###################################################################
*/

#include <stdint.h>
#include "fsl_device_registers.h"

extern void Reset_Handler(void);

#if defined(__ARMCC_VERSION) || defined(__GNUC__)
extern uint32_t __StackTop;
__attribute__((section(".stacktop_and_pc")))
#elif defined(__ICCARM__)
extern void __StackTop;
#pragma location = ".stacktop_and_pc"
#else
#error Compiler not supported!
#endif
/*
 * stackTopAndPc[0]: stack top address
 * stackTopAndPc[1]: pc
 * Placed at M4 address 0x0 (OCRAM_S alias, linker region m_stacktop_and_pc): the Cortex-M4 fetches its
 * initial SP/PC there at reset. Linux remoteproc loads this segment into OCRAM_S; U-Boot bootaux loads
 * it too and then overwrites SP with 0 and PC with e_entry (harmless, Reset_Handler reloads MSP/VTOR).
 * The .bin build removes this section (project_common.cmake).
 */
const uint32_t stackTopAndPc[2] = {(uint32_t)&__StackTop, (uint32_t)Reset_Handler};

/* i.MX7D ARM_M4_CLK_ROOT source frequencies (IMX7DRM 5.2, kernel clk-imx7d.c arm_m4_sel[]).
 * 0 = variable source (PFD/DDR/audio/video PLL), not evaluated here. */
static const uint32_t s_m4RootSourceFreq[8] = {
    CPU_XTAL_SOSC_CLK_24MHZ, /* 0: OSC_24M */
    240000000u,              /* 1: PLL_SYS_MAIN_240M (fixed 480 MHz / 2) */
    250000000u,              /* 2: PLL_ENET_250M (fixed 1 GHz / 4) */
    0u,                      /* 3: PLL_SYS_PFD2_270M (programmable PFD) */
    0u,                      /* 4: PLL_DRAM_533M */
    0u,                      /* 5: PLL_AUDIO */
    0u,                      /* 6: PLL_VIDEO */
    480000000u,              /* 7: PLL_USB_MAIN_480M (fixed) */
};

/* ----------------------------------------------------------------------------
   -- Core clock
   ---------------------------------------------------------------------------- */

uint32_t SystemCoreClock = DEFAULT_SYSTEM_CLOCK;

/* ----------------------------------------------------------------------------
   -- SystemInit()
   ---------------------------------------------------------------------------- */

void SystemInit(void) {
#if ((__FPU_PRESENT == 1) && (__FPU_USED == 1))
    SCB->CPACR |= ((3UL << 10 * 2) | (3UL << 11 * 2)); /* set CP10, CP11 Full Access */
#endif                                                 /* ((__FPU_PRESENT == 1) && (__FPU_USED == 1)) */

    /* Initialize Cache */
    /* Enable Code Bus Cache */
    /* set command to invalidate all ways, and write GO bit to initiate command */
    LMEM->PCCCR |= LMEM_PCCCR_INVW1_MASK | LMEM_PCCCR_INVW0_MASK;
    LMEM->PCCCR |= LMEM_PCCCR_GO_MASK;
    /* Wait until the command completes */
    while ((LMEM->PCCCR & LMEM_PCCCR_GO_MASK) != 0U) {
    }
    /* Enable cache, enable write buffer */
    LMEM->PCCCR |= (LMEM_PCCCR_ENWRBUF_MASK | LMEM_PCCCR_ENCACHE_MASK);

    /* Enable System Bus Cache */
    /* set command to invalidate all ways, and write GO bit to initiate command */
    LMEM->PSCCR |= LMEM_PSCCR_INVW1_MASK | LMEM_PSCCR_INVW0_MASK;
    LMEM->PSCCR |= LMEM_PSCCR_GO_MASK;
    /* Wait until the command completes */
    while ((LMEM->PSCCR & LMEM_PSCCR_GO_MASK) != 0U) {
    }
    /* Enable cache, enable write buffer */
    LMEM->PSCCR |= (LMEM_PSCCR_ENWRBUF_MASK | LMEM_PSCCR_ENCACHE_MASK);

    __ISB();
    __DSB();

    SystemInitHook();
}

/* ----------------------------------------------------------------------------
   -- SystemCoreClockUpdate()
   ---------------------------------------------------------------------------- */

void SystemCoreClockUpdate(void) {
    volatile uint32_t *M4_ClockRoot = (volatile uint32_t *)(&(CCM)->ROOT[1].TARGET_ROOT);
    uint32_t pre = ((*M4_ClockRoot & CCM_TARGET_ROOT_PRE_PODF_MASK) >> CCM_TARGET_ROOT_PRE_PODF_SHIFT) + 1U;
    uint32_t post = ((*M4_ClockRoot & CCM_TARGET_ROOT_POST_PODF_MASK) >> CCM_TARGET_ROOT_POST_PODF_SHIFT) + 1U;
    uint32_t mux = (*M4_ClockRoot & CCM_TARGET_ROOT_MUX_MASK) >> CCM_TARGET_ROOT_MUX_SHIFT;
    uint32_t freq = s_m4RootSourceFreq[mux & 0x7U];

    if (freq != 0U)
        SystemCoreClock = freq / pre / post;
    /* else: variable source not evaluated, keep the current SystemCoreClock */
}

/* ----------------------------------------------------------------------------
   -- SystemInitHook()
   ---------------------------------------------------------------------------- */

__attribute__((weak)) void SystemInitHook(void) {
    /* Void implementation of the weak function. */
}

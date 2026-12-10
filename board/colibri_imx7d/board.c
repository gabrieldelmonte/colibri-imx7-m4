/*
 * Copyright 2017-2018,2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Toradex Colibri iMX7D (i.MX 7Dual Cortex-M4). Derived from the MCUXpresso SDK evkmimx8mq board.c:
 * debug UART in DTE mode, i.MX 7Dual clock gates in BOARD_RdcInit, BOARD_InitBoard and
 * BOARD_DebugConsoleKeepClock and BOARD_ResetRpmsgMu added; i.MX 8M EVK I2C IO-expander support removed.
 */

#include "fsl_common.h"
#include "fsl_debug_console.h"
#include "fsl_rdc.h"
#include "fsl_iomuxc.h"
#include "pin_mux.h"
#include "board.h"
#include "fsl_clock.h"

/*******************************************************************************
 * Variables
 ******************************************************************************/

/*******************************************************************************
 * Code
 ******************************************************************************/
/* Initialize debug console. */
void BOARD_InitDebugConsole(void) {
    uint32_t uartClkSrcFreq = BOARD_DEBUG_UART_CLK_FREQ;
    CLOCK_EnableClock(kCLOCK_Uart2);
    DbgConsole_Init(BOARD_DEBUG_UART_INSTANCE, BOARD_DEBUG_UART_BAUDRATE, BOARD_DEBUG_UART_TYPE, uartClkSrcFreq);
    /*
     * Colibri UART_B is wired in DTE mode (Linux: fsl,dte-mode): TXD on pad UART2_RX_DATA (SODIMM 38),
     * RXD from pad UART2_TX_DATA (SODIMM 36, SELECT_INPUT daisy 3, see pin_mux.c).
     * The SDK iUART driver has no DTE option and UART_Init() rewrites UFCR, so set UFCR[DCEDTE] here.
     */
    ((UART_Type *)BOARD_DEBUG_UART_BASEADDR)->UFCR |= UART_UFCR_DCEDTE_MASK;
}
/* Initialize MPU, configure non-cacheable memory */
void BOARD_InitMemory(void) {
#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
    extern uint32_t Load$$LR$$LR_cache_region$$Base[];
    extern uint32_t Image$$ARM_LIB_STACK$$ZI$$Limit[];
    uint32_t cacheStart = (uint32_t)Load$$LR$$LR_cache_region$$Base;
    uint32_t size = (cacheStart < 0x20000000U) ? (0) : ((uint32_t)Image$$ARM_LIB_STACK$$ZI$$Limit - cacheStart);
#else
    extern uint32_t __CACHE_REGION_START[];
    extern uint32_t __CACHE_REGION_SIZE[];
    uint32_t cacheStart = (uint32_t)__CACHE_REGION_START;
    uint32_t size = (uint32_t)__CACHE_REGION_SIZE;
#endif
    uint32_t i = 0;
    /* Make sure outstanding transfers are done. */
    __DMB();
    /* Disable the MPU. */
    MPU->CTRL = 0;

    /*
     *  The ARMv7-M default address map define the address space 0x20000000 to 0x3FFFFFFF as SRAM with Normal type, but
     *  there the address space 0x28000000 ~ 0x3FFFFFFF has been physically mapped to smart subsystems, so there need
     *  change the default memory attributes.
     *  Since the base address of MPU region should be multiples of region size, to make it simple, the MPU region 0 set
     *  the all 512M of SRAM space with device attributes, then disable subregion 0 and 1 (address space 0x20000000 ~
     *  0x27FFFFFF) to use the
     *  background memory attributes.
     */

    /* Select Region 0 and set its base address to the M4 code bus start address. */
    MPU->RBAR = (0x20000000U & MPU_RBAR_ADDR_Msk) | MPU_RBAR_VALID_Msk | (0 << MPU_RBAR_REGION_Pos);

    /* Region 0 setting:
     * 1) Disable Instruction Access;
     * 2) AP = 011b, full access;
     * 3) Non-shared device;
     * 4) Region Not Shared;
     * 5) Sub-Region 0,1 Disabled;
     * 6) MPU Protection Region size = 512M byte;
     * 7) Enable Region 0.
     */
    MPU->RASR = (0x1 << MPU_RASR_XN_Pos) | (0x3 << MPU_RASR_AP_Pos) | (0x2 << MPU_RASR_TEX_Pos) |
                (0x3 << MPU_RASR_SRD_Pos) | (28 << MPU_RASR_SIZE_Pos) | MPU_RASR_ENABLE_Msk;

    /*
     *  Non-cacheable area is provided in DDR memory, the DDR region 2MB - 128MB totally 126MB is revserved for CM4
     *  cores. You can put global or static uninitialized variables in NonCacheable section(initialized variables in
     *  NonCacheable.init section) to make them uncacheable. Since the base address of MPU region should be multiples of
     * region size,
     *  to make it simple, the MPU region 1 & 2 set all DDR address space 0x40000000 ~ 0xBFFFFFFF to be non-cacheable).
     *  Then MPU region 3 set the text and data section to be cacheable if the program running on DDR.
     *  The cacheable area base address should be multiples of its size in linker file, they can be modified per your
     * needs.
     */

    /* Select Region 1 and set its base address to the DDR start address. */
    MPU->RBAR = (0x40000000U & MPU_RBAR_ADDR_Msk) | MPU_RBAR_VALID_Msk | (1 << MPU_RBAR_REGION_Pos);

    /* Region 1 setting:
     * 1) Enable Instruction Access;
     * 2) AP = 011b, full access;
     * 3) Shared Device;
     * 4) MPU Protection Region size = 1024M byte;
     * 5) Enable Region 1.
     */
    MPU->RASR = (0x3 << MPU_RASR_AP_Pos) | (0x1 << MPU_RASR_B_Pos) | (29 << MPU_RASR_SIZE_Pos) | MPU_RASR_ENABLE_Msk;

    /* Select Region 2 and set its base address to the DDR start address. */
    MPU->RBAR = (0x80000000U & MPU_RBAR_ADDR_Msk) | MPU_RBAR_VALID_Msk | (2 << MPU_RBAR_REGION_Pos);

    /* Region 2 setting:
     * 1) Enable Instruction Access;
     * 2) AP = 011b, full access;
     * 3) Shared Device;
     * 4) MPU Protection Region size = 1024M byte;
     * 5) Enable Region 2.
     */
    MPU->RASR = (0x3 << MPU_RASR_AP_Pos) | (0x1 << MPU_RASR_B_Pos) | (29 << MPU_RASR_SIZE_Pos) | MPU_RASR_ENABLE_Msk;

    while ((size >> i) > 0x1U)
        i++;

    /* If run on DDR, configure text and data section to be cacheable */
    if (i != 0) {
        /* The MPU region size should be 2^N, 5<=N<=32, region base should be multiples of size. */
        assert((size & (size - 1)) == 0);
        assert(!(cacheStart % size));
        assert(size == (uint32_t)(1 << i));
        assert(i >= 5);

        /* Select Region 3 and set its base address to the cache able region start address. */
        MPU->RBAR = (cacheStart & MPU_RBAR_ADDR_Msk) | MPU_RBAR_VALID_Msk | (3 << MPU_RBAR_REGION_Pos);

        /* Region 3 setting:
         * 1) Enable Instruction Access;
         * 2) AP = 011b, full access;
         * 3) Outer and inner Cacheable, write and read allocate;
         * 4) Region Not Shared;
         * 5) All Sub-Region Enabled;
         * 6) MPU Protection Region size get from linker file;
         * 7) Enable Region 3.
         */
        MPU->RASR = (0x3 << MPU_RASR_AP_Pos) | (0x1 << MPU_RASR_TEX_Pos) | (0x1 << MPU_RASR_C_Pos) |
                    (0x1 << MPU_RASR_B_Pos) | ((i - 1) << MPU_RASR_SIZE_Pos) | MPU_RASR_ENABLE_Msk;
    }

    /* Enable Privileged default memory map and the MPU. */
    MPU->CTRL = MPU_CTRL_ENABLE_Msk | MPU_CTRL_PRIVDEFENA_Msk;
    /* Memory barriers to ensure subsequence data & instruction
     * transfers using updated MPU settings.
     */
    __DSB();
    __ISB();
}

void BOARD_RdcInit(void) {
    /* Move M4 core to RDC domain BOARD_DOMAIN_ID (0 on the Colibri iMX7D: no change) */
    rdc_domain_assignment_t assignment = {0};
    uint8_t domainId = 0U;

    domainId = RDC_GetCurrentMasterDomainId(RDC);
    /* Only configure the RDC if RDC peripheral write access allowed. */
    if ((0x1U & RDC_GetPeriphAccessPolicy(RDC, kRDC_Periph_RDC, domainId)) != 0U) {
        assignment.domainId = BOARD_DOMAIN_ID;
        RDC_SetMasterDomainAssignment(RDC, kRDC_Master_M4, &assignment);
    }

    /*
     * i.MX7D: declare the bus and IOMUX clocks the M4 needs in the M4's domain (IMX7DRM 5.2.7.3: a domain
     * may only use clocks it declared). With BOARD_DOMAIN_ID 0 these are the domain-0 fields that
     * Linux also uses (already on). The PLLs belong to the Cortex-A7 and are not touched (the i.MX8MQ
     * version set PLL gates here).
     */
    CLOCK_EnableClock(kCLOCK_Iomux);
    CLOCK_EnableClock(kCLOCK_IomuxLpsr);

    CLOCK_EnableClock(kCLOCK_Ipmux1);
    CLOCK_EnableClock(kCLOCK_Ipmux2);
    CLOCK_EnableClock(kCLOCK_Ipmux3);
}

void BOARD_DebugConsoleKeepClock(void) {
    uint32_t ccgr = (uint32_t)kCLOCK_Uart2 >> 16U;
    uint32_t root = (uint32_t)kCLOCK_Uart2 & 0xFFFFU;

    /* Called before every console access. Write only if Linux switched the UART2 clock gate (domain 0 field) or
     * root off: rewriting the clock root while it is on disturbs the UART clock, and characters being sent come
     * out as garbage. */
    if (((CCM->CCGR[ccgr].CCGR & CCM_CCGR_SETTING0_MASK) == 0U) ||
        ((CCM->ROOT[root].TARGET_ROOT & CCM_TARGET_ROOT_ENABLE_MASK) == 0U))
        CLOCK_EnableClock(kCLOCK_Uart2);
}

void BOARD_ResetRpmsgMu(void) {
    /* Linux remoteproc resets only the M4 core when it stops and restarts it, not the Messaging Unit: the MU-B
     * interrupt enables of the previous firmware are still set. If Linux kicks a virtqueue before rpmsg-lite has
     * registered it (Linux sends its first kick right after starting the M4 when the RPMsg modules are already
     * loaded), such a stale receive enable makes the MU interrupt fire as soon as rpmsg-lite enables it in the
     * NVIC; the handler reads the message, finds no virtqueue and drops it, and the link never comes up.
     * With the enables cleared, an early message stays in the receive register until rpmsg-lite enables the
     * receive interrupt itself, after registering the virtqueue. GIRn is cleared from the written value so no
     * general-purpose interrupt is requested. */
    CLOCK_EnableClock(kCLOCK_Mu);
    MUB->CR &= ~(MU_CR_RIEn_MASK | MU_CR_TIEn_MASK | MU_CR_GIEn_MASK | MU_CR_GIRn_MASK);
}

void BOARD_InitBoard(void) {
    BOARD_RdcInit();
    BOARD_InitBootPins();
    BOARD_BootClockRUN();
    BOARD_InitDebugConsole();
    BOARD_InitMemory();
}

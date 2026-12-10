/*
 * Copyright 2017-2022 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * i.MX7D (MCIMX7D5) Cortex-M4 clock driver for the Colibri iMX7D port.
 * Root/gate handling as in the i.MX8MQ fsl_clock.c; frequency evaluation for the i.MX7D clock tree,
 * fixed-frequency sources only (the PLLs belong to the Cortex-A7).
 */

#include "fsl_clock.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "platform.drivers.clock"
#endif

/* Fixed-frequency sources of the i.MX7D clock tree, 0 = variable/unknown (PFD, DRAM, audio, video, EXT_CLK) */
#define F_OSC   OSC24M_CLK_FREQ
#define F_240M  (PLL_SYS_MAIN_FREQ / 2U)
#define F_120M  (PLL_SYS_MAIN_FREQ / 4U)
#define F_SYS   PLL_SYS_MAIN_FREQ
#define F_USB   PLL_USB_MAIN_FREQ
#define F_E250M (PLL_ENET_MAIN_FREQ / 4U)
#define F_E125M (PLL_ENET_MAIN_FREQ / 8U)
#define F_E100M (PLL_ENET_MAIN_FREQ / 10U)
#define F_E50M  (PLL_ENET_MAIN_FREQ / 20U)
#define F_E40M  (PLL_ENET_MAIN_FREQ / 25U)
#define F_REF1M (OSC24M_CLK_FREQ / 24U)
#define F_VAR   0U

/* Root mux -> source frequency tables (order = clk-imx7d.c *_sel[] = IMX7DRM 5.2 root mux tables);
 * columns aligned by mux index, so clang-format leaves them alone. */
/* clang-format off */
static const uint32_t s_m4Src[8]    = {F_OSC, F_240M,  F_E250M, F_VAR,   F_VAR,   F_VAR,   F_VAR,   F_USB};
static const uint32_t s_uartSrc[8]  = {F_OSC, F_240M,  F_E40M,  F_E100M, F_SYS,   F_VAR,   F_VAR,   F_USB};
static const uint32_t s_i2cSrc[8]   = {F_OSC, F_120M,  F_E50M,  F_VAR,   F_VAR,   F_VAR,   F_USB,   F_VAR};
static const uint32_t s_ecspiSrc[8] = {F_OSC, F_240M,  F_E40M,  F_120M,  F_SYS,   F_VAR,   F_E250M, F_USB};
static const uint32_t s_gptSrc[8]   = {F_OSC, F_E100M, F_VAR,   F_E40M,  F_VAR,   F_REF1M, F_VAR,   F_VAR};
static const uint32_t s_pwmSrc[8]   = {F_OSC, F_E100M, F_120M,  F_E40M,  F_VAR,   F_VAR,   F_REF1M, F_VAR};
static const uint32_t s_wdogSrc[8]  = {F_OSC, F_VAR,   F_120M,  F_VAR,   F_E125M, F_USB,   F_REF1M, F_VAR};
/* clang-format on */

typedef struct _clock_root_desc {
    uint16_t rootIdx;       /* TARGET_ROOT index */
    const uint32_t *srcTbl; /* mux -> source frequency */
} clock_root_desc_t;

/* Indexed by clock_root_t */
static const clock_root_desc_t s_rootDesc[] = {
    {1U, s_m4Src},      {91U, s_i2cSrc},   {92U, s_i2cSrc},    {93U, s_i2cSrc},    {94U, s_i2cSrc},
    {95U, s_uartSrc},   {96U, s_uartSrc},  {97U, s_uartSrc},   {98U, s_uartSrc},   {99U, s_uartSrc},
    {100U, s_uartSrc},  {101U, s_uartSrc}, {102U, s_ecspiSrc}, {103U, s_ecspiSrc}, {104U, s_ecspiSrc},
    {105U, s_ecspiSrc}, {106U, s_pwmSrc},  {107U, s_pwmSrc},   {108U, s_pwmSrc},   {109U, s_pwmSrc},
    {114U, s_gptSrc},   {115U, s_gptSrc},  {116U, s_gptSrc},   {117U, s_gptSrc},   {119U, s_wdogSrc},
};

/*******************************************************************************
 * Code
 ******************************************************************************/

/*!
 * brief Set root clock divider
 * Note: The PRE and POST dividers in this function are the actually divider, software will map it to register value
 */
void CLOCK_SetRootDivider(clock_root_control_t ccmRootClk, uint32_t pre, uint32_t post) {
    assert((pre <= 8U) && (pre != 0U));
    assert((post <= 64U) && (post != 0U));

    CCM_REG(ccmRootClk) = (CCM_REG(ccmRootClk) & (~(CCM_TARGET_ROOT_PRE_PODF_MASK | CCM_TARGET_ROOT_POST_PODF_MASK))) |
                          CCM_TARGET_ROOT_PRE_PODF(pre - 1U) | CCM_TARGET_ROOT_POST_PODF(post - 1U);
}

/*!
 * brief Update clock root in one step, for dynamical clock switching
 * Note: The PRE and POST dividers in this function are the actually divider, software will map it to register value
 */
void CLOCK_UpdateRoot(clock_root_control_t ccmRootClk, uint32_t mux, uint32_t pre, uint32_t post) {
    assert((pre <= 8U) && (pre != 0U));
    assert((post <= 64U) && (post != 0U));

    CCM_REG(ccmRootClk) =
        (CCM_REG(ccmRootClk) &
         (~(CCM_TARGET_ROOT_MUX_MASK | CCM_TARGET_ROOT_PRE_PODF_MASK | CCM_TARGET_ROOT_POST_PODF_MASK))) |
        CCM_TARGET_ROOT_MUX(mux) | CCM_TARGET_ROOT_PRE_PODF(pre - 1U) | CCM_TARGET_ROOT_POST_PODF(post - 1U);
}

/*!
 * brief Enable CCGR clock gate and root clock gate for each module
 */
void CLOCK_EnableClock(clock_ip_name_t ccmGate) {
    assert(ccmGate >= 0);

    uint32_t ccgrIdx = (uint32_t)ccmGate >> 16U;
    uint32_t rootIdx = (uint32_t)ccmGate & 0xFFFFU;

    assert(ccgrIdx < CCM_CCGR_COUNT);

    /* SET register: only the writer's (domain 0) field is affected */
    CCM_REG_SET((uint32_t)(&(CCM)->CCGR[ccgrIdx].CCGR)) = (uint32_t)kCLOCK_ClockNeededAll;

    /* gates without a dedicated root (CCM_NO_ROOT): nothing more to enable */
    if (rootIdx != CCM_NO_ROOT) {
        assert(rootIdx < CCM_ROOT_COUNT);
        CCM_REG_SET((uint32_t)(&(CCM)->ROOT[rootIdx].TARGET_ROOT)) = CCM_TARGET_ROOT_SET_ENABLE_MASK;
    }
}

/*!
 * brief Disable CCGR clock gate for the each module
 * Note: the shared roots (e.g. WDOG) are not disabled; with the M4 in RDC domain 0 the CCGR write
 * also gates the clock for Linux.
 */
void CLOCK_DisableClock(clock_ip_name_t ccmGate) {
    assert(ccmGate >= 0);

    uint32_t ccgrIdx = (uint32_t)ccmGate >> 16U;
    uint32_t rootIdx = (uint32_t)ccmGate & 0xFFFFU;

    assert(ccgrIdx < CCM_CCGR_COUNT);

    CCM_REG((uint32_t)(&(CCM)->CCGR[ccgrIdx].CCGR)) = (uint32_t)kCLOCK_ClockNotNeeded;

    /* do not disable the root shared by the four WDOGs */
    if ((rootIdx != CCM_NO_ROOT) && (rootIdx != 119U)) {
        assert(rootIdx < CCM_ROOT_COUNT);
        CCM_REG_CLR((uint32_t)(&(CCM)->ROOT[rootIdx].TARGET_ROOT)) = CCM_TARGET_ROOT_CLR_ENABLE_MASK;
    }
}

/*!
 * brief Gets the frequency of selected clock root.
 */
uint32_t CLOCK_GetClockRootFreq(clock_root_t clockRoot) {
    uint32_t idx = (uint32_t)clockRoot;
    uint32_t reg;
    uint32_t src;

    if (idx >= (sizeof(s_rootDesc) / sizeof(s_rootDesc[0])))
        return 0U;

    reg = CCM->ROOT[s_rootDesc[idx].rootIdx].TARGET_ROOT;
    src = s_rootDesc[idx].srcTbl[(reg & CCM_TARGET_ROOT_MUX_MASK) >> CCM_TARGET_ROOT_MUX_SHIFT];

    return src / (((reg & CCM_TARGET_ROOT_PRE_PODF_MASK) >> CCM_TARGET_ROOT_PRE_PODF_SHIFT) + 1U) /
           (((reg & CCM_TARGET_ROOT_POST_PODF_MASK) >> CCM_TARGET_ROOT_POST_PODF_SHIFT) + 1U);
}

/*!
 * brief Get the CCM Cortex M4 core frequency.
 */
uint32_t CLOCK_GetCoreM4Freq(void) {
    return CLOCK_GetClockRootFreq(kCLOCK_M4ClkRoot);
}

/*!
 * brief Gets the clock frequency for a specific clock name.
 */
uint32_t CLOCK_GetFreq(clock_name_t clockName) {
    uint32_t freq;

    switch (clockName) {
        case kCLOCK_CoreM4Clk:
            freq = CLOCK_GetCoreM4Freq();
            break;
        case kCLOCK_Osc24MClk:
            freq = OSC24M_CLK_FREQ;
            break;
        case kCLOCK_SysPllMainClk:
            freq = PLL_SYS_MAIN_FREQ;
            break;
        case kCLOCK_SysPll240MClk:
            freq = PLL_SYS_MAIN_FREQ / 2U;
            break;
        case kCLOCK_SysPll120MClk:
            freq = PLL_SYS_MAIN_FREQ / 4U;
            break;
        case kCLOCK_UsbPllMainClk:
            freq = PLL_USB_MAIN_FREQ;
            break;
        default:
            freq = 0U;
            break;
    }

    return freq;
}

/*
 * Copyright 2017-2022 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * i.MX7D (MCIMX7D5) Cortex-M4 clock driver for the Colibri iMX7D port.
 * API and CCM handling follow the i.MX8MQ fsl_clock.h (same CCM block, IMX7DRM 5.2); the clock-name,
 * gate and root tables are i.MX7D (IMX7DRM 5.2, Linux clk-imx7d.c, FreeRTOS BSP ccm_imx7d.h).
 * The Cortex-A7 (U-Boot/Linux) owns the PLLs: this driver never programs CCM_ANALOG. Frequencies are
 * returned for the 24 MHz oscillator and the fixed-frequency PLL outputs only; variable sources
 * (PFDs, DRAM/audio/video PLLs, external clocks) return 0.
 *
 * Note (M4 in RDC domain 0, see board.h): CCGR writes from the M4 change the domain-0 setting, which is
 * shared with Linux. CLOCK_DisableClock() therefore also gates the clock for Linux.
 */

#ifndef _FSL_CLOCK_H_
#define _FSL_CLOCK_H_

#include "fsl_device_registers.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>

/*!
 * @addtogroup clock
 * @{
 */

/*******************************************************************************
 * Definitions
 ******************************************************************************/

/*! @name Driver version */
/*@{*/
/*! @brief CLOCK driver version 2.4.1 (i.MX7D variant). */
#define FSL_CLOCK_DRIVER_VERSION (MAKE_VERSION(2, 4, 1))
/*@}*/

/* Definition for delay API in clock driver, users can redefine it to the real application. */
#ifndef SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY
#define SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY (240000000UL)
#endif

/*! @brief XTAL 24M clock frequency. */
#define OSC24M_CLK_FREQ 24000000U

/*! @brief Fixed-frequency PLL outputs (IMX7DRM 5.2/5.3). */
#define PLL_SYS_MAIN_FREQ  480000000U  /*!< System PLL (PLL_480) */
#define PLL_ENET_MAIN_FREQ 1000000000U /*!< ENET PLL, outputs 500/250/125/100/50/40/25 MHz */
#define PLL_USB_MAIN_FREQ  480000000U  /*!< USB PLL */

/*! @brief Clock ip name array for ECSPI. */
#define ECSPI_CLOCKS                                                                                                   \
    { kCLOCK_IpInvalid, kCLOCK_Ecspi1, kCLOCK_Ecspi2, kCLOCK_Ecspi3, kCLOCK_Ecspi4 }

/*! @brief Clock ip name array for GPIO. */
#define GPIO_CLOCKS                                                                                                    \
    {                                                                                                                  \
        kCLOCK_IpInvalid, kCLOCK_Gpio1, kCLOCK_Gpio2, kCLOCK_Gpio3, kCLOCK_Gpio4, kCLOCK_Gpio5, kCLOCK_Gpio6,          \
            kCLOCK_Gpio7                                                                                               \
    }

/*! @brief Clock ip name array for GPT. */
#define GPT_CLOCKS                                                                                                     \
    { kCLOCK_IpInvalid, kCLOCK_Gpt1, kCLOCK_Gpt2, kCLOCK_Gpt3, kCLOCK_Gpt4 }

/*! @brief Clock ip name array for I2C. */
#define I2C_CLOCKS                                                                                                     \
    { kCLOCK_IpInvalid, kCLOCK_I2c1, kCLOCK_I2c2, kCLOCK_I2c3, kCLOCK_I2c4 }

/*! @brief Clock ip name array for IOMUX. */
#define IOMUX_CLOCKS                                                                                                   \
    { kCLOCK_Iomux, kCLOCK_IomuxLpsr }

/*! @brief Clock ip name array for IPMUX. */
#define IPMUX_CLOCKS                                                                                                   \
    { kCLOCK_Ipmux1, kCLOCK_Ipmux2, kCLOCK_Ipmux3 }

/*! @brief Clock ip name array for PWM. */
#define PWM_CLOCKS                                                                                                     \
    { kCLOCK_IpInvalid, kCLOCK_Pwm1, kCLOCK_Pwm2, kCLOCK_Pwm3, kCLOCK_Pwm4 }

/*! @brief Clock ip name array for RDC. */
#define RDC_CLOCKS                                                                                                     \
    { kCLOCK_Rdc }

/*! @brief Clock ip name array for RDC SEMA42. */
#define RDC_SEMA42_CLOCKS                                                                                              \
    { kCLOCK_IpInvalid, kCLOCK_Sema42_1, kCLOCK_Sema42_2 }

/*! @brief Clock ip name array for SEMA4. */
#define SEMA4_CLOCKS                                                                                                   \
    { kCLOCK_Sema4 }

/*! @brief Clock ip name array for UART. */
#define UART_CLOCKS                                                                                                    \
    {                                                                                                                  \
        kCLOCK_IpInvalid, kCLOCK_Uart1, kCLOCK_Uart2, kCLOCK_Uart3, kCLOCK_Uart4, kCLOCK_Uart5, kCLOCK_Uart6,          \
            kCLOCK_Uart7                                                                                               \
    }

/*! @brief Clock ip name array for WDOG. */
#define WDOG_CLOCKS                                                                                                    \
    { kCLOCK_IpInvalid, kCLOCK_Wdog1, kCLOCK_Wdog2, kCLOCK_Wdog3, kCLOCK_Wdog4 }

/*! @brief Clock ip name array for MU. */
#define MU_CLOCKS                                                                                                      \
    { kCLOCK_Mu }

/*!
 * @brief CCM reg macros to extract corresponding registers bit field.
 */
#define CCM_BIT_FIELD_EXTRACTION(val, mask, shift) (((val) & (mask)) >> (shift))

/*!
 * @brief CCM reg macros to map corresponding registers.
 */
#define CCM_REG_OFF(root, off) (*((volatile uint32_t *)((uint32_t)(root) + (off))))
#define CCM_REG(root)          CCM_REG_OFF(root, 0U)
#define CCM_REG_SET(root)      CCM_REG_OFF(root, 4U)
#define CCM_REG_CLR(root)      CCM_REG_OFF(root, 8U)

/*!
 * @brief CCM CCGR and root tuple. Root index 0xFFFF = gate without a dedicated clock root.
 */
#define CCM_NO_ROOT           (0xFFFFU)
#define CCM_TUPLE(ccgr, root) ((ccgr) << 16U | (root))
#define CCM_TUPLE_CCGR(tuple) ((uint32_t)(&(CCM)->CCGR[(uint32_t)(tuple) >> 16U].CCGR))
#define CCM_TUPLE_ROOT(tuple) ((uint32_t)(&(CCM)->ROOT[(uint32_t)(tuple) & 0xFFFFU].TARGET_ROOT))

/*!
 * @brief clock names (only the ones this driver can evaluate)
 */
typedef enum _clock_name {
    kCLOCK_CoreM4Clk,     /*!< ARM M4 Core clock (ARM_M4_CLK_ROOT) */
    kCLOCK_Osc24MClk,     /*!< OSC 24M clock */
    kCLOCK_SysPllMainClk, /*!< System PLL main output, 480 MHz */
    kCLOCK_SysPll240MClk, /*!< System PLL / 2 */
    kCLOCK_SysPll120MClk, /*!< System PLL / 4 */
    kCLOCK_UsbPllMainClk, /*!< USB PLL main output, 480 MHz */
    kCLOCK_NoneName,      /*!< None Clock Name. */
} clock_name_t;

#define kCLOCK_CoreSysClk       kCLOCK_CoreM4Clk    /*!< For compatible with other platforms without CCM. */
#define CLOCK_GetCoreSysClkFreq CLOCK_GetCoreM4Freq /*!< For compatible with other platforms without CCM. */

/*! @brief CCM CCGR gate control: CCM_TUPLE(CCGR index, TARGET_ROOT index) (IMX7DRM 5.2.8, clk-imx7d.c). */
typedef enum _clock_ip_name {
    kCLOCK_IpInvalid = -1,

    kCLOCK_Ipmux1 = CCM_TUPLE(10U, CCM_NO_ROOT), /*!< IPMUX1 (AIPS1) Clock Gate.*/
    kCLOCK_Ipmux2 = CCM_TUPLE(11U, CCM_NO_ROOT), /*!< IPMUX2 (AIPS2) Clock Gate.*/
    kCLOCK_Ipmux3 = CCM_TUPLE(12U, CCM_NO_ROOT), /*!< IPMUX3 (AIPS3) Clock Gate.*/

    kCLOCK_Ocram = CCM_TUPLE(17U, CCM_NO_ROOT),  /*!< OCRAM Clock Gate.*/
    kCLOCK_OcramS = CCM_TUPLE(18U, CCM_NO_ROOT), /*!< OCRAM_S Clock Gate.*/

    kCLOCK_Rdc = CCM_TUPLE(38U, CCM_NO_ROOT),   /*!< RDC Clock Gate.*/
    kCLOCK_Mu = CCM_TUPLE(39U, CCM_NO_ROOT),    /*!< MU Clock Gate.*/
    kCLOCK_Sema4 = CCM_TUPLE(40U, CCM_NO_ROOT), /*!< SEMA4 (SEMAPHORE_HS) Clock Gate.*/

    kCLOCK_Sema42_1 = CCM_TUPLE(64U, CCM_NO_ROOT), /*!< RDC SEMA42_1 Clock Gate.*/
    kCLOCK_Sema42_2 = CCM_TUPLE(65U, CCM_NO_ROOT), /*!< RDC SEMA42_2 Clock Gate.*/

    kCLOCK_Ecspi1 = CCM_TUPLE(120U, 102U), /*!< ECSPI1 Clock Gate.*/
    kCLOCK_Ecspi2 = CCM_TUPLE(121U, 103U), /*!< ECSPI2 Clock Gate.*/
    kCLOCK_Ecspi3 = CCM_TUPLE(122U, 104U), /*!< ECSPI3 Clock Gate.*/
    kCLOCK_Ecspi4 = CCM_TUPLE(123U, 105U), /*!< ECSPI4 Clock Gate.*/

    kCLOCK_Gpt1 = CCM_TUPLE(124U, 114U), /*!< GPT1 Clock Gate.*/
    kCLOCK_Gpt2 = CCM_TUPLE(125U, 115U), /*!< GPT2 Clock Gate.*/
    kCLOCK_Gpt3 = CCM_TUPLE(126U, 116U), /*!< GPT3 Clock Gate.*/
    kCLOCK_Gpt4 = CCM_TUPLE(127U, 117U), /*!< GPT4 Clock Gate.*/

    kCLOCK_Pwm1 = CCM_TUPLE(132U, 106U), /*!< PWM1 Clock Gate.*/
    kCLOCK_Pwm2 = CCM_TUPLE(133U, 107U), /*!< PWM2 Clock Gate.*/
    kCLOCK_Pwm3 = CCM_TUPLE(134U, 108U), /*!< PWM3 Clock Gate.*/
    kCLOCK_Pwm4 = CCM_TUPLE(135U, 109U), /*!< PWM4 Clock Gate.*/

    kCLOCK_I2c1 = CCM_TUPLE(136U, 91U), /*!< I2C1 Clock Gate.*/
    kCLOCK_I2c2 = CCM_TUPLE(137U, 92U), /*!< I2C2 Clock Gate.*/
    kCLOCK_I2c3 = CCM_TUPLE(138U, 93U), /*!< I2C3 Clock Gate.*/
    kCLOCK_I2c4 = CCM_TUPLE(139U, 94U), /*!< I2C4 Clock Gate.*/

    kCLOCK_Uart1 = CCM_TUPLE(148U, 95U),  /*!< UART1 Clock Gate.*/
    kCLOCK_Uart2 = CCM_TUPLE(149U, 96U),  /*!< UART2 Clock Gate.*/
    kCLOCK_Uart3 = CCM_TUPLE(150U, 97U),  /*!< UART3 Clock Gate.*/
    kCLOCK_Uart4 = CCM_TUPLE(151U, 98U),  /*!< UART4 Clock Gate.*/
    kCLOCK_Uart5 = CCM_TUPLE(152U, 99U),  /*!< UART5 Clock Gate.*/
    kCLOCK_Uart6 = CCM_TUPLE(153U, 100U), /*!< UART6 Clock Gate.*/
    kCLOCK_Uart7 = CCM_TUPLE(154U, 101U), /*!< UART7 Clock Gate.*/

    /* The four WDOGs share one clock root (WDOG_CLK_ROOT, index 119). */
    kCLOCK_Wdog1 = CCM_TUPLE(156U, 119U), /*!< WDOG1 Clock Gate.*/
    kCLOCK_Wdog2 = CCM_TUPLE(157U, 119U), /*!< WDOG2 Clock Gate.*/
    kCLOCK_Wdog3 = CCM_TUPLE(158U, 119U), /*!< WDOG3 Clock Gate.*/
    kCLOCK_Wdog4 = CCM_TUPLE(159U, 119U), /*!< WDOG4 Clock Gate.*/

    kCLOCK_Gpio1 = CCM_TUPLE(160U, CCM_NO_ROOT), /*!< GPIO1 Clock Gate.*/
    kCLOCK_Gpio2 = CCM_TUPLE(161U, CCM_NO_ROOT), /*!< GPIO2 Clock Gate.*/
    kCLOCK_Gpio3 = CCM_TUPLE(162U, CCM_NO_ROOT), /*!< GPIO3 Clock Gate.*/
    kCLOCK_Gpio4 = CCM_TUPLE(163U, CCM_NO_ROOT), /*!< GPIO4 Clock Gate.*/
    kCLOCK_Gpio5 = CCM_TUPLE(164U, CCM_NO_ROOT), /*!< GPIO5 Clock Gate.*/
    kCLOCK_Gpio6 = CCM_TUPLE(165U, CCM_NO_ROOT), /*!< GPIO6 Clock Gate.*/
    kCLOCK_Gpio7 = CCM_TUPLE(166U, CCM_NO_ROOT), /*!< GPIO7 Clock Gate.*/

    kCLOCK_Iomux = CCM_TUPLE(168U, CCM_NO_ROOT),     /*!< IOMUXC Clock Gate.*/
    kCLOCK_IomuxLpsr = CCM_TUPLE(169U, CCM_NO_ROOT), /*!< IOMUXC_LPSR Clock Gate.*/
} clock_ip_name_t;

/*! @brief ccm root name used to get clock frequency. */
typedef enum _clock_root_control {
    kCLOCK_RootM4 = (uint32_t)(&(CCM)->ROOT[1].TARGET_ROOT), /*!< ARM Cortex-M4 Clock control name.*/

    kCLOCK_RootI2c1 = (uint32_t)(&(CCM)->ROOT[91].TARGET_ROOT), /*!< I2C1 Clock control name.*/
    kCLOCK_RootI2c2 = (uint32_t)(&(CCM)->ROOT[92].TARGET_ROOT), /*!< I2C2 Clock control name.*/
    kCLOCK_RootI2c3 = (uint32_t)(&(CCM)->ROOT[93].TARGET_ROOT), /*!< I2C3 Clock control name.*/
    kCLOCK_RootI2c4 = (uint32_t)(&(CCM)->ROOT[94].TARGET_ROOT), /*!< I2C4 Clock control name.*/

    kCLOCK_RootUart1 = (uint32_t)(&(CCM)->ROOT[95].TARGET_ROOT),  /*!< UART1 Clock control name.*/
    kCLOCK_RootUart2 = (uint32_t)(&(CCM)->ROOT[96].TARGET_ROOT),  /*!< UART2 Clock control name.*/
    kCLOCK_RootUart3 = (uint32_t)(&(CCM)->ROOT[97].TARGET_ROOT),  /*!< UART3 Clock control name.*/
    kCLOCK_RootUart4 = (uint32_t)(&(CCM)->ROOT[98].TARGET_ROOT),  /*!< UART4 Clock control name.*/
    kCLOCK_RootUart5 = (uint32_t)(&(CCM)->ROOT[99].TARGET_ROOT),  /*!< UART5 Clock control name.*/
    kCLOCK_RootUart6 = (uint32_t)(&(CCM)->ROOT[100].TARGET_ROOT), /*!< UART6 Clock control name.*/
    kCLOCK_RootUart7 = (uint32_t)(&(CCM)->ROOT[101].TARGET_ROOT), /*!< UART7 Clock control name.*/

    kCLOCK_RootEcspi1 = (uint32_t)(&(CCM)->ROOT[102].TARGET_ROOT), /*!< ECSPI1 Clock control name.*/
    kCLOCK_RootEcspi2 = (uint32_t)(&(CCM)->ROOT[103].TARGET_ROOT), /*!< ECSPI2 Clock control name.*/
    kCLOCK_RootEcspi3 = (uint32_t)(&(CCM)->ROOT[104].TARGET_ROOT), /*!< ECSPI3 Clock control name.*/
    kCLOCK_RootEcspi4 = (uint32_t)(&(CCM)->ROOT[105].TARGET_ROOT), /*!< ECSPI4 Clock control name.*/

    kCLOCK_RootPwm1 = (uint32_t)(&(CCM)->ROOT[106].TARGET_ROOT), /*!< PWM1 Clock control name.*/
    kCLOCK_RootPwm2 = (uint32_t)(&(CCM)->ROOT[107].TARGET_ROOT), /*!< PWM2 Clock control name.*/
    kCLOCK_RootPwm3 = (uint32_t)(&(CCM)->ROOT[108].TARGET_ROOT), /*!< PWM3 Clock control name.*/
    kCLOCK_RootPwm4 = (uint32_t)(&(CCM)->ROOT[109].TARGET_ROOT), /*!< PWM4 Clock control name.*/

    kCLOCK_RootGpt1 = (uint32_t)(&(CCM)->ROOT[114].TARGET_ROOT), /*!< GPT1 Clock control name.*/
    kCLOCK_RootGpt2 = (uint32_t)(&(CCM)->ROOT[115].TARGET_ROOT), /*!< GPT2 Clock control name.*/
    kCLOCK_RootGpt3 = (uint32_t)(&(CCM)->ROOT[116].TARGET_ROOT), /*!< GPT3 Clock control name.*/
    kCLOCK_RootGpt4 = (uint32_t)(&(CCM)->ROOT[117].TARGET_ROOT), /*!< GPT4 Clock control name.*/

    kCLOCK_RootWdog = (uint32_t)(&(CCM)->ROOT[119].TARGET_ROOT), /*!< WDOG Clock control name.*/
} clock_root_control_t;

/*! @brief Root clock select enumeration for CLOCK_GetClockRootFreq(). */
typedef enum _clock_root {
    kCLOCK_M4ClkRoot = 0, /*!< ARM Cortex-M4 Clock control name.*/
    kCLOCK_I2c1ClkRoot,   /*!< I2C1 Clock control name.*/
    kCLOCK_I2c2ClkRoot,   /*!< I2C2 Clock control name.*/
    kCLOCK_I2c3ClkRoot,   /*!< I2C3 Clock control name.*/
    kCLOCK_I2c4ClkRoot,   /*!< I2C4 Clock control name.*/
    kCLOCK_Uart1ClkRoot,  /*!< UART1 Clock control name.*/
    kCLOCK_Uart2ClkRoot,  /*!< UART2 Clock control name.*/
    kCLOCK_Uart3ClkRoot,  /*!< UART3 Clock control name.*/
    kCLOCK_Uart4ClkRoot,  /*!< UART4 Clock control name.*/
    kCLOCK_Uart5ClkRoot,  /*!< UART5 Clock control name.*/
    kCLOCK_Uart6ClkRoot,  /*!< UART6 Clock control name.*/
    kCLOCK_Uart7ClkRoot,  /*!< UART7 Clock control name.*/
    kCLOCK_Ecspi1ClkRoot, /*!< ECSPI1 Clock control name.*/
    kCLOCK_Ecspi2ClkRoot, /*!< ECSPI2 Clock control name.*/
    kCLOCK_Ecspi3ClkRoot, /*!< ECSPI3 Clock control name.*/
    kCLOCK_Ecspi4ClkRoot, /*!< ECSPI4 Clock control name.*/
    kCLOCK_Pwm1ClkRoot,   /*!< PWM1 Clock control name.*/
    kCLOCK_Pwm2ClkRoot,   /*!< PWM2 Clock control name.*/
    kCLOCK_Pwm3ClkRoot,   /*!< PWM3 Clock control name.*/
    kCLOCK_Pwm4ClkRoot,   /*!< PWM4 Clock control name.*/
    kCLOCK_Gpt1ClkRoot,   /*!< GPT1 Clock control name.*/
    kCLOCK_Gpt2ClkRoot,   /*!< GPT2 Clock control name.*/
    kCLOCK_Gpt3ClkRoot,   /*!< GPT3 Clock control name.*/
    kCLOCK_Gpt4ClkRoot,   /*!< GPT4 Clock control name.*/
    kCLOCK_WdogClkRoot,   /*!< WDOG Clock control name.*/
} clock_root_t;

/*! @brief Root clock select enumeration for ARM Cortex-M4 core (IMX7DRM 5.2, clk-imx7d.c arm_m4_sel[]). */
typedef enum _clock_rootmux_m4_clk_sel {
    kCLOCK_M4RootmuxOsc24M = 0U,      /*!< ARM Cortex-M4 Clock from OSC 24M.*/
    kCLOCK_M4RootmuxSysPll240M = 1U,  /*!< ARM Cortex-M4 Clock from PLL_SYS_MAIN_240M.*/
    kCLOCK_M4RootmuxEnetPll250M = 2U, /*!< ARM Cortex-M4 Clock from PLL_ENET_250M.*/
    kCLOCK_M4RootmuxSysPllPfd2 = 3U,  /*!< ARM Cortex-M4 Clock from PLL_SYS_PFD2_270M.*/
    kCLOCK_M4RootmuxDramPll533M = 4U, /*!< ARM Cortex-M4 Clock from PLL_DRAM_533M.*/
    kCLOCK_M4RootmuxAudioPll = 5U,    /*!< ARM Cortex-M4 Clock from PLL_AUDIO.*/
    kCLOCK_M4RootmuxVideoPll = 6U,    /*!< ARM Cortex-M4 Clock from PLL_VIDEO.*/
    kCLOCK_M4RootmuxUsbPll = 7U,      /*!< ARM Cortex-M4 Clock from PLL_USB_MAIN_480M.*/
} clock_rootmux_m4_clk_sel_t;

/*! @brief Root clock select enumeration for UART peripheral (clk-imx7d.c uartN_sel[]). */
typedef enum _clock_rootmux_uart_clk_sel {
    kCLOCK_UartRootmuxOsc24M = 0U,      /*!< UART Clock from OSC 24M.*/
    kCLOCK_UartRootmuxSysPll240M = 1U,  /*!< UART Clock from PLL_SYS_MAIN_240M.*/
    kCLOCK_UartRootmuxEnetPll40M = 2U,  /*!< UART Clock from PLL_ENET_40M.*/
    kCLOCK_UartRootmuxEnetPll100M = 3U, /*!< UART Clock from PLL_ENET_100M.*/
    kCLOCK_UartRootmuxSysPll = 4U,      /*!< UART Clock from PLL_SYS_MAIN (480M).*/
    kCLOCK_UartRootmuxExtClk2 = 5U,     /*!< UART Clock from External Clock2.*/
    kCLOCK_UartRootmuxExtClk34 = 6U,    /*!< UART Clock from External Clock3 (UART2/4/6) or 4 (UART1/3/5/7).*/
    kCLOCK_UartRootmuxUsbPll = 7U,      /*!< UART Clock from PLL_USB_MAIN_480M.*/
} clock_rootmux_uart_clk_sel_t;

/*! @brief Root clock select enumeration for I2C peripheral (clk-imx7d.c i2cN_sel[]). */
typedef enum _clock_rootmux_i2c_clk_sel {
    kCLOCK_I2cRootmuxOsc24M = 0U,         /*!< I2C Clock from OSC 24M.*/
    kCLOCK_I2cRootmuxSysPll120M = 1U,     /*!< I2C Clock from PLL_SYS_MAIN_120M.*/
    kCLOCK_I2cRootmuxEnetPll50M = 2U,     /*!< I2C Clock from PLL_ENET_50M.*/
    kCLOCK_I2cRootmuxDramPll533M = 3U,    /*!< I2C Clock from PLL_DRAM_533M.*/
    kCLOCK_I2cRootmuxAudioPll = 4U,       /*!< I2C Clock from PLL_AUDIO.*/
    kCLOCK_I2cRootmuxVideoPll = 5U,       /*!< I2C Clock from PLL_VIDEO.*/
    kCLOCK_I2cRootmuxUsbPll = 6U,         /*!< I2C Clock from PLL_USB_MAIN_480M.*/
    kCLOCK_I2cRootmuxSysPllPfd2Div2 = 7U, /*!< I2C Clock from PLL_SYS_PFD2_135M.*/
} clock_rootmux_i2c_clk_sel_t;

/*! @brief Root clock select enumeration for ECSPI peripheral (clk-imx7d.c ecspiN_sel[]). */
typedef enum _clock_rootmux_ecspi_clk_sel {
    kCLOCK_EcspiRootmuxOsc24M = 0U,      /*!< ECSPI Clock from OSC 24M.*/
    kCLOCK_EcspiRootmuxSysPll240M = 1U,  /*!< ECSPI Clock from PLL_SYS_MAIN_240M.*/
    kCLOCK_EcspiRootmuxEnetPll40M = 2U,  /*!< ECSPI Clock from PLL_ENET_40M.*/
    kCLOCK_EcspiRootmuxSysPll120M = 3U,  /*!< ECSPI Clock from PLL_SYS_MAIN_120M.*/
    kCLOCK_EcspiRootmuxSysPll = 4U,      /*!< ECSPI Clock from PLL_SYS_MAIN (480M).*/
    kCLOCK_EcspiRootmuxSysPllPfd4 = 5U,  /*!< ECSPI Clock from PLL_SYS_PFD4.*/
    kCLOCK_EcspiRootmuxEnetPll250M = 6U, /*!< ECSPI Clock from PLL_ENET_250M.*/
    kCLOCK_EcspiRootmuxUsbPll = 7U,      /*!< ECSPI Clock from PLL_USB_MAIN_480M.*/
} clock_rootmux_ecspi_clk_sel_t;

/*! @brief Root clock select enumeration for GPT peripheral (clk-imx7d.c gpt1_sel[]). */
typedef enum _clock_rootmux_gpt {
    kCLOCK_GptRootmuxOsc24M = 0U,      /*!< GPT Clock from OSC 24M.*/
    kCLOCK_GptRootmuxEnetPll100M = 1U, /*!< GPT Clock from PLL_ENET_100M.*/
    kCLOCK_GptRootmuxSysPllPfd0 = 2U,  /*!< GPT Clock from PLL_SYS_PFD0_392M.*/
    kCLOCK_GptRootmuxEnetPll40M = 3U,  /*!< GPT Clock from PLL_ENET_40M.*/
    kCLOCK_GptRootmuxVideoPll = 4U,    /*!< GPT Clock from PLL_VIDEO.*/
    kCLOCK_GptRootmuxRef1M = 5U,       /*!< GPT Clock from REF_1M (OSC 24M / 24).*/
    kCLOCK_GptRootmuxAudioPll = 6U,    /*!< GPT Clock from PLL_AUDIO.*/
    kCLOCK_GptRootmuxExtClk1 = 7U,     /*!< GPT Clock from External Clock1.*/
} clock_rootmux_gpt_t;

/*! @brief Root clock select enumeration for PWM peripheral (clk-imx7d.c pwm1_sel[]). */
typedef enum _clock_rootmux_pwm_clk_sel {
    kCLOCK_PwmRootmuxOsc24M = 0U,      /*!< PWM Clock from OSC 24M.*/
    kCLOCK_PwmRootmuxEnetPll100M = 1U, /*!< PWM Clock from PLL_ENET_100M.*/
    kCLOCK_PwmRootmuxSysPll120M = 2U,  /*!< PWM Clock from PLL_SYS_MAIN_120M.*/
    kCLOCK_PwmRootmuxEnetPll40M = 3U,  /*!< PWM Clock from PLL_ENET_40M.*/
    kCLOCK_PwmRootmuxAudioPll = 4U,    /*!< PWM Clock from PLL_AUDIO.*/
    kCLOCK_PwmRootmuxExtClk1 = 5U,     /*!< PWM Clock from External Clock1.*/
    kCLOCK_PwmRootmuxRef1M = 6U,       /*!< PWM Clock from REF_1M.*/
    kCLOCK_PwmRootmuxVideoPll = 7U,    /*!< PWM Clock from PLL_VIDEO.*/
} clock_rootmux_pwm_clk_sel_t;

/*! @brief Root clock select enumeration for WDOG peripheral (clk-imx7d.c wdog_sel[]). */
typedef enum _clock_rootmux_wdog_clk_sel {
    kCLOCK_WdogRootmuxOsc24M = 0U,         /*!< WDOG Clock from OSC 24M.*/
    kCLOCK_WdogRootmuxSysPllPfd2Div2 = 1U, /*!< WDOG Clock from PLL_SYS_PFD2_135M.*/
    kCLOCK_WdogRootmuxSysPll120M = 2U,     /*!< WDOG Clock from PLL_SYS_MAIN_120M.*/
    kCLOCK_WdogRootmuxDramPll533M = 3U,    /*!< WDOG Clock from PLL_DRAM_533M.*/
    kCLOCK_WdogRootmuxEnetPll125M = 4U,    /*!< WDOG Clock from PLL_ENET_125M.*/
    kCLOCK_WdogRootmuxUsbPll = 5U,         /*!< WDOG Clock from PLL_USB_MAIN_480M.*/
    kCLOCK_WdogRootmuxRef1M = 6U,          /*!< WDOG Clock from REF_1M.*/
    kCLOCK_WdogRootmuxSysPllPfd1Div2 = 7U, /*!< WDOG Clock from PLL_SYS_PFD1_166M.*/
} clock_rootmux_wdog_clk_sel_t;

/*! @brief CCM CCGR gate control values (written to all four domain fields; only the writer's own
 *  domain field takes effect, IMX7DRM Table 5-18). */
typedef enum _clock_gate_value {
    kCLOCK_ClockNotNeeded = 0x0U,        /*!< Clock always disabled.*/
    kCLOCK_ClockNeededRun = 0x1111U,     /*!< Clock enabled when CPU is running.*/
    kCLOCK_ClockNeededRunWait = 0x2222U, /*!< Clock enabled when CPU is running or in WAIT mode.*/
    kCLOCK_ClockNeededAll = 0x3333U,     /*!< Clock always enabled.*/
} clock_gate_value_t;

/*******************************************************************************
 * API
 ******************************************************************************/

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @name CCM Root Clock Setting
 * @{
 */

/*!
 * @brief Set clock root mux.
 * User maybe need to set more than one mux ROOT according to the clock tree
 * description in the reference manual.
 *
 * @param rootClk Root clock control (see @ref clock_root_control_t enumeration).
 * @param mux Root mux value (see _ccm_rootmux_xxx enumeration).
 */
static inline void CLOCK_SetRootMux(clock_root_control_t rootClk, uint32_t mux) {
    CCM_REG(rootClk) = (CCM_REG(rootClk) & (~CCM_TARGET_ROOT_MUX_MASK)) | CCM_TARGET_ROOT_MUX(mux);
}

/*!
 * @brief Get clock root mux.
 *
 * @param rootClk Root clock control (see @ref clock_root_control_t enumeration).
 * @return Root mux value (see _ccm_rootmux_xxx enumeration).
 */
static inline uint32_t CLOCK_GetRootMux(clock_root_control_t rootClk) {
    return (CCM_REG(rootClk) & CCM_TARGET_ROOT_MUX_MASK) >> CCM_TARGET_ROOT_MUX_SHIFT;
}

/*!
 * @brief Enable clock root
 *
 * @param rootClk Root clock control (see @ref clock_root_control_t enumeration)
 */
static inline void CLOCK_EnableRoot(clock_root_control_t rootClk) {
    CCM_REG_SET(rootClk) = CCM_TARGET_ROOT_SET_ENABLE_MASK;
}

/*!
 * @brief Disable clock root
 *
 * @param rootClk Root control (see @ref clock_root_control_t enumeration)
 */
static inline void CLOCK_DisableRoot(clock_root_control_t rootClk) {
    CCM_REG_CLR(rootClk) = CCM_TARGET_ROOT_CLR_ENABLE_MASK;
}

/*!
 * @brief Check whether clock root is enabled
 *
 * @param rootClk Root control (see @ref clock_root_control_t enumeration)
 * @return CCM root enabled or not.
 *         - true: Clock root is enabled.
 *         - false: Clock root is disabled.
 */
static inline bool CLOCK_IsRootEnabled(clock_root_control_t rootClk) {
    return (bool)(CCM_REG(rootClk) & CCM_TARGET_ROOT_ENABLE_MASK);
}

/*!
 * @brief Update clock root in one step, for dynamical clock switching
 * Note: The PRE and POST dividers in this function are the actually divider, software will map it to register value
 *
 * @param ccmRootClk Root control (see @ref clock_root_control_t enumeration)
 * @param mux root mux value (see _ccm_rootmux_xxx enumeration)
 * @param pre Pre divider value (1-8)
 * @param post Post divider value (1-64)
 */
void CLOCK_UpdateRoot(clock_root_control_t ccmRootClk, uint32_t mux, uint32_t pre, uint32_t post);

/*!
 * @brief Set root clock divider
 * Note: The PRE and POST dividers in this function are the actually divider, software will map it to register value
 *
 * @param ccmRootClk Root control (see @ref clock_root_control_t enumeration)
 * @param pre Pre divider value (1-8)
 * @param post Post divider value (1-64)
 */
void CLOCK_SetRootDivider(clock_root_control_t ccmRootClk, uint32_t pre, uint32_t post);

/*!
 * @brief Get clock root PRE_PODF.
 * In this function, the register PRE_PODF value + 1 will be returned.
 *
 * @param rootClk Root clock name (see @ref clock_root_control_t enumeration).
 * @return Root Pre divider value.
 */
static inline uint32_t CLOCK_GetRootPreDivider(clock_root_control_t rootClk) {
    return ((CCM_REG(rootClk) & CCM_TARGET_ROOT_PRE_PODF_MASK) >> CCM_TARGET_ROOT_PRE_PODF_SHIFT) + 1U;
}

/*!
 * @brief Get clock root POST_PODF.
 * In this function, the register POST_PODF value + 1 will be returned.
 *
 * @param rootClk Root clock name (see @ref clock_root_control_t enumeration).
 * @return Root Post divider value.
 */
static inline uint32_t CLOCK_GetRootPostDivider(clock_root_control_t rootClk) {
    return ((CCM_REG(rootClk) & CCM_TARGET_ROOT_POST_PODF_MASK) >> CCM_TARGET_ROOT_POST_PODF_SHIFT) + 1U;
}

/* @} */

/*!
 * @name CCM Gate Control
 * @{
 */

/*!
 * @brief Set CCGR gate control for each module
 * User should set specific gate for each module according to the description
 * of the table of system clocks, gating and override in CCM chapter of
 * reference manual. Take care of that one module may need to set more than
 * one clock gate.
 *
 * @param ccmGate Gate control register address (e.g. CCM_TUPLE_CCGR(kCLOCK_Uart2)).
 * @param control Gate control value (see @ref clock_gate_value_t).
 */
static inline void CLOCK_ControlGate(uint32_t ccmGate, clock_gate_value_t control) {
    CCM_REG(ccmGate) = (uint32_t)control;
}

/*!
 * @brief Enable CCGR clock gate and root clock gate for each module
 * User should set specific gate for each module according to the description
 * of the table of system clocks, gating and override in CCM chapter of
 * reference manual. Take care of that one module may need to set more than
 * one clock gate.
 *
 * @param ccmGate Gate control for each module (see @ref clock_ip_name_t enumeration).
 */
void CLOCK_EnableClock(clock_ip_name_t ccmGate);

/*!
 * @brief Disable CCGR clock gate for the each module
 * User should set specific gate for each module according to the description
 * of the table of system clocks, gating and override in CCM chapter of
 * reference manual. Take care of that one module may need to set more than
 * one clock gate.
 * Note: with the M4 in RDC domain 0 this also gates the clock for Linux.
 *
 * @param ccmGate Gate control for each module (see @ref clock_ip_name_t enumeration).
 */
void CLOCK_DisableClock(clock_ip_name_t ccmGate);

/* @} */

/*!
 * @name CCM Get frequency
 * @{
 */

/*!
 * @brief Gets the clock frequency for a specific clock name.
 *
 * @param clockName Clock names defined in clock_name_t
 * @return Clock frequency value in hertz (0 if the source is not evaluated by this driver)
 */
uint32_t CLOCK_GetFreq(clock_name_t clockName);

/*!
 * @brief Gets the frequency of selected clock root.
 *
 * @param clockRoot The clock root used to get the frequency, please refer to @ref clock_root_t.
 * @return The frequency of selected clock root (0 if its source is not evaluated by this driver).
 */
uint32_t CLOCK_GetClockRootFreq(clock_root_t clockRoot);

/*!
 * @brief Get the CCM Cortex M4 core frequency.
 *
 * @return  Clock frequency; If the clock is invalid, returns 0.
 */
uint32_t CLOCK_GetCoreM4Freq(void);

/* @} */

#if defined(__cplusplus)
}
#endif /* __cplusplus */

/*! @} */

#endif /* _FSL_CLOCK_H_ */

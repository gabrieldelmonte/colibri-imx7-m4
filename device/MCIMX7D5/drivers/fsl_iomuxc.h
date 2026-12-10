/*
 * Copyright 2016 Freescale Semiconductor, Inc.
 * Copyright 2016-2020 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
/*
 * i.MX 7Dual (MCIMX7D5) Cortex-M4 IOMUXC driver for the Colibri iMX7D port: API from the i.MX 8M Quad
 * MCUXpresso SDK fsl_iomuxc.h (unchanged), pad table replaced by i.MX 7Dual pads taken from the reference manual.
 */
#ifndef _FSL_IOMUXC_H_
#define _FSL_IOMUXC_H_

#include "fsl_common.h"

/*!
 * @addtogroup iomuxc_driver
 * @{
 */

/*! @file */

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/* Component ID definition, used by tools. */
#ifndef FSL_COMPONENT_ID
#define FSL_COMPONENT_ID "platform.drivers.iomuxc"
#endif

/*! @name Driver version */
/*@{*/
/*! @brief IOMUXC driver version 2.0.1. */
#define FSL_IOMUXC_DRIVER_VERSION (MAKE_VERSION(2, 0, 1))
/*@}*/

/*!
 * @name Pin function ID
 * The pin function ID is a tuple of \<muxRegister muxMode inputRegister inputDaisy configRegister\>
 *
 * @{
 */
/*
 * i.MX 7Dual pad functions used by this repository (Colibri iMX7D Cortex-M4 port).
 * Format: <mux register>, <mux mode>, <input select register>, <daisy>, <pad control register>
 * Values from the i.MX 7Dual Applications Processor Reference Manual (IMX7DRM Rev. 1, 01/2018):
 *   IOMUXC_SW_MUX_CTL_PAD_UART2_RX_DATA  0x30330130  (8.2.7.72)  ALT0 = UART2 RX_DATA
 *   IOMUXC_SW_MUX_CTL_PAD_UART2_TX_DATA  0x30330134  (8.2.7.73)  ALT0 = UART2 TX_DATA
 *   IOMUXC_SW_PAD_CTL_PAD_UART2_RX_DATA  0x303303A0, IOMUXC_SW_PAD_CTL_PAD_UART2_TX_DATA 0x303303A4
 *   IOMUXC_UART2_RX_DATA_SELECT_INPUT    0x303306FC  (8.2.7.443) DAISY 2 = pad UART2_RX_DATA ALT0,
 *                                                                DAISY 3 = pad UART2_TX_DATA ALT0
 * Colibri UART_B uses UART2 in DTE mode (UFCR[DCEDTE] = 1): the UART transmits on pad UART2_RX_DATA
 * (SODIMM 38) and receives on pad UART2_TX_DATA (SODIMM 36, DAISY 3).
 * To add a pad: take the SW_MUX_CTL/SW_PAD_CTL register addresses, the ALT mode and, for inputs, the
 * SELECT_INPUT register and DAISY value of that pad from IMX7DRM chapter 8.2.7 (IOMUXC memory map).
 */

/* DCE mode (UFCR[DCEDTE] = 0): RX on pad UART2_RX_DATA, TX on pad UART2_TX_DATA */
#define IOMUXC_UART2_RX_DATA_UART2_RX_DATA 0x30330130, 0x0, 0x303306FC, 0x2, 0x303303A0
#define IOMUXC_UART2_TX_DATA_UART2_TX_DATA 0x30330134, 0x0, 0x00000000, 0x0, 0x303303A4
/* DTE mode (UFCR[DCEDTE] = 1, Colibri UART_B): TX on pad UART2_RX_DATA, RX on pad UART2_TX_DATA */
#define IOMUXC_UART2_RX_DATA_UART2_DTE_TX  0x30330130, 0x0, 0x00000000, 0x0, 0x303303A0
#define IOMUXC_UART2_TX_DATA_UART2_DTE_RX  0x30330134, 0x0, 0x303306FC, 0x3, 0x303303A4

/*@}*/

#if defined(__cplusplus)
extern "C" {
#endif /*__cplusplus */

/*! @name Configuration */
/*@{*/

/*!
 * @brief Sets the IOMUXC pin mux mode.
 * @note The first five parameters can be filled with the pin function ID macros.
 *
 * This is an example to set the I2C4_SDA as the pwm1_OUT:
 * @code
 * IOMUXC_SetPinMux(IOMUXC_I2C4_SDA_PWM1_OUT, 0);
 * @endcode
 *
 *
 * @param muxRegister    The pin mux register_
 * @param muxMode        The pin mux mode_
 * @param inputRegister  The select input register_
 * @param inputDaisy     The input daisy_
 * @param configRegister The config register_
 * @param inputOnfield   The pad->module input inversion_
 */
static inline void IOMUXC_SetPinMux(uint32_t muxRegister, uint32_t muxMode, uint32_t inputRegister, uint32_t inputDaisy,
                                    uint32_t configRegister, uint32_t inputOnfield) {
    *((volatile uint32_t *)muxRegister) =
        IOMUXC_SW_MUX_CTL_PAD_MUX_MODE(muxMode) | IOMUXC_SW_MUX_CTL_PAD_SION(inputOnfield);

    if (inputRegister)
        *((volatile uint32_t *)inputRegister) = IOMUXC_SELECT_INPUT_DAISY(inputDaisy);
}
/*!
 * @brief Sets the IOMUXC pin configuration.
 * @note The previous five parameters can be filled with the pin function ID macros.
 *
 * This is an example to set pin configuration for IOMUXC_I2C4_SDA_PWM1_OUT:
 * @code
 * IOMUXC_SetPinConfig(IOMUXC_I2C4_SDA_PWM1_OUT, IOMUXC_SW_PAD_CTL_PAD_ODE_MASK | IOMUXC0_SW_PAD_CTL_PAD_DSE(2U))
 * @endcode
 *
 * @param muxRegister    The pin mux register_
 * @param muxMode        The pin mux mode_
 * @param inputRegister  The select input register_
 * @param inputDaisy     The input daisy_
 * @param configRegister The config register_
 * @param configValue    The pin config value_
 */
static inline void IOMUXC_SetPinConfig(uint32_t muxRegister, uint32_t muxMode, uint32_t inputRegister,
                                       uint32_t inputDaisy, uint32_t configRegister, uint32_t configValue) {
    if (configRegister)
        *((volatile uint32_t *)configRegister) = configValue;
}
/*@}*/

#if defined(__cplusplus)
}
#endif /*__cplusplus */

/*! @}*/

#endif /* _FSL_IOMUXC_H_ */

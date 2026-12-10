/*
 * Copyright 2014-2016 Freescale Semiconductor, Inc.
 * Copyright 2016-2024 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * i.MX7D (MCIMX7D5) Cortex-M4 for the Colibri iMX7D port (derived from MIMX8MQ6/fsl_device_registers.h).
 */

#ifndef __FSL_DEVICE_REGISTERS_H__
#define __FSL_DEVICE_REGISTERS_H__

/*
 * Include the cpu specific register header files.
 *
 * The CPU macro should be declared in the project or makefile.
 */
#if (defined(CPU_MCIMX7D5_cm4))

#if defined(CMSIS_RTE_PROJECT)
#include "RTE_Components.h"
#endif

#include "MCIMX7D5_cm4.h"

#else
#error "No valid CPU defined!"
#endif

#endif /* __FSL_DEVICE_REGISTERS_H__ */

/*******************************************************************************
 * EOF
 ******************************************************************************/

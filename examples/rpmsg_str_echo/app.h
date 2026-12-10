/*
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2016-2020 NXP
 * All rights reserved.
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*${macro:start}*/
#define RPMSG_LITE_SHMEM_BASE         (VDEV0_VRING_BASE)
#define RPMSG_LITE_LINK_ID            (RL_PLATFORM_IMX8MQ_M4_USER_LINK_ID)
/* Colibri iMX7D with an upstream Linux kernel: the rpmsg_tty driver binds to "rpmsg-tty"
 * (drivers/tty/rpmsg_tty.c) and creates /dev/ttyRPMSGn. The SDK default "rpmsg-virtual-tty-channel-1"
 * is only known to NXP's downstream imx_rpmsg_tty driver. */
#define RPMSG_LITE_NS_ANNOUNCE_STRING "rpmsg-tty"
/*${macro:end}*/

/*******************************************************************************
 * Prototypes
 ******************************************************************************/
/*${prototype:start}*/
void BOARD_InitHardware(void);
/*${prototype:end}*/

#endif /* _APP_H_ */

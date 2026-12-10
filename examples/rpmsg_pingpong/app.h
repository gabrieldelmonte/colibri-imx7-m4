/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _APP_H_
#define _APP_H_

#define RPMSG_LITE_SHMEM_BASE         (VDEV0_VRING_BASE)
#define RPMSG_LITE_LINK_ID            (RL_PLATFORM_IMX8MQ_M4_USER_LINK_ID)
/* The upstream Linux rpmsg_char driver binds to "rpmsg-raw" and creates /dev/rpmsgN for the channel. */
#define RPMSG_LITE_NS_ANNOUNCE_STRING "rpmsg-raw"
/* Local endpoint address of the M4 (Linux sees it as the channel's destination address). */
#define LOCAL_EPT_ADDR                (30U)

#endif /* _APP_H_ */

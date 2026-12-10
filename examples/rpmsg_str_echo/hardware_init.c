/*
 * Copyright (c) 2016, Freescale Semiconductor, Inc.
 * Copyright 2016-2024 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Colibri iMX7D: board init via BOARD_InitBoard() (derived from the MCUXpresso SDK evkmimx8mq
 * rpmsg_lite_str_echo_rtos hardware_init.c).
 */

#include "board.h"
#include "rsc_table.h"
#include "app.h"

void BOARD_InitHardware(void) {
    BOARD_InitBoard();
    /* MU-B state of a previous firmware must not swallow Linux's first kick */
    BOARD_ResetRpmsgMu();
    /* resource table into the shared memory (rsc-table node of the Linux overlay) */
    copyResourceTable();
}

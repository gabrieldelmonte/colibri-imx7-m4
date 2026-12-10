/*
 * Copyright (c) 2014, Mentor Graphics Corporation
 * All rights reserved.
 * Copyright (c) 2015 Xilinx, Inc. All rights reserved.
 * Copyright 2020 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* This file populates resource table for BM remote
 * for use by the Linux Master */

/*
 * Colibri iMX7D: derived from the MCUXpresso SDK evkmimx8mq rsc_table.c. copyResourceTable() no longer
 * writes the table to VDEV0_VRING_BASE (the start of vring 0) and leaves a table that Linux already placed
 * in the rsc-table region alone; see the comment in copyResourceTable().
 */

#include "board.h"
#include "rsc_table.h"
#include "rpmsg_lite.h"
#include <stdbool.h>
#include <string.h>

#define NUM_VRINGS 0x02

/* Place resource table in special ELF section */
#if defined(__ARMCC_VERSION) || defined(__GNUC__)
__attribute__((section(".resource_table")))
#elif defined(__ICCARM__)
#pragma location = ".resource_table"
#else
#error Compiler not supported!
#endif

const struct remote_resource_table resources = {
    /* Version */
    1,

    /* NUmber of table entries */
    NO_RESOURCE_ENTRIES,
    /* reserved fields */
    {
        0,
        0,
    },

    /* Offsets of rsc entries */
    {
        offsetof(struct remote_resource_table, user_vdev),
    },

    /* SRTM virtio device entry */
    {
        RSC_VDEV,
        7,
        0,
        RSC_VDEV_FEATURE_NS,
        0,
        0,
        0,
        NUM_VRINGS,
        {0, 0},
    },

    /* Vring rsc entry - part of vdev rsc entry */
    {VDEV0_VRING_BASE, VRING_ALIGN, RL_BUFFER_COUNT, 0, 0},
    {VDEV0_VRING_BASE + VRING_SIZE, VRING_ALIGN, RL_BUFFER_COUNT, 1, 0},
};

/* True if the rsc-table region already holds this firmware's resource table (header and vdev entry; the fields
 * Linux updates at run time, like status, features and vring addresses, are not compared). */
static bool resourceTableInPlace(const volatile struct remote_resource_table *rsc) {
    return (rsc->version == resources.version) && (rsc->num == resources.num) &&
           (rsc->offset[0] == resources.offset[0]) && (rsc->user_vdev.type == resources.user_vdev.type) &&
           (rsc->user_vdev.id == resources.user_vdev.id) &&
           (rsc->user_vdev.num_of_vrings == resources.user_vdev.num_of_vrings);
}

void copyResourceTable(void) {
    volatile struct remote_resource_table *rsc =
        (volatile struct remote_resource_table *)(VDEV0_VRING_BASE + RESOURCE_TABLE_OFFSET);

    /*
     * The SDK version also copied the table to VDEV0_VRING_BASE "for backward compatibility". That address is
     * the start of vring 0: when Linux had already set up the vrings (RPMsg modules loaded, so Linux probes the
     * virtio device right after starting the M4), the copy overwrote the first buffer descriptors and the M4's
     * first message went to a wrong address. Removed.
     *
     * When Linux remoteproc starts the M4, it copies the resource table from the ELF into the rsc-table region
     * itself, before releasing the M4, and then updates it (vdev status, negotiated features) while the M4
     * boots. Copying it again here would undo those updates, so the copy is only made if no table is there
     * yet: when the M4 was started by U-Boot and Linux will attach to it (U-Boot's cm_boot clears the region
     * first).
     */
    if (!resourceTableInPlace(rsc)) {
        memcpy((void *)rsc, &resources, sizeof(resources));
        __DSB();
    }
}

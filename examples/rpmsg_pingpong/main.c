/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * rpmsg_pingpong (remote side): announces the channel "rpmsg-raw" to Linux and answers every ping.
 *
 * Protocol (shared with linux/rpmsg_pingpong/rpmsg_pingpong.c):
 *   ping: 4 bytes, little-endian uint32 counter N sent by Linux
 *   pong: 4 bytes, N + 1, sent back to the sender
 * Messages of any other length are echoed back unchanged. The firmware never stops, so the Linux tool
 * can be run again at any time.
 */

#include <stdint.h>
#include <string.h>
#include "rpmsg_lite.h"
#include "rpmsg_queue.h"
#include "rpmsg_ns.h"
#include "board.h"
#include "rsc_table.h"
#include "fsl_debug_console.h"
#include "FreeRTOS.h"
#include "task.h"
#include "app.h"

#define APP_TASK_STACK_SIZE (256U)

static TaskHandle_t s_appTask = NULL;

static void app_task(void *param) {
    struct rpmsg_lite_instance *rpmsg;
    struct rpmsg_lite_endpoint *ept;
    rpmsg_queue_handle queue;
    uint32_t remoteAddr;
    uint32_t len;
    uint32_t count = 0U;
    static char rxBuf[RL_BUFFER_PAYLOAD_SIZE]; /* static: keeps the 256-word task stack small */

    (void)param;

    PRINTF("\r\n%s Cortex-M4: RPMsg ping-pong (remote side)\r\n", BOARD_NAME);
    PRINTF("Shared memory at 0x%x, waiting for Linux...\r\n", (unsigned int)RPMSG_LITE_SHMEM_BASE);

    rpmsg = rpmsg_lite_remote_init((void *)RPMSG_LITE_SHMEM_BASE, RPMSG_LITE_LINK_ID, RL_NO_FLAGS);
    (void)rpmsg_lite_wait_for_link_up(rpmsg, RL_BLOCK);
    PRINTF("Link is up.\r\n");

    queue = rpmsg_queue_create(rpmsg);
    ept = rpmsg_lite_create_ept(rpmsg, LOCAL_EPT_ADDR, rpmsg_queue_rx_cb, queue);
    if ((queue == RL_NULL) || (ept == RL_NULL)) {
        PRINTF("Failed to create the endpoint.\r\n");
        vTaskSuspend(NULL);
    }

    /* Give Linux time to register its name-service handler before announcing the channel
     * (same delay as in the MCUXpresso SDK rpmsg-lite examples). */
    SDK_DelayAtLeastUs(1000000U, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
    (void)rpmsg_ns_announce(rpmsg, ept, RPMSG_LITE_NS_ANNOUNCE_STRING, (uint32_t)RL_NS_CREATE);
    PRINTF("Name service \"%s\" announced (endpoint %u), waiting for pings...\r\n", RPMSG_LITE_NS_ANNOUNCE_STRING,
           (unsigned int)LOCAL_EPT_ADDR);

    while (1) {
        if (rpmsg_queue_recv(rpmsg, queue, &remoteAddr, rxBuf, sizeof(rxBuf), &len, RL_BLOCK) != RL_SUCCESS)
            continue;

        if (len == sizeof(uint32_t)) {
            uint32_t value;

            (void)memcpy(&value, rxBuf, sizeof(value));
            value++;
            (void)rpmsg_lite_send(rpmsg, ept, remoteAddr, (char *)&value, sizeof(value), RL_BLOCK);

            count++;
            /* print the first pings, then every 1000th, so the console does not slow the exchange down */
            if ((count <= 3U) || ((count % 1000U) == 0U)) {
                PRINTF("ping %u from 0x%x -> pong %u (total %u)\r\n", (unsigned int)(value - 1U),
                       (unsigned int)remoteAddr, (unsigned int)value, (unsigned int)count);
            }
        } else {
            (void)rpmsg_lite_send(rpmsg, ept, remoteAddr, rxBuf, len, RL_BLOCK);
            PRINTF("echoed %u bytes from 0x%x\r\n", (unsigned int)len, (unsigned int)remoteAddr);
        }
    }
}

int main(void) {
    BOARD_InitBoard();
    /* MU-B state of a previous firmware must not swallow Linux's first kick */
    BOARD_ResetRpmsgMu();
    /* resource table into the shared memory (rsc-table node of the Linux overlay) */
    copyResourceTable();

    if (xTaskCreate(app_task, "APP_TASK", APP_TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1U, &s_appTask) != pdPASS) {
        PRINTF("Failed to create the application task.\r\n");
        while (1) {
        }
    }
    vTaskStartScheduler();

    PRINTF("Failed to start FreeRTOS.\r\n");
    while (1) {
    }
}

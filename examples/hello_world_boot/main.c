/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * hello_world_boot: start this firmware from U-Boot (bootaux) and let Linux boot normally. The M4 prints
 * an uptime line every second on the debug console (Colibri UART_B), so a gap or a stop in the output shows
 * whether the M4 survives the Linux boot.
 *
 * Two things the Linux boot does to a running M4 are handled here:
 *  1. Linux switches off clocks that no Linux driver uses (clk_disable_unused, late in the boot), including
 *     the UART2 clock. The debug console switches the UART2 clock gate and root enable on again before every
 *     access (BOARD_DebugConsoleKeepClock, called by common/fsl_debug_console.c), as in all examples.
 *     Alternative: add "clk_ignore_unused" to the kernel command line.
 *  2. With the overlay linux/overlays/colibri-imx7d-m4-rpmsg.dtso, Linux remoteproc finds the M4 running and
 *     attaches to it; it reads the resource table at 0xAFFFF000. The firmware writes a valid empty table
 *     there at start-up.
 * The overlay is required: it makes Linux keep the M4 core clock (remoteproc node) and the OCRAM_S clock on.
 */

#include <stdint.h>
#include "board.h"
#include "fsl_debug_console.h"

/* Empty resource table (version 1, no entries), see remoteproc.h / Linux struct resource_table. */
typedef struct {
    uint32_t ver;
    uint32_t num;
    uint32_t reserved[2];
} empty_resource_table_t;

static volatile uint32_t s_msTicks;

void SysTick_Handler(void) {
    s_msTicks++;
}

static void write_empty_resource_table(void) {
    /* DDR address shared with Linux (rsc-table node of the overlay); BOARD_InitMemory() maps DDR as
     * non-cacheable device memory, so plain stores reach memory directly. */
    volatile empty_resource_table_t *rsc =
        (volatile empty_resource_table_t *)(VDEV0_VRING_BASE + RESOURCE_TABLE_OFFSET);

    rsc->ver = 1U;
    rsc->num = 0U;
    rsc->reserved[0] = 0U;
    rsc->reserved[1] = 0U;
    __DSB();
}

int main(void) {
    uint32_t seconds = 0U;
    uint32_t nextTick = 1000U;

    BOARD_InitBoard();
    write_empty_resource_table();

    (void)SysTick_Config(SystemCoreClock / 1000U);

    PRINTF("\r\n%s Cortex-M4: hello_world_boot started.\r\n", BOARD_NAME);
    PRINTF("Printing one line per second; boot Linux now and watch this console.\r\n");

    while (1) {
        /* Busy polling on purpose (no WFI): keeps the M4 out of any low-power state the GPC could apply
         * while Linux boots, so the test only shows the effects described above. */
        if ((int32_t)(s_msTicks - nextTick) >= 0) {
            nextTick += 1000U;
            seconds++;
            PRINTF("[M4] uptime %u s\r\n", (unsigned int)seconds);
        }
    }
}

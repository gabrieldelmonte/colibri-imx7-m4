/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * hello_world: prints a banner on the debug console (Colibri UART_B) and echoes every received character.
 * Can be started from U-Boot (bootaux, .elf or .bin) or from Linux (remoteproc, .elf).
 */

#include "board.h"
#include "fsl_debug_console.h"

int main(void) {
    int ch;

    BOARD_InitBoard();

    PRINTF("\r\n%s Cortex-M4: hello world.\r\n", BOARD_NAME);
    PRINTF("Core clock %u Hz.\r\n", (unsigned int)SystemCoreClock);

    while (1) {
        ch = GETCHAR();
        if (ch >= 0)
            (void)PUTCHAR(ch);
    }
}

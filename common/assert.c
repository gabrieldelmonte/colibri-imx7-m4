/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * assert() handler for newlib: report on the debug console and stop.
 * Replaces newlib's __assert_func, which would pull in the stdio printf machinery.
 * Only used in debug builds (release builds define NDEBUG).
 */

#include "fsl_debug_console.h"

void __assert_func(const char *file, int line, const char *func, const char *failedExpr);

void __assert_func(const char *file, int line, const char *func, const char *failedExpr) {
    (void)PRINTF("ASSERT ERROR \"%s\": file \"%s\" line %d function \"%s\"\r\n", failedExpr, file, line,
                 (func != NULL) ? func : "?");
    __disable_irq();
    while (1) {
        /* stop here (no BKPT: without a debugger attached it would raise a HardFault) */
    }
}

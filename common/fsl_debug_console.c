/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Minimal blocking debug console on the iUART driver (see fsl_debug_console.h).
 */

#include <stdbool.h>
#include <stddef.h>
#include "fsl_debug_console.h"
#include "fsl_uart.h"

static UART_Type *s_consoleUart = NULL;

/*
 * Optional board hook, called before every access to the console UART. On the Colibri iMX7D it switches the UART
 * clock on again: when the M4 was started by U-Boot, Linux switches off clocks no Linux driver uses while it
 * boots (clk_disable_unused), the console UART's included, and an M4 access to a UART without clock stalls the
 * M4. Weak, so a board without the hook links too.
 */
extern void BOARD_DebugConsoleKeepClock(void) __attribute__((weak));

static inline void keep_clock(void) {
    if (BOARD_DebugConsoleKeepClock != NULL)
        BOARD_DebugConsoleKeepClock();
}

status_t DbgConsole_Init(uint8_t instance, uint32_t baudRate, serial_port_type_t device, uint32_t clkSrcFreq) {
    static UART_Type *const s_uartBases[] = UART_BASE_PTRS;
    uart_config_t config;
    status_t status;

    if ((device != kSerialPort_Uart) || (instance == 0U) ||
        (instance >= (sizeof(s_uartBases) / sizeof(s_uartBases[0])))) {
        return kStatus_InvalidArgument;
    }

    UART_GetDefaultConfig(&config);
    config.baudRate_Bps = baudRate;
    config.enableTx = true;
    config.enableRx = true;

    status = UART_Init(s_uartBases[instance], &config, clkSrcFreq);
    if (status == kStatus_Success)
        s_consoleUart = s_uartBases[instance];
    return status;
}

status_t DbgConsole_Deinit(void) {
    s_consoleUart = NULL;
    return kStatus_Success;
}

/* Own polling loops instead of UART_WriteBlocking/UART_ReadBlocking, so the clock hook also runs while waiting. */
int DbgConsole_Putchar(int ch) {
    if (s_consoleUart == NULL)
        return -1;
    do {
        keep_clock();
    } while (!UART_GetStatusFlag(s_consoleUart, kUART_TxReadyFlag));
    UART_WriteByte(s_consoleUart, (uint8_t)ch);
    return ch;
}

int DbgConsole_Getchar(void) {
    if (s_consoleUart == NULL)
        return -1;
    do {
        keep_clock();
    } while (!UART_GetStatusFlag(s_consoleUart, kUART_RxDataReadyFlag));
    return (int)UART_ReadByte(s_consoleUart);
}

/*******************************************************************************
 * Formatter
 ******************************************************************************/

#define FLAG_LEFT  (1U << 0) /* '-' */
#define FLAG_ZERO  (1U << 1) /* '0' */
#define FLAG_PLUS  (1U << 2) /* '+' */
#define FLAG_SPACE (1U << 3) /* ' ' */

static int put_repeat(char c, int n) {
    int i;

    for (i = 0; i < n; i++)
        (void)DbgConsole_Putchar(c);
    return (n > 0) ? n : 0;
}

/* Output one converted field: optional sign/prefix, zero padding up to precision, then the digits/text,
 * padded to the field width. */
static int put_field(const char *body, int len, const char *prefix, int zeros, int width, uint32_t flags) {
    int plen = 0;
    int total;
    int count = 0;

    while ((prefix != NULL) && (prefix[plen] != '\0'))
        plen++;
    total = plen + zeros + len;

    if (((flags & FLAG_LEFT) == 0U) && ((flags & FLAG_ZERO) == 0U))
        count += put_repeat(' ', width - total);
    for (int i = 0; i < plen; i++)
        (void)DbgConsole_Putchar(prefix[i]);
    count += plen;
    if (((flags & FLAG_LEFT) == 0U) && ((flags & FLAG_ZERO) != 0U))
        count += put_repeat('0', width - total);
    count += put_repeat('0', zeros);
    for (int i = 0; i < len; i++)
        (void)DbgConsole_Putchar(body[i]);
    count += len;
    if ((flags & FLAG_LEFT) != 0U)
        count += put_repeat(' ', width - total);
    return count;
}

int DbgConsole_Vprintf(const char *fmt, va_list ap) {
    int count = 0;

    if (s_consoleUart == NULL)
        return -1;

    while (*fmt != '\0') {
        uint32_t flags = 0U;
        int width = 0;
        int precision = -1;
        int lng = 0;  /* -2 hh, -1 h, 0 int, 1 long, 2 long long, 3 size_t */
        char buf[24]; /* enough for 64-bit octal */
        int len;
        char c;

        if (*fmt != '%') {
            (void)DbgConsole_Putchar(*fmt++);
            count++;
            continue;
        }
        fmt++;

        /* flags */
        while (1) {
            if (*fmt == '-')
                flags |= FLAG_LEFT;
            else if (*fmt == '0')
                flags |= FLAG_ZERO;
            else if (*fmt == '+')
                flags |= FLAG_PLUS;
            else if (*fmt == ' ')
                flags |= FLAG_SPACE;
            else
                break;
            fmt++;
        }
        /* width */
        if (*fmt == '*') {
            width = va_arg(ap, int);
            if (width < 0) {
                flags |= FLAG_LEFT;
                width = -width;
            }
            fmt++;
        } else {
            while ((*fmt >= '0') && (*fmt <= '9'))
                width = (width * 10) + (*fmt++ - '0');
        }
        /* precision */
        if (*fmt == '.') {
            fmt++;
            precision = 0;
            if (*fmt == '*') {
                precision = va_arg(ap, int);
                fmt++;
            } else {
                while ((*fmt >= '0') && (*fmt <= '9'))
                    precision = (precision * 10) + (*fmt++ - '0');
            }
        }
        /* length */
        if (*fmt == 'h') {
            lng = -1;
            if (*++fmt == 'h') {
                lng = -2;
                fmt++;
            }
        } else if (*fmt == 'l') {
            lng = 1;
            if (*++fmt == 'l') {
                lng = 2;
                fmt++;
            }
        } else if (*fmt == 'z') {
            lng = 3;
            fmt++;
        }

        c = *fmt;
        if (c == '\0')
            break;
        fmt++;

        switch (c) {
            case 'c':
                buf[0] = (char)va_arg(ap, int);
                count += put_field(buf, 1, NULL, 0, width, flags & FLAG_LEFT);
                break;

            case 's': {
                const char *s = va_arg(ap, const char *);
                if (s == NULL)
                    s = "(null)";
                for (len = 0; (s[len] != '\0') && ((precision < 0) || (len < precision)); len++) {
                }
                count += put_field(s, len, NULL, 0, width, flags & FLAG_LEFT);
                break;
            }

            case 'd':
            case 'i':
            case 'u':
            case 'x':
            case 'X':
            case 'o':
            case 'p': {
                unsigned long long v;
                bool neg = false;
                unsigned base = 10U;
                const char *digits = "0123456789abcdef";
                const char *prefix = NULL;
                int zeros;

                if (c == 'p') {
                    v = (uintptr_t)va_arg(ap, void *);
                    base = 16U;
                    prefix = "0x";
                } else if ((c == 'd') || (c == 'i')) {
                    long long s;
                    switch (lng) {
                        case 1:
                            s = va_arg(ap, long);
                            break;
                        case 2:
                            s = va_arg(ap, long long);
                            break;
                        case 3:
                            s = (long long)va_arg(ap, size_t);
                            break;
                        default:
                            s = va_arg(ap, int);
                            if (lng == -1)
                                s = (short)s;
                            else if (lng == -2)
                                s = (signed char)s;
                            break;
                    }
                    neg = (s < 0);
                    v = neg ? (unsigned long long)(-(s + 1)) + 1U : (unsigned long long)s;
                    prefix =
                        neg ? "-" : (((flags & FLAG_PLUS) != 0U) ? "+" : (((flags & FLAG_SPACE) != 0U) ? " " : NULL));
                } else {
                    switch (lng) {
                        case 1:
                            v = va_arg(ap, unsigned long);
                            break;
                        case 2:
                            v = va_arg(ap, unsigned long long);
                            break;
                        case 3:
                            v = va_arg(ap, size_t);
                            break;
                        default:
                            v = va_arg(ap, unsigned int);
                            if (lng == -1)
                                v = (unsigned short)v;
                            else if (lng == -2)
                                v = (unsigned char)v;
                            break;
                    }
                    if ((c == 'x') || (c == 'X'))
                        base = 16U;
                    else if (c == 'o')
                        base = 8U;
                    if (c == 'X')
                        digits = "0123456789ABCDEF";
                }

                /* digits, least significant first, then reversed */
                len = 0;
                do {
                    buf[len++] = digits[v % base];
                    v /= base;
                } while ((v != 0U) && (len < (int)sizeof(buf)));
                if ((precision == 0) && (len == 1) && (buf[0] == '0') && (c != 'p'))
                    len = 0; /* "%.0d" of 0 prints nothing */
                for (int i = 0; i < (len / 2); i++) {
                    char t = buf[i];
                    buf[i] = buf[len - 1 - i];
                    buf[len - 1 - i] = t;
                }
                zeros = (precision > len) ? (precision - len) : 0;
                if (precision >= 0)
                    flags &= ~FLAG_ZERO; /* precision overrides the '0' flag */
                count += put_field(buf, len, prefix, zeros, width, flags);
                break;
            }

            case '%':
                (void)DbgConsole_Putchar('%');
                count++;
                break;

            default: /* unsupported conversion: print it literally */
                (void)DbgConsole_Putchar('%');
                (void)DbgConsole_Putchar(c);
                count += 2;
                break;
        }
    }
    return count;
}

int DbgConsole_Printf(const char *fmt, ...) {
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = DbgConsole_Vprintf(fmt, ap);
    va_end(ap);
    return n;
}

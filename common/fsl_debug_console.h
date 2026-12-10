/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Minimal blocking debug console for the Colibri iMX7D Cortex-M4 examples.
 * Replaces the MCUXpresso SDK "debug_console_lite" component with the same public API
 * (DbgConsole_Init, PRINTF, PUTCHAR, GETCHAR), so SDK example code and rpmsg-lite build unchanged.
 * Output and input are polled on the iUART driver; there is no buffering and no locking, so print
 * from one task (or guard the calls) when using FreeRTOS.
 */

#ifndef _FSL_DEBUG_CONSOLE_H_
#define _FSL_DEBUG_CONSOLE_H_

#include <stdarg.h>
#include <stdint.h>
#include "fsl_common.h"

/*! @brief Debug console redirection (values as in the MCUXpresso SDK). */
#define DEBUGCONSOLE_REDIRECT_TO_TOOLCHAIN 0U /*!< not supported, kept for compatibility */
#define DEBUGCONSOLE_REDIRECT_TO_SDK       1U /*!< console implemented here */
#define DEBUGCONSOLE_DISABLE               2U /*!< console calls compiled out */

#ifndef SDK_DEBUGCONSOLE
#define SDK_DEBUGCONSOLE DEBUGCONSOLE_REDIRECT_TO_SDK
#endif

/*! @brief Serial port types accepted by DbgConsole_Init (only kSerialPort_Uart is implemented). */
typedef enum _serial_port_type {
    kSerialPort_None = 0U,
    kSerialPort_Uart = 1U,
} serial_port_type_t;

#if (SDK_DEBUGCONSOLE == DEBUGCONSOLE_DISABLE)
#define PRINTF(...) (0)
#define PUTCHAR(c)  (0)
#define GETCHAR()   (-1)
#else
#define PRINTF  DbgConsole_Printf
#define PUTCHAR DbgConsole_Putchar
#define GETCHAR DbgConsole_Getchar
#endif

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Initialize the debug console on an iUART instance (8N1, no flow control, TX + RX).
 *
 * @param instance   UART instance number (1..7, index into UART_BASE_PTRS).
 * @param baudRate   Baud rate in bit/s.
 * @param device     Must be kSerialPort_Uart.
 * @param clkSrcFreq UART module clock in Hz.
 * @return kStatus_Success, or kStatus_InvalidArgument / the UART_Init() error.
 */
status_t DbgConsole_Init(uint8_t instance, uint32_t baudRate, serial_port_type_t device, uint32_t clkSrcFreq);

/*! @brief Stop using the console (the UART is left running). */
status_t DbgConsole_Deinit(void);

/*!
 * @brief printf-style output.
 *
 * Supports %d %i %u %x %X %o %c %s %p %%, flags '-' '0' '+' ' ', field width and precision
 * (also '*'), length modifiers hh h l ll z. No floating point.
 * "\n" is sent as-is (send "\r\n" for terminals that need it).
 *
 * @return Number of characters written, or -1 if the console is not initialized.
 */
int DbgConsole_Printf(const char *fmt, ...);

/*! @brief vprintf-style output, same format support as DbgConsole_Printf(). */
int DbgConsole_Vprintf(const char *fmt, va_list ap);

/*! @brief Write one character. @return the character, or -1 if the console is not initialized. */
int DbgConsole_Putchar(int ch);

/*! @brief Read one character (blocking). @return the character, or -1 on error / not initialized. */
int DbgConsole_Getchar(void);

#if defined(__cplusplus)
}
#endif

#endif /* _FSL_DEBUG_CONSOLE_H_ */

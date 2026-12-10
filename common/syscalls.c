/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Minimal newlib system calls. newlib-nano references them from its exit/stdio cleanup code; the libnosys
 * versions work but make the linker warn ("_write is not implemented and will always fail").
 * _write/_read use the debug console, so printf()/getchar() from newlib also work; there are no files.
 * _sbrk, _exit, _kill and _getpid still come from libnosys.
 */

#include <errno.h>
#include <sys/stat.h>
#include "fsl_debug_console.h"

int _write(int fd, const char *buf, int len);
int _read(int fd, char *buf, int len);
int _close(int fd);
int _lseek(int fd, int offset, int whence);
int _fstat(int fd, struct stat *st);
int _isatty(int fd);

/* stdout/stderr -> debug console ("\n" is sent as-is) */
int _write(int fd, const char *buf, int len) {
    int i;

    if ((fd != 1) && (fd != 2)) {
        errno = EBADF;
        return -1;
    }
    for (i = 0; i < len; i++)
        (void)DbgConsole_Putchar(buf[i]);
    return len;
}

/* stdin <- debug console, one character per call (blocking) */
int _read(int fd, char *buf, int len) {
    int ch;

    if ((fd != 0) || (len <= 0)) {
        errno = EBADF;
        return -1;
    }
    ch = DbgConsole_Getchar();
    if (ch < 0) {
        errno = EIO;
        return -1;
    }
    buf[0] = (char)ch;
    return 1;
}

int _close(int fd) {
    (void)fd;
    errno = EBADF;
    return -1;
}

int _lseek(int fd, int offset, int whence) {
    (void)fd;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return -1;
}

/* stdin/stdout/stderr are character devices (line-buffered by newlib) */
int _fstat(int fd, struct stat *st) {
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int fd) {
    return ((fd >= 0) && (fd <= 2)) ? 1 : 0;
}

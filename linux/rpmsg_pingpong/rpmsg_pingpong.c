/*
 * Copyright (c) 2026 Gabriel Del Monte <gabrieldmsn@hotmail.com>
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * rpmsg_pingpong (Linux side): exchanges ping/pong messages with the Cortex-M4 example
 * examples/rpmsg_pingpong over the upstream rpmsg_char driver.
 *
 * The M4 announces the channel "rpmsg-raw"; the kernel loads rpmsg_char, which creates /dev/rpmsgN for it
 * (/sys/class/rpmsg/rpmsgN/name contains "rpmsg-raw"). Each write() is one RPMsg message to the M4
 * endpoint, each read() returns one message from it.
 *
 * Protocol (shared with examples/rpmsg_pingpong/main.c):
 *   ping: 4 bytes, little-endian uint32 counter N
 *   pong: 4 bytes, N + 1
 * The next ping carries the last pong + 1, so the counter goes 0, 1, 2, ... across both sides.
 *
 * Usage: rpmsg_pingpong [-d /dev/rpmsgN] [-n count] [-t timeout_ms] [-v]
 */

#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define CHANNEL_NAME    "rpmsg-raw"
#define SYSFS_RPMSG     "/sys/class/rpmsg"
#define DEFAULT_COUNT   100U
#define DEFAULT_TIMEOUT 1000
#define RX_BUFFER_SIZE  512U /* larger than any RPMsg payload (496 bytes with 512-byte buffers) */
#define PRINT_EVERY     1000U

static volatile sig_atomic_t s_stop;

static void on_signal(int sig) {
    (void)sig;
    s_stop = 1;
}

static void usage(const char *prog) {
    fprintf(stderr,
            "usage: %s [-d /dev/rpmsgN] [-n count] [-t timeout_ms] [-v]\n"
            "  -d  rpmsg_char device (default: the one whose channel name is \"" CHANNEL_NAME "\")\n"
            "  -n  number of round trips, 0 = until Ctrl-C (default %u)\n"
            "  -t  time to wait for each pong in ms (default %d)\n"
            "  -v  print every round trip\n",
            prog, DEFAULT_COUNT, DEFAULT_TIMEOUT);
    exit(2);
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t now_us(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000U + (uint64_t)ts.tv_nsec / 1000U;
}

/* Find /dev/rpmsgN whose channel is CHANNEL_NAME (skips rpmsg_ctrlN, which has no "name" attribute). */
static int find_device(char *path, size_t size) {
    DIR *dir;
    struct dirent *de;
    int found = 0;

    dir = opendir(SYSFS_RPMSG);
    if (dir == NULL)
        return 0;
    while (!found && ((de = readdir(dir)) != NULL)) {
        char attr[300];
        char name[64];
        FILE *f;

        if ((strncmp(de->d_name, "rpmsg", 5) != 0) || (de->d_name[5] < '0') || (de->d_name[5] > '9'))
            continue;
        snprintf(attr, sizeof(attr), SYSFS_RPMSG "/%s/name", de->d_name);
        f = fopen(attr, "r");
        if (f == NULL)
            continue;
        if (fgets(name, sizeof(name), f) != NULL) {
            name[strcspn(name, "\n")] = '\0';
            if (strcmp(name, CHANNEL_NAME) == 0) {
                snprintf(path, size, "/dev/%s", de->d_name);
                found = 1;
            }
        }
        fclose(f);
    }
    closedir(dir);
    return found;
}

int main(int argc, char **argv) {
    char devpath[300] = "";
    unsigned long count = DEFAULT_COUNT;
    int timeout_ms = DEFAULT_TIMEOUT;
    int verbose = 0;
    struct sigaction sa;
    uint8_t rx[RX_BUFFER_SIZE];
    uint8_t tx[4];
    uint32_t ping = 0U;
    unsigned long done = 0U;
    uint64_t rtt_min = UINT64_MAX, rtt_max = 0U, rtt_sum = 0U, t_start;
    int fd, opt, ret = 0;

    while ((opt = getopt(argc, argv, "d:n:t:vh")) != -1) {
        switch (opt) {
            case 'd':
                snprintf(devpath, sizeof(devpath), "%s", optarg);
                break;
            case 'n':
                count = strtoul(optarg, NULL, 0);
                break;
            case 't':
                timeout_ms = atoi(optarg);
                if (timeout_ms <= 0)
                    usage(argv[0]);
                break;
            case 'v':
                verbose = 1;
                break;
            default:
                usage(argv[0]);
        }
    }
    if (optind != argc)
        usage(argv[0]);

    if ((devpath[0] == '\0') && !find_device(devpath, sizeof(devpath))) {
        fprintf(stderr, "no rpmsg_char device for channel \"" CHANNEL_NAME "\" in " SYSFS_RPMSG "\n"
                        "Is the M4 running the rpmsg_pingpong firmware (cat /sys/class/remoteproc/remoteproc0/state)?\n"
                        "Is the rpmsg_char module loaded (lsmod | grep rpmsg_char)?\n");
        return 1;
    }

    fd = open(devpath, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "open %s: %s\n", devpath, strerror(errno));
        return 1;
    }

    /* Ctrl-C stops the loop and still prints the summary (no SA_RESTART: poll() returns EINTR) */
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    printf("%s: ping-pong with the M4, %lu round trips%s\n", devpath, count, (count == 0U) ? " (until Ctrl-C)" : "");

    t_start = now_us();
    while (!s_stop && ((count == 0U) || (done < count))) {
        struct pollfd pfd = {.fd = fd, .events = POLLIN};
        uint64_t t0, rtt;
        uint32_t pong;
        ssize_t n;

        put_le32(tx, ping);
        t0 = now_us();
        if (write(fd, tx, sizeof(tx)) != (ssize_t)sizeof(tx)) {
            if (errno == EINTR)
                break;
            fprintf(stderr, "write: %s\n", strerror(errno));
            ret = 1;
            break;
        }

        n = poll(&pfd, 1, timeout_ms);
        if (n < 0) {
            if (errno == EINTR)
                break;
            fprintf(stderr, "poll: %s\n", strerror(errno));
            ret = 1;
            break;
        }
        if (n == 0) {
            fprintf(stderr, "no pong for ping %u within %d ms (M4 stopped?)\n", ping, timeout_ms);
            ret = 1;
            break;
        }

        n = read(fd, rx, sizeof(rx));
        rtt = now_us() - t0;
        if (n < 0) {
            if (errno == EINTR)
                break;
            fprintf(stderr, "read: %s\n", strerror(errno));
            ret = 1;
            break;
        }
        if (n != (ssize_t)sizeof(uint32_t)) {
            fprintf(stderr, "unexpected reply of %zd bytes to ping %u\n", n, ping);
            ret = 1;
            break;
        }
        pong = get_le32(rx);
        if (pong != ping + 1U) {
            fprintf(stderr, "wrong pong: sent %u, received %u (expected %u)\n", ping, pong, ping + 1U);
            ret = 1;
            break;
        }

        done++;
        rtt_sum += rtt;
        if (rtt < rtt_min)
            rtt_min = rtt;
        if (rtt > rtt_max)
            rtt_max = rtt;
        if (verbose || (done <= 3U) || ((done % PRINT_EVERY) == 0U))
            printf("ping %u -> pong %u (%llu us)\n", ping, pong, (unsigned long long)rtt);
        ping = pong + 1U;
    }

    if (done > 0U) {
        uint64_t total = now_us() - t_start;

        printf("%lu round trips in %.3f s: rtt min %llu / avg %llu / max %llu us\n", done, (double)total / 1e6,
               (unsigned long long)rtt_min, (unsigned long long)(rtt_sum / done), (unsigned long long)rtt_max);
    }
    if (ret == 0) {
        if ((count != 0U) && (done < count))
            printf("stopped after %lu of %lu round trips\n", done, count);
        else if (done > 0U)
            printf("PASS\n");
    }

    close(fd);
    return ret;
}

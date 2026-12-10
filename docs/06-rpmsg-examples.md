# HMP RPMsg Guide

## Introduction

This guide describes how to use the RPMsg examples of this repository to exchange messages between Linux on
the Cortex-A7 and the firmware on the Cortex-M4: `rpmsg_str_echo`, which echoes strings over a tty device, and
`rpmsg_pingpong`, which exchanges counters with a Linux tool and measures the round-trip time.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

### RPMsg

RPMsg carries messages between Linux and the Cortex-M4 through the shared memory window described in the
[Cortex-M4 Overview for the Colibri iMX7D](01-overview.md#memory-map) guide, with the Messaging Unit (MU) as
doorbell. A channel comes up as follows:

1. Linux loads the `.elf` file, reads its resource table (one RPMsg device with two vrings at `0xAFF00000` and
   `0xAFF08000`), and starts the Cortex-M4.
2. The firmware initializes rpmsg-lite on the vrings, waits until Linux marks the link as up, creates its
   endpoint (address 30), and announces a channel name.
3. Linux creates an RPMsg device for that name, and the matching driver binds to it:

| Channel name  | Linux driver | Device           | Example          |
|---------------|--------------|------------------|------------------|
| `"rpmsg-tty"` | `rpmsg_tty`  | `/dev/ttyRPMSG0` | `rpmsg_str_echo` |
| `"rpmsg-raw"` | `rpmsg_char` | `/dev/rpmsgN`    | `rpmsg_pingpong` |

## Prerequisites

- The RPMsg examples compiled as described in the [How to Compile the Cortex-M4 Firmware](03-build-firmware.md)
  guide
- The device tree overlay enabled as described in the
  [How to Build and Enable the Device Tree Overlay](04-linux-overlay.md) guide
- Familiarity with Linux RemoteProc, as described in the
  [How to Load and Run Firmware on the Cortex-M4](05-load-and-run.md#load-firmware-from-linux-with-remoteproc)
  guide

The examples in this guide are started with Linux RemoteProc. They can also be started from U-Boot, as described
in [Start RPMsg Firmware from U-Boot](05-load-and-run.md#start-rpmsg-firmware-from-u-boot).

## Load the RPMsg Linux Drivers

Both drivers are part of the upstream Linux kernel and are included as modules in the Toradex BSP kernel. Linux
loads them automatically when the firmware announces its channel. If the device node does not appear, load the
RPMsg modules manually; loading them again has no side effects:

```console
# modprobe -a virtio_rpmsg_bus rpmsg_ns rpmsg_tty rpmsg_char
```

## RPMsg String Echo Example

The `rpmsg_str_echo` firmware sends every message it receives back to Linux and prints it on the Cortex-M4 serial
console.

Copy the firmware to the module:

```console
$ scp output/rpmsg_str_echo/rpmsg_str_echo.elf root@<module-ip>:/lib/firmware/
```

On the module, start the firmware and check that the tty device was created:

```console
# echo rpmsg_str_echo.elf > /sys/class/remoteproc/remoteproc0/firmware
# echo start > /sys/class/remoteproc/remoteproc0/state
# ls -l /dev/ttyRPMSG0
crw-rw----    1 root     dialout   238,   0 ... /dev/ttyRPMSG0
# dmesg | grep -i rpmsg
...
virtio_rpmsg_bus virtio0: rpmsg host is online
virtio_rpmsg_bus virtio0: creating channel rpmsg-tty addr 0x1e
```

The Cortex-M4 serial console shows the following output:

```text
RPMSG String Echo FreeRTOS RTOS API Demo...

Nameservice sent, ready for incoming messages...
```

To send a string and read the echo, configure the tty in raw mode, open it, and write to it:

```console
# stty -F /dev/ttyRPMSG0 raw -echo
# exec 3<>/dev/ttyRPMSG0
# cat <&3 &
# echo "hello from linux" >&3
hello from linux
# kill %1; exec 3>&-
```

The Cortex-M4 serial console shows the received message:

```text
Get Message From Master Side : "hello from linux\n" [len : 17]
```

> [!NOTE]
> The `stty raw -echo` command is required. With the default terminal settings, the tty echoes every string it
> receives from the Cortex-M4 back to the Cortex-M4, which echoes it again, in an endless loop.

> [!WARNING]
> If `/dev/ttyRPMSG0` does not exist yet, `exec 3<>/dev/ttyRPMSG0` creates a regular file with that name, which
> then hides the device. Check with `ls -l` that `/dev/ttyRPMSG0` is a character device (`crw-...`) before
> writing to it, and delete a regular file with that name.

To stop the firmware, which also removes `/dev/ttyRPMSG0`, run the following command:

```console
# echo stop > /sys/class/remoteproc/remoteproc0/state
```

## RPMsg Ping-Pong Example

The `rpmsg_pingpong` firmware answers every 4-byte message N (a little-endian `uint32`) with N + 1, and echoes
messages of any other length. The Linux tool `rpmsg_pingpong` sends the pings, checks every pong, and measures
the round-trip time.

Build the Linux tool on the host. It is a static binary, so it runs on any image:

```console
$ scripts/build-linux-app.sh
```

Copy the firmware and the Linux tool to the module:

```console
$ scp output/rpmsg_pingpong/rpmsg_pingpong.elf root@<module-ip>:/lib/firmware/
$ scp output/linux/rpmsg_pingpong root@<module-ip>:
```

On the module, start the firmware, check the channel, and run the tool:

```console
# echo rpmsg_pingpong.elf > /sys/class/remoteproc/remoteproc0/firmware
# echo start > /sys/class/remoteproc/remoteproc0/state
# cat /sys/class/rpmsg/rpmsg*/name
rpmsg-raw
# ./rpmsg_pingpong -n 10000
/dev/rpmsg0: ping-pong with the M4, 10000 round trips
ping 0 -> pong 1 (...)
ping 2 -> pong 3 (...)
ping 4 -> pong 5 (...)
ping 1998 -> pong 1999 (...)
...
10000 round trips in ... s: rtt min ... / avg ... / max ... us
PASS
```

The Cortex-M4 serial console shows the first three pings and then every 1000th ping:

```text
COLIBRI-IMX7D-ASTER Cortex-M4: RPMsg ping-pong (remote side)
Shared memory at 0xaff00000, waiting for Linux...
Link is up.
Name service "rpmsg-raw" announced (endpoint 30), waiting for pings...
ping 0 from 0x... -> pong 1 (total 1)
...
```

### Ping-Pong Tool Options

The tool finds the device automatically: the `/dev/rpmsgN` device whose `/sys/class/rpmsg/rpmsgN/name` is
`rpmsg-raw`. The following options are available:

| Option           | Description                                    | Default                    |
|------------------|------------------------------------------------|----------------------------|
| `-d /dev/rpmsgN` | Use this device                                | Found automatically        |
| `-n count`       | Number of round trips; `0` runs until `Ctrl-C` | 100                        |
| `-t ms`          | Time to wait for each pong, in milliseconds    | 1000                       |
| `-v`             | Print every round trip                         | First 3, then every 1000th |

The exit code is `0` when all round trips pass, `1` on an error (no device, timeout, or wrong pong), and `2` on
invalid options. `Ctrl-C` stops the tool early, and it still prints the summary. The firmware keeps running, so
the tool can be started again at any time. Stopping the Cortex-M4 removes `/dev/rpmsgN`.

The protocol is defined in `examples/rpmsg_pingpong/main.c` (Cortex-M4) and in
`linux/rpmsg_pingpong/rpmsg_pingpong.c` (Linux).

## Write a Custom RPMsg Application

To write a custom RPMsg application, take the following points into account:

- Copy `examples/rpmsg_pingpong/` to a new `examples/rpmsg_<name>/` directory and add it to `EXAMPLES` in
  `CMakeLists.txt` and in `build.sh`.
- The channel name (`RPMSG_LITE_NS_ANNOUNCE_STRING` in `app.h`) selects the Linux driver: `"rpmsg-tty"` for a tty
  device and `"rpmsg-raw"` for a raw character device. A custom name requires a Linux driver for that name.
- Call `BOARD_ResetRpmsgMu()` after `BOARD_InitBoard()` and before `rpmsg_lite_remote_init()`. Linux does not reset
  the Messaging Unit when it restarts the Cortex-M4, and without this call the first notification from Linux can
  be lost when the firmware is restarted. Refer to the [Troubleshooting](07-troubleshooting.md#rpmsg-link-does-not-come-up-after-a-restart)
  guide for more information.
- One RPMsg message carries up to 496 bytes of payload (512-byte buffers).
- Keep RPMsg applications as release builds: FreeRTOS and rpmsg-lite only fit in the 32 KiB TCML with `-Os`.

## Next Steps

Refer to the [Troubleshooting](07-troubleshooting.md) guide if any of the examples does not work as described.

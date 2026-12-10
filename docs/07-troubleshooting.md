# Troubleshooting

## Introduction

This guide lists common problems when building, loading, and running the Cortex-M4 firmware on the
Colibri iMX7D, together with their causes and solutions.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Build Issues

### Region m_text Overflowed

The link fails with `region 'm_text' overflowed by N bytes`. The code does not fit in the 32 KiB TCML. Use the
release configuration (`./build.sh <example>`, the default); the RPMsg examples do not fit as debug builds.
Refer to [Debug Builds](03-build-firmware.md#debug-builds) for more information.

### Compiler Not Found

The build fails with `arm-none-eabi-gcc not found`. Run `scripts/get-toolchains.sh`, or set `ARMGCC_DIR` to a
toolchain directory that contains `bin/`.

### Build Uses the Previous Compiler

After switching toolchains, the build still uses the previous compiler, because CMake stores the compiler path in
`build/`. Run `./build.sh clean` before building again.

## Device Tree Overlay Issues

### Warnings from the Device Tree Compiler

`dtc` prints `reg_format`, `ranges_format`, `avoid_default_addr_size`, and `Failed prerequisite` warnings. These
warnings are expected. Refer to [Build the Overlay](04-linux-overlay.md#build-the-overlay) for more information.

### Module Does Not Boot after Enabling the Overlay

Boot once without overlays from the U-Boot console, then restore `/boot/overlays.txt` from the backup:

```console
> setenv skip_fdt_overlays 1
> boot
```

```console
# cp /boot/overlays.txt.bak /boot/overlays.txt
```

### RemoteProc Not Available

If `/sys/class/remoteproc` is empty, the overlay was not applied. Check the following:

- The U-Boot output contains `Applying Overlay: colibri-imx7d-m4-rpmsg.dtbo`.
- The `fdt_overlays` line in `/boot/overlays.txt` contains `colibri-imx7d-m4-rpmsg.dtbo`.
- The file `/boot/overlays/colibri-imx7d-m4-rpmsg.dtbo` exists.

### Wrong Base Device Tree

`cat /proc/device-tree/model` must show the carrier board in use. The `fdt_board` U-Boot variable selects the base
device tree; for the Aster carrier board, run the following command:

```console
# fw_setenv fdt_board aster
```

A U-Boot environment reset to the default values selects the Colibri Evaluation Board V3 again.

## Cortex-M4 Console Issues

### No Output on the Cortex-M4 Console

Check the following:

- The wiring: converter RX to X20 pin 8, converter TX to X20 pin 10, and GND to X20 pin 6, with 3.3 V levels.
- The terminal settings: 115200 baud, 8N1, and hardware flow control disabled (minicom enables it by default).
- In U-Boot, after `bootaux`, `md.l 0x3039000c 1` reads `0x000000a8` (Cortex-M4 released). The value
  `0x000000ab` means that the Cortex-M4 is held in reset.
- In Linux, `cat /sys/class/remoteproc/remoteproc0/state` reports `running` or `attached`.

### Typed Characters Are Not Received

Hardware flow control is enabled in the terminal. In minicom, disable it with `Ctrl-A O` →
**Serial port setup** → `F`.

### Enter Key Only Returns to the Start of the Line

`hello_world` echoes the carriage return as it is. In minicom, press `Ctrl-A A` to add a line feed after each
carriage return.

### Cortex-M4 Stops during the Linux Boot

When the Cortex-M4 is started from U-Boot, its console (or the whole Cortex-M4) can stop a few seconds into the
Linux boot. Linux disabled the UART2 clock (`clk_disable_unused`), and a Cortex-M4 access to the UART then stalls
the Cortex-M4. The debug console of the examples enables the clock again before every access. Code that accesses
the UART directly must also call `BOARD_DebugConsoleKeepClock()`, or the kernel command line must contain
`clk_ignore_unused`:

```console
> setenv tdxargs clk_ignore_unused
> saveenv
```

If the Cortex-M4 still stops, check that the device tree overlay is enabled: it keeps the Cortex-M4 core clock and
the OCRAM_S clock enabled.

## U-Boot Issues

### Reading File Would Overwrite Reserved Memory

Loading the `.bin` file fails with `** Reading file would overwrite reserved memory **`. U-Boot cannot load a
file directly into the TCM. Load the file to `${loadaddr}` and copy it with `cp.b`, as described in
[Load a Raw Binary File](05-load-and-run.md#load-a-raw-binary-file).

### No ELF Image at Address

The message `## No elf image at address 0x007f8000` is expected for a `.bin` file: `bootaux` checks for an ELF
file first and then starts the raw image.

### Invalid Aux Core Address

The ELF file has a segment outside the memory regions that `bootaux` knows. The linker script of this repository
only uses the TCML, the TCMU, and the 8 bytes at `0x0`.

## RemoteProc and RPMsg Issues

### Firmware Rejected with a Bad Program Header Address

Writing `start` fails, and `dmesg` reports `bad phdr da ... mem ...`. A load segment does not fit in the TCM,
OCRAM_S, or the reserved memory regions. Check the segments with `arm-none-eabi-readelf -l <example>.elf`. Each
segment must end before the end of its region, because the range check of the driver is strict.

### Firmware File Not Found

`dmesg` reports `Direct firmware load for ... failed with error -2`. The file is not in `/lib/firmware`, or the
name written to `firmware` is different.

### Device or Resource Busy

Writing `start` returns `Device or resource busy`, because the Cortex-M4 is already running (`state` is `running`
or `attached`). Write `stop` first.

### RPMsg Device Not Created

If `/dev/ttyRPMSG0` or `/dev/rpmsgN` does not appear after the start, check the following:

- The Cortex-M4 serial console shows `Nameservice sent` or `Name service ... announced`. If the firmware stops
  before that, it is waiting for Linux to bring the link up.
- `dmesg | grep -i rpmsg` shows `rpmsg host is online` and `creating channel ...`.
- The RPMsg modules are loaded. Load them manually with
  `modprobe -a virtio_rpmsg_bus rpmsg_ns rpmsg_tty rpmsg_char`.

### RPMsg Link Does Not Come Up after a Restart

After restarting an RPMsg firmware, the Cortex-M4 stops at `waiting for Linux...`, and `dmesg` shows
`rpmsg host is online` but no `creating channel` message. Linux resets only the Cortex-M4 core, not the Messaging
Unit, so the MU interrupt enables of the previous firmware are still set. When the RPMsg modules are already
loaded, Linux notifies the Cortex-M4 right after starting it. With a stale interrupt enable, rpmsg-lite receives
that notification before it registers its virtqueues and drops it, so the link never comes up. The examples call
`BOARD_ResetRpmsgMu()` before `rpmsg_lite_remote_init()` to clear these interrupt enables; custom RPMsg firmware
needs the same call.

### Strings Echoed Endlessly on ttyRPMSG0

The tty is not in raw mode. Run `stty -F /dev/ttyRPMSG0 raw -echo` before writing to it.

### No Pong Received

`rpmsg_pingpong` reports `no pong for ping N within 1000 ms`. The Cortex-M4 stopped or crashed. Check its serial
console and the `state` file, and restart the firmware (`stop`, then `start`).

## Register Reference

The following registers are useful to check the state of the Cortex-M4 and its clocks:

| Register        | Address (Cortex-A7) | Description                                                                               |
|-----------------|---------------------|-------------------------------------------------------------------------------------------|
| SRC M4RCR       | `0x3039000C`        | Low nibble `0xB`: Cortex-M4 held in reset. Other values: released (`0x8` after `bootaux`) |
| CCM_CCGR1       | `0x30384010`        | Cortex-M4 core and TCM clock gate                                                         |
| CCM_CCGR18      | `0x30384120`        | OCRAM_S clock gate                                                                        |
| CCM_CCGR39      | `0x30384270`        | MU clock gate                                                                             |
| CCM_CCGR149     | `0x30384950`        | UART2 clock gate                                                                          |
| ARM_M4_CLK_ROOT | `0x30388080`        | Cortex-M4 clock root (enable bit 28)                                                      |
| UART2_CLK_ROOT  | `0x3038B000`        | UART2 clock root (enable bit 28)                                                          |

In U-Boot, read a register with `md.l <address> 1`. In Linux, `/sys/kernel/debug/clk/clk_summary` shows which
clocks are enabled.

## Next Steps

Follow the [How to Maintain the Repository](08-maintaining.md) guide to update the third-party code, format the
sources, and create releases.

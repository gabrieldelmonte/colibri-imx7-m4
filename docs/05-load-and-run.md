# How to Load and Run Firmware on the Cortex-M4

## Introduction

This guide describes how to load and run firmware on the Cortex-M4 of the Colibri iMX7D, either from U-Boot
with the `bootaux` command or from Linux with the Remote Processor Framework (RemoteProc). It also describes how
to keep the Cortex-M4 running while Linux boots and how to start the firmware automatically at boot.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Prerequisites

- The firmware examples compiled as described in the [How to Compile the Cortex-M4 Firmware](03-build-firmware.md)
  guide
- The device tree overlay enabled as described in the
  [How to Build and Enable the Device Tree Overlay](04-linux-overlay.md) guide, if Linux is used
- Access to the U-Boot console and to the Cortex-M4 serial console, as described in the
  [Setting Up the Host and Toolchains for HMP Development](02-host-setup.md) guide

## Loading Methods

The following table summarizes the available loading methods:

| Method                                                        | Files                         | Overlay required              | Typical use                                 |
|---------------------------------------------------------------|-------------------------------|-------------------------------|---------------------------------------------|
| [U-Boot `bootaux`, ELF file](#load-an-elf-file)               | `/boot/<example>.elf`         | Only if Linux boots afterward | Quick tests, Cortex-M4 running before Linux |
| [U-Boot `bootaux`, raw binary](#load-a-raw-binary-file)       | `/boot/<example>.bin`         | Only if Linux boots afterward | Same, with the Toradex `cm_boot` variables  |
| [U-Boot autostart](#run-the-firmware-automatically-at-boot)   | Either                        | Yes, if Linux boots           | Cortex-M4 starts on every power-up          |
| [Linux RemoteProc](#load-firmware-from-linux-with-remoteproc) | `/lib/firmware/<example>.elf` | Yes                           | RPMsg examples, start and stop at run time  |

The following table shows which examples work with which method:

| Example                            | `bootaux`, Linux not booted | `bootaux`, then Linux boots                                                         | Linux RemoteProc |
|------------------------------------|-----------------------------|-------------------------------------------------------------------------------------|------------------|
| `hello_world`                      | Yes                         | Yes; Linux attaches, and the echo keeps working                                     | Yes              |
| `hello_world_boot`                 | Yes                         | Yes; this is the purpose of the example                                             | Yes              |
| `rpmsg_str_echo`, `rpmsg_pingpong` | Runs and waits for Linux    | Yes; refer to [Start RPMsg Firmware from U-Boot](#start-rpmsg-firmware-from-u-boot) | Yes              |

For `hello_world`, the Cortex-M4 serial console shows the following output:

```text
COLIBRI-IMX7D-ASTER Cortex-M4: hello world.
Core clock 240000000 Hz. Type characters, they are echoed back.
```

## Load Firmware from U-Boot

The firmware files are loaded from the boot partition of the module, a FAT partition that U-Boot accesses as
`mmc 0:1`.

### Load an ELF File

Copy the firmware to the boot partition:

```console
$ scp output/hello_world/hello_world.elf root@<module-ip>:/boot/
$ ssh root@<module-ip> sync
```

Reboot the module and stop the autoboot on the Cortex-A7 console by pressing a key during the U-Boot countdown.
Then, load and start the firmware:

```console
> load mmc 0:1 ${loadaddr} hello_world.elf
> bootaux ${loadaddr}
```

U-Boot prints the following message:

```text
## Starting auxiliary core stack = 0x00000000, pc = 0x1FFF82CD...
```

The `bootaux` command copies each ELF segment to its address (TCML, TCMU, and OCRAM_S) and releases the
Cortex-M4. The stack value `0` is expected for an ELF file, because the startup code loads the stack pointer from
the vector table.

After that, run `boot` to start Linux while the Cortex-M4 keeps running, or `reset` to reset the whole processor,
including the Cortex-M4.

### Load a Raw Binary File

U-Boot 2026.07 does not load a file directly into the TCM of the Cortex-M4; the `load` command fails with
`** Reading file would overwrite reserved memory **`. For this reason, the `.bin` file is loaded into DDR and then
copied to the TCML. This procedure follows the Toradex instructions for other i.MX processors, adapted to the
i.MX 7Dual, whose TCML is at `0x7F8000` (Cortex-A7 view) and has 32 KiB.

Copy the firmware to the boot partition:

```console
$ scp output/hello_world/hello_world.bin root@<module-ip>:/boot/
```

In the U-Boot console, define the `cm_boot` command and run it:

```console
> setenv load_cmd 'load mmc 0:1'
> setenv cm_image hello_world.bin
> setenv cm_isize 8000
> setenv load_cm_image '${load_cmd} ${loadaddr} ${cm_image}'
> setenv cm_boot 'run load_cm_image; cp.b ${loadaddr} 0x7f8000 ${cm_isize}; dcache flush; mw.w 0xaffff000 0 64; bootaux 0x7f8000'
> run cm_boot
```

The value of `cm_isize` is hexadecimal (`0x8000`, 32 KiB, the whole TCML). The `mw.w 0xaffff000 0 64` command
clears the resource table area in the shared memory, so that Linux does not read an old table if it boots next.

U-Boot prints the following messages:

```text
## No elf image at address 0x007f8000
## Starting auxiliary core stack = 0x20008000, pc = 0x1FFF82CD...
```

The first message is expected: `bootaux` checks for an ELF file first. For a raw image, it takes the stack
pointer and the reset address from the first two words of the image.

> [!NOTE]
> Variables set with `setenv` only last until the next reset. To keep them, run `saveenv`.

## Keep the Cortex-M4 Running While Linux Boots

The `hello_world_boot` example demonstrates this use case. Start it from U-Boot as described in
[Load Firmware from U-Boot](#load-firmware-from-u-boot), run `boot`, and watch the Cortex-M4 serial console:

```text
COLIBRI-IMX7D-ASTER Cortex-M4: hello_world_boot started.
Printing one line per second; boot Linux now and watch this console.
[M4] uptime 1 s
[M4] uptime 2 s
...
```

The output continues without interruption while Linux boots and after it is running. The following points make
this possible:

1. **Device tree overlay**: Linux keeps the Cortex-M4 core clock (RemoteProc node) and the OCRAM_S clock
   (`sram@180000` node) enabled.
2. **UART2 clock**: late in the boot, Linux disables all clocks that no Linux driver uses (`clk_disable_unused`),
   including the UART2 clock, because `uart2` is reserved for the Cortex-M4. The Cortex-M4 is in the same clock
   domain as Linux, so its next UART access would stall it. The debug console of all examples
   (`common/fsl_debug_console.c`) enables the clock again before every access (`BOARD_DebugConsoleKeepClock()`).
3. **Resource table**: Linux finds the Cortex-M4 already running and attaches to it instead of loading firmware.
   Linux then reads the resource table at `0xAFFFF000`, where `hello_world_boot` writes an empty table at
   startup.

> [!NOTE]
> Code that accesses the UART directly must also call `BOARD_DebugConsoleKeepClock()`. Alternatively, keep all
> unused clocks enabled by adding `clk_ignore_unused` to the kernel command line from the U-Boot console:
> `setenv tdxargs clk_ignore_unused; saveenv`.

After the boot, Linux reports the Cortex-M4 as attached:

```console
# cat /sys/class/remoteproc/remoteproc0/state
attached
```

Writing `stop` to the `state` file stops the Cortex-M4 and its output. After that, any firmware can be started
with RemoteProc as usual.

> [!NOTE]
> The `imx_rproc` driver does not support detaching on the i.MX 7Dual, so `echo detach` returns an error.

## Start RPMsg Firmware from U-Boot

The RPMsg examples can also be started from U-Boot. They print their banner and wait for Linux. When Linux boots,
it attaches to the running Cortex-M4, reads the resource table that the firmware wrote to `0xAFFFF000`, and sets
up the vrings. The RPMsg channel (`/dev/ttyRPMSG0` or `/dev/rpmsgN`) appears a few seconds into the boot, once the
RPMsg modules are loaded.

To start the `.bin` file with `cm_boot`, which clears the resource table area first, run the following commands:

```console
> setenv cm_image rpmsg_str_echo.bin
> run cm_boot
> boot
```

To start the `.elf` file, clear the resource table area first, so that the firmware does not find an old table
from a previous Linux session:

```console
> load mmc 0:1 ${loadaddr} rpmsg_pingpong.elf
> mw.w 0xaffff000 0 64
> bootaux ${loadaddr}
> boot
```

After the boot, the `state` file reports `attached`. Writing `stop` to it stops the Cortex-M4, and any firmware
can be started with RemoteProc as usual. The automatic start described in the next section also works with the
RPMsg examples, with `cm_image` set to an RPMsg firmware.

## Run the Firmware Automatically at Boot

> [!WARNING]
> Changing `bootcmd` modifies the boot flow. Validate the commands manually before saving the U-Boot environment.

To start the firmware automatically on every power-up and reset, before Linux, add `cm_boot` to the beginning of
the `bootcmd` U-Boot variable and save the environment:

```console
> setenv load_cmd 'load mmc 0:1'
> setenv cm_image hello_world_boot.bin
> setenv cm_isize 8000
> setenv load_cm_image '${load_cmd} ${loadaddr} ${cm_image}'
> setenv cm_boot 'run load_cm_image; cp.b ${loadaddr} 0x7f8000 ${cm_isize}; dcache flush; mw.w 0xaffff000 0 64; bootaux 0x7f8000'
> setenv bootcmd "run cm_boot; ${bootcmd}"
> saveenv
> reset
```

The double quotes in the `bootcmd` line expand `${bootcmd}` immediately, so the new `bootcmd` is `run cm_boot;`
followed by the previous value. Run that line only once, and check the result with `printenv bootcmd`; running it
again adds `run cm_boot;` a second time.

To start an `.elf` file instead of a `.bin` file, change `cm_boot`:

```console
> setenv cm_boot 'load mmc 0:1 ${loadaddr} hello_world_boot.elf; bootaux ${loadaddr}'
> saveenv
```

To change the firmware later, copy the new file to `/boot`, set `cm_image` (or edit `cm_boot`), and run
`saveenv`. From Linux, the U-Boot variables can be read with `fw_printenv` and changed with `fw_setenv`.

### Disable the Automatic Start

To disable the automatic start, restore the default `bootcmd` and delete the variables:

```console
> env default bootcmd
> setenv cm_boot
> setenv cm_image
> setenv cm_isize
> setenv load_cm_image
> setenv load_cmd
> saveenv
> reset
```

The `env default bootcmd` command restores the original `bootcmd`, and `setenv <name>` without a value deletes a
variable.

## Load Firmware from Linux with RemoteProc

The Remote Processor Framework (RemoteProc) loads `.elf` files from `/lib/firmware` and starts and stops the
Cortex-M4 at run time. The device tree overlay must be enabled.

Copy the firmware to the module:

```console
$ scp output/hello_world/hello_world.elf root@<module-ip>:/lib/firmware/
```

On the module, make sure that the Cortex-M4 is offline, select the firmware, and start it:

```console
# cat /sys/class/remoteproc/remoteproc0/state
offline
# echo hello_world.elf > /sys/class/remoteproc/remoteproc0/firmware
# echo start > /sys/class/remoteproc/remoteproc0/state
# cat /sys/class/remoteproc/remoteproc0/state
running
```

The kernel log reports the start:

```console
# dmesg | tail
...
remoteproc remoteproc0: Booting fw image hello_world.elf, size ...
remoteproc remoteproc0: remote processor imx-rproc is now up
```

To stop the firmware and put the Cortex-M4 back into reset, write `stop` to the `state` file:

```console
# echo stop > /sys/class/remoteproc/remoteproc0/state
# cat /sys/class/remoteproc/remoteproc0/state
offline
```

To run another firmware, stop the Cortex-M4, write the new file name to `firmware`, and start it again. Linux
checks every load segment against the memory regions it knows (TCM, OCRAM_S, and the reserved memory regions) and
rejects firmware that would write elsewhere, with a `bad phdr da` error.

### Start the Cortex-M4 Automatically from Linux

To start the firmware at every boot, use the U-Boot automatic start described in
[Run the Firmware Automatically at Boot](#run-the-firmware-automatically-at-boot), which is tested with all
examples. U-Boot starts the firmware before Linux, and Linux attaches to it during boot.

> [!NOTE]
> Linux RemoteProc can also start the Cortex-M4 during boot, either with the `fsl,auto-boot;` property in the
> `imx7d-cm4` node of the overlay and the firmware stored as `/lib/firmware/rproc-imx-rproc-fw` (this driver
> has no `firmware-name` property), or with a boot script that writes the `firmware` and `state` files. Neither
> method is tested in this repository.

## Next Steps

Follow the [HMP RPMsg Guide](06-rpmsg-examples.md) to exchange messages between Linux and the Cortex-M4.

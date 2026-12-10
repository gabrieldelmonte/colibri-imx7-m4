# How to Build and Enable the Device Tree Overlay

## Introduction

This guide describes how to build, test, and enable the device tree overlay `colibri-imx7d-m4-rpmsg.dtbo`,
which prepares Linux for the Cortex-M4. Linux needs the overlay in the following cases:

- To use Linux RemoteProc to start and stop the Cortex-M4, and to use RPMsg.
- To keep firmware started from U-Boot running while Linux boots, for example `hello_world_boot`. The overlay
  makes Linux keep the Cortex-M4 core clock and the OCRAM_S clock enabled. Without it, Linux disables them during
  boot.

The overlay is not required to run `hello_world` from U-Boot without booting Linux.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Prerequisites

- A host computer set up as described in the [Setting Up the Host and Toolchains for HMP Development](02-host-setup.md)
  guide
- A Colibri iMX7D module on an Aster carrier board with a Toradex BSP 8.0 image, accessible over SSH
- Access to the U-Boot console, to recover from a boot failure

## Build the Overlay

To build the overlay, run the following command:

```console
$ scripts/build-overlay.sh
```

The overlay is created as `output/overlay/colibri-imx7d-m4-rpmsg.dtbo`. Only `dtc` is required, because the
overlay uses plain clock numbers instead of the `dt-bindings` headers of the Linux kernel.

`dtc` prints warnings similar to the following, which are expected:

```text
Warning (reg_format): /fragment@1/__overlay__/sram@180000:reg: property has invalid length (8 bytes) ...
Warning (ranges_format): /fragment@0/__overlay__/reserved-memory:ranges: empty "ranges" property ...
Warning (avoid_default_addr_size): /fragment@0/__overlay__/reserved-memory: Relying on default #address-cells value
... Failed prerequisite 'reg_format'
```

`dtc` checks the overlay fragments on their own, with its default of two address cells. In the complete device
tree, `/` and `/soc` use one address cell and one size cell, and the values are correct once the overlay is
applied.

## Test the Overlay on the Host

U-Boot ignores an overlay that fails to apply, and a broken overlay can leave a device tree that does not boot.
For this reason, test the overlay against the base device tree of the module before installing it:

```console
$ scp root@<module-ip>:/boot/imx7d-colibri-emmc-aster.dtb .
$ scripts/build-overlay.sh --test imx7d-colibri-emmc-aster.dtb
```

The script applies the overlay with `fdtoverlay`, as U-Boot does, and checks the merged device tree:

```text
fdtoverlay on imx7d-colibri-emmc-aster.dtb: OK, checking the merged tree:
  ok    /imx7d-cm4 compatible = fsl,imx7d-cm4
  ...
all checks passed
```

> [!NOTE]
> The name of the base device tree depends on the carrier board. To find it, check the `fdt_board` U-Boot
> variable with `fw_printenv fdt_board` on the module (`aster` for the Aster carrier board) and list the files
> with `ls /boot/*.dtb`.

## Enable the Overlay on the Module

Copy the overlay to the module and back up the current overlay configuration:

```console
$ scp output/overlay/colibri-imx7d-m4-rpmsg.dtbo root@<module-ip>:/boot/overlays/
$ ssh root@<module-ip>
# cp /boot/overlays.txt /boot/overlays.txt.bak
# cat /boot/overlays.txt
```

The `/boot/overlays.txt` file has one `fdt_overlays=<list>` line, and U-Boot applies the overlays in that order.
Add the overlay at the end of the list and keep the existing overlays, such as the display overlay. If the file
has an `fdt_overlays` line, run the following command:

```console
# sed -i '/^fdt_overlays=/ s/$/ colibri-imx7d-m4-rpmsg.dtbo/' /boot/overlays.txt
```

If the file has no `fdt_overlays` line, run the following command instead:

```console
# echo 'fdt_overlays=colibri-imx7d-m4-rpmsg.dtbo' >> /boot/overlays.txt
```

Check the result and reboot the module:

```console
# cat /boot/overlays.txt
# sync && reboot
```

During boot, U-Boot prints `Applying Overlay: colibri-imx7d-m4-rpmsg.dtbo` on the Cortex-A7 console, without an
error.

## Verify the Overlay

After the module boots, check that the overlay was applied and that the RemoteProc driver is available:

```console
# cat /proc/device-tree/imx7d-cm4/compatible; echo
fsl,imx7d-cm4
# ls /proc/device-tree/reserved-memory/
...  rsc-table@affff000  vdev0buffer@afe00000  vdev0vring0@aff00000  vdev0vring1@aff08000
# cat /sys/class/remoteproc/remoteproc0/name
imx-rproc
# cat /sys/class/remoteproc/remoteproc0/state
offline
# dmesg | grep -i rproc
```

## Recover from a Boot Failure

If the module does not boot after enabling the overlay, stop the autoboot on the Cortex-A7 console
(`/dev/ttyUSB0`) by pressing a key during the U-Boot countdown, then boot once without overlays:

```console
> setenv skip_fdt_overlays 1
> boot
```

Without `saveenv`, the `setenv` command only applies to the current boot. Once Linux is running, restore the
previous overlay configuration:

```console
# cp /boot/overlays.txt.bak /boot/overlays.txt
```

## Remove the Overlay

To remove the overlay, delete `colibri-imx7d-m4-rpmsg.dtbo` from the `fdt_overlays` line (or restore
`overlays.txt.bak`), delete `/boot/overlays/colibri-imx7d-m4-rpmsg.dtbo`, and reboot the module.

## Change the Shared Memory Layout

The shared memory addresses are defined in the overlay and in the firmware, and both must match:

| Value                       | Overlay                | Firmware                                                        |
|-----------------------------|------------------------|-----------------------------------------------------------------|
| Vring base `0xAFF00000`     | `vdev0vring0@aff00000` | `VDEV0_VRING_BASE` in `board/colibri_imx7d/board.h`             |
| Second vring `0xAFF08000`   | `vdev0vring1@aff08000` | Vring base + `VRING_SIZE` (`0x8000`, rpmsg-lite platform)       |
| Resource table `0xAFFFF000` | `rsc-table@affff000`   | `VDEV0_VRING_BASE + RESOURCE_TABLE_OFFSET` (`0xFF000`)          |
| Buffers `0xAFE00000`, 1 MiB | `vdev0buffer@afe00000` | Allocated by Linux; the Cortex-M4 follows the vring descriptors |

The whole window must remain non-cacheable on the Cortex-M4 (`BOARD_InitMemory()` in
`board/colibri_imx7d/board.c`), outside the Linux CMA area, and below `0xC0000000`, the end of the 1 GB RAM.

## Next Steps

Follow the [How to Load and Run Firmware on the Cortex-M4](05-load-and-run.md) guide to start the firmware.

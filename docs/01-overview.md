# Cortex-M4 Overview for the Colibri iMX7D

## Introduction

This guide describes the heterogeneous multicore processing (HMP) setup used by the examples in this repository:
how the Cortex-A7 and Cortex-M4 cores of the i.MX 7Dual processor work together, the memory map, the firmware
binary formats, the device tree overlay, and the structure of the firmware sources.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Processor Cores

The i.MX 7Dual processor has two Cortex-A7 cores, which run Linux, and one Cortex-M4F core, which runs the
firmware from this repository. After reset, only the Cortex-A7 cores run. The Cortex-M4 is held in reset until one
of the following releases it:

- **U-Boot**, with the `bootaux` command, before Linux starts. The firmware runs from power-up, and Linux boots
  next to it.
- **Linux**, with the Remote Processor Framework (RemoteProc) through `/sys/class/remoteproc/remoteproc0`. Linux
  loads an `.elf` file from `/lib/firmware`, starts and stops the Cortex-M4 at any time, and sets up RPMsg for
  firmware that requests it.

Both methods use the same `.elf` file. U-Boot can also start the raw `.bin` file.

```text
 Cortex-A7 (Linux)                                         Cortex-M4 (this firmware)
 ┌──────────────────────────────┐                          ┌──────────────────────────────┐
 │ imx_rproc (remoteproc)       │── SRC: reset/start ────► │ code + data in TCM (64 KiB)  │
 │ virtio_rpmsg_bus             │                          │ FreeRTOS + rpmsg-lite        │
 │  ├─ rpmsg_tty  /dev/ttyRPMSG0│◄── vrings + buffers ───► │  (rpmsg examples)            │
 │  └─ rpmsg_char /dev/rpmsgN   │    DDR 0xAFE00000, 2 MiB │                              │
 │ imx-mailbox (MU A)           │◄── MU interrupts ──────► │ MU B                         │
 └──────────────────────────────┘                          │ UART2 = Colibri UART_B ──────┼──► console
                                                           └──────────────────────────────┘
```

## Memory Map

The firmware runs entirely from the tightly coupled memory (TCM) of the Cortex-M4, so it does not use any Linux
RAM. The following table lists the memory regions used by the firmware and by RPMsg:

| Cortex-M4 address | Cortex-A7 address | Size   | Use                                                                                      |
|-------------------|-------------------|--------|------------------------------------------------------------------------------------------|
| `0x00000000`      | `0x00180000`      | 8 B    | Initial stack pointer and reset address (OCRAM_S), read by the Cortex-M4 at reset        |
| `0x1FFF8000`      | `0x007F8000`      | 32 KiB | **TCML**: vector table, code, read-only data, and initial values of `.data`              |
| `0x20000000`      | `0x00800000`      | 32 KiB | **TCMU**: `.data`, `.bss`, heap, and stack                                               |
| `0xAFE00000`      | Same              | 1 MiB  | RPMsg buffers (`vdev0buffer`, allocated by Linux)                                        |
| `0xAFF00000`      | Same              | 32 KiB | Vring 0 (`VDEV0_VRING_BASE`)                                                             |
| `0xAFF08000`      | Same              | 32 KiB | Vring 1                                                                                  |
| `0xAFFFF000`      | Same              | 4 KiB  | Resource table copy (`rsc-table`), read by Linux when it attaches to a running Cortex-M4 |

The 2 MiB shared window `0xAFE00000`–`0xAFFFFFFF` is located at the top of the Linux low memory, just below the
CMA area (256 MiB at `0xB0000000`). The device tree overlay reserves it (`no-map`), and the Cortex-M4 maps it as
non-cacheable.

## Firmware Binary Formats

Every firmware build produces an `.elf` file and a `.bin` file.

The `.elf` file has five load segments:

1. 8 bytes at Cortex-M4 address `0x0`: the stack pointer and the reset address (`.stacktop_and_pc`). Linux
   RemoteProc loads this segment into OCRAM_S, so the Cortex-M4 starts at the right address. U-Boot `bootaux`
   writes these two words itself.
2. The vector table at `0x1FFF8000`.
3. The resource table, code, and read-only data from `0x1FFF8240`. Linux RemoteProc reads the `.resource_table`
   section: an empty table for the bare-metal examples, and one RPMsg device with two vrings for the RPMsg
   examples.
4. `.data`, loaded into TCML and copied to TCMU by the startup code.
5. `.bss`, heap, and stack in TCMU, zero-filled and without file data. This is a separate segment, so loaders
   zero it in TCMU and not after the image in TCML.

The `.bin` file is the TCML image only, starting with the vector table, created with
`objcopy -O binary --remove-section=.stacktop_and_pc`. Its first two words are the stack pointer and the reset
address, which `bootaux` reads from a raw image.

## Device Tree Overlay

The overlay `linux/overlays/colibri-imx7d-m4-rpmsg.dtso` changes the base device tree so that Linux can work with
the Cortex-M4:

- `imx7d-cm4` node (`fsl,imx7d-cm4`): enables the `imx_rproc` driver, which controls the Cortex-M4 through the
  SRC reset controller and keeps the Cortex-M4 core clock enabled.
- `reserved-memory`: the shared window described above. `vdev0buffer` must be the first `memory-region`, and the
  node names must not change, because the driver looks them up by name.
- MU A (`mu0a`): the Messaging Unit that Linux uses to notify the Cortex-M4 and to be notified by it.
- `sram@180000`: OCRAM_S as an `mmio-sram` node, so that Linux keeps its clock enabled. Otherwise, Linux disables
  this unused clock during boot, and the Cortex-M4 can no longer read its reset vector.
- `uart2` reserved: Linux leaves Colibri UART_B to the Cortex-M4.

## Firmware Structure

The firmware sources are organized as follows:

- `device/MCIMX7D5/`: i.MX 7Dual Cortex-M4 support, including register headers, startup code, linker script,
  and clock driver. The MCUXpresso SDK does not support the i.MX 7Dual; this port is based on the SDK files for
  the i.MX 8M Quad, which has the same Cortex-M4 subsystem, and is checked against the i.MX 7Dual reference
  manual.
- `board/colibri_imx7d/`: board initialization (UART_B pins in DTE mode, UART2 clock from the 24 MHz oscillator,
  MPU setup), the resource table, and the FreeRTOS settings.
- `common/`: a small blocking debug console with its own `printf` formatter, newlib system calls (so `printf`
  also prints to the console), and `assert`.
- `third_party/`: unmodified files from CMSIS, FreeRTOS, rpmsg-lite, and the NXP MCUXpresso SDK drivers
  (`common`, `iuart`, `igpio`, `rdc`, `mu`). rpmsg-lite uses its `imx8mq_m4` platform layer, because the
  Messaging Unit and the Cortex-M4 work the same way on the i.MX 7Dual.

### Implementation Notes

- **Clocks**: Linux owns the PLLs. The firmware only enables the clocks it uses (the UART2 root from the 24 MHz
  oscillator, its clock gate, and the MU clock gate) and never reconfigures a PLL. The Cortex-M4 runs at 240 MHz
  from the system PLL, as configured by the boot ROM and U-Boot.
- **RDC**: the Cortex-M4 stays in resource domain 0, like the Cortex-A7. U-Boot gives domain 0 access to the
  UARTs, timers, and other peripherals, so no RDC changes are required.
- **UART_B in DTE mode**: on the Colibri iMX7D, UART_B is used in DTE mode (TX on the pad called
  `UART2_RX_DATA`), as in Linux (`fsl,dte-mode`). The firmware sets `UFCR.DCEDTE` after the UART driver
  initialization.
- **Release builds by default** (`-Os`): the RPMsg examples (FreeRTOS and rpmsg-lite) require it to fit in the
  32 KiB TCML.

## Next Steps

Follow the [Setting Up the Host and Toolchains for HMP Development](02-host-setup.md) guide to prepare the host
computer.

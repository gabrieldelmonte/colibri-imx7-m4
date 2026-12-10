# Setting Up the Host and Toolchains for HMP Development

## Introduction

This guide describes how to set up a Linux host computer to build the Cortex-M4 firmware, the device tree
overlay, and the Linux test tool from this repository, and how to connect to the serial consoles of the
Colibri iMX7D.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Prerequisites

- Hardware prerequisites:
    - A Colibri iMX7D module on an Aster carrier board, with a Toradex BSP 8.0 image installed
    - A 3.3 V USB-to-TTL converter for the Cortex-M4 serial console
- Software prerequisites:
    - A Linux host computer (x86_64 or aarch64). The commands in this guide are for Debian and Ubuntu

## Install the Host Packages

Install the host packages with the following command:

```console
$ sudo apt install cmake curl device-tree-compiler ninja-build xz-utils
```

The following table lists the host tools and the scripts that use them:

| Tool                                                 | Used by                                         | Tested version |
|------------------------------------------------------|-------------------------------------------------|----------------|
| CMake 3.20 or later                                  | `build.sh`                                      |                |
| Ninja                                                | `build.sh`                                      |                |
| `dtc`, `fdtoverlay`, `fdtget` (device-tree-compiler) | `scripts/build-overlay.sh`                      | DTC 1.7.0      |
| `curl` or `wget`, `xz`, `sha256sum`                  | `scripts/get-toolchains.sh`                     |                |
| `clang-format` 18 (optional)                         | `tools/format.sh`, only required to change code | 18.1.3         |

## Install the Toolchains

Two Arm GNU Toolchains are required: `arm-none-eabi` for the Cortex-M4 firmware and `arm-none-linux-gnueabihf`
for the Linux tool. To download both, in the tested version, into the `toolchains/` directory, run the following
command:

```console
$ scripts/get-toolchains.sh
```

The script downloads Arm GNU Toolchain 15.2.rel1 from developer.arm.com (about 290 MB, 2 GB unpacked) and checks
each archive against the SHA-256 checksum stored in the script. If the toolchains are already installed, the
script does nothing. The `toolchains/` directory is ignored by Git.

Then, in every new shell, set up the environment:

```console
$ . scripts/env.sh
```

The `scripts/env.sh` script works in bash and zsh. It sets `ARMGCC_DIR` and `ARMLINUXGCC_DIR` and adds both
`bin/` directories to `PATH`, which gives access to tools such as `arm-none-eabi-gdb` and `objdump`. This step is
optional, because the build scripts find the `toolchains/` directory on their own.

### Use Existing Toolchains

The build scripts look for the compilers in the following order:

| Script                       | First                  | Second                                    | Third                   | Fourth |
|------------------------------|------------------------|-------------------------------------------|-------------------------|--------|
| `build.sh` (Cortex-M4)       | `$ARMGCC_DIR/bin`      | `toolchains/arm-none-eabi/bin`            | `PATH`                  |        |
| `scripts/build-linux-app.sh` | `$ARMLINUXGCC_DIR/bin` | `toolchains/arm-none-linux-gnueabihf/bin` | `$CROSS_COMPILE` prefix | `PATH` |

To use another installation, set `ARMGCC_DIR` to the directory that contains `bin/`:

```console
$ export ARMGCC_DIR=/opt/arm-gnu-toolchain-<version>-arm-none-eabi
```

A variable set in the shell profile takes precedence over `toolchains/`.

> [!NOTE]
> CMake stores the compiler path in the `build/` directory. After switching the Cortex-M4 toolchain, run
> `./build.sh clean` before building again.

## Connect to the Serial Consoles

The Cortex-A7 and the Cortex-M4 use separate serial consoles:

| Console                     | Colibri signal | Aster connector                                | Host side                  |
|-----------------------------|----------------|------------------------------------------------|----------------------------|
| Cortex-A7: U-Boot and Linux | UART_A         | X4 micro-USB (on-board FTDI)                   | `/dev/ttyUSB0`             |
| **Cortex-M4 firmware**      | **UART_B**     | **X20 pin 8 = TXD, pin 10 = RXD, pin 6 = GND** | 3.3 V USB-to-TTL converter |

Connect the converter to the Aster X20 header as follows:

| USB-to-TTL signal | Aster X20 pin       |
|-------------------|---------------------|
| RX                | Pin 8 (UART_B TXD)  |
| TX                | Pin 10 (UART_B RXD) |
| GND               | Pin 6               |

> [!CAUTION]
> UART_B uses 3.3 V levels. A 5 V converter can damage the module.

Both consoles use 115200 baud, 8N1, and no flow control. Install minicom and open each console in its own
terminal:

```console
$ sudo apt install minicom
$ minicom -D /dev/ttyUSB0 -b 115200
$ minicom -D /dev/ttyUSB1 -b 115200
```

The first command opens the Cortex-A7 console. The second opens the Cortex-M4 console; replace `/dev/ttyUSB1`
with the device of the USB-to-TTL converter.

### Configure Minicom

By default, minicom enables hardware flow control. In that case, typed characters do not reach the Cortex-M4,
because the UART_B RTS and CTS lines are not used. To disable hardware flow control and save it as the default,
use the following key sequence: `Ctrl-A O` → **Serial port setup** → `F` (**Hardware Flow Control: No**) →
`Enter` → **Save setup as dfl** → **Exit**.

The following minicom keys are also useful:

| Key        | Function                                                                                                   |
|------------|------------------------------------------------------------------------------------------------------------|
| `Ctrl-A A` | Add a line feed after each carriage return. `hello_world` echoes the `Enter` key as a carriage return only |
| `Ctrl-A X` | Exit minicom                                                                                               |

## Access the Module over the Network

The examples copy files with `scp` and run commands with `ssh root@<module-ip>`. The Toradex BSP reference images
allow `root` login without a password on the local network.

## Next Steps

Follow the [How to Compile the Cortex-M4 Firmware](03-build-firmware.md) guide to build the examples.

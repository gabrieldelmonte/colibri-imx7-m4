# How to Compile the Cortex-M4 Firmware

## Introduction

This guide describes how to compile the Cortex-M4 firmware examples with the `build.sh` script, which uses
CMake and Ninja, and how to add a new example.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Prerequisites

- A host computer with the host packages and toolchains installed, as described in the
  [Setting Up the Host and Toolchains for HMP Development](02-host-setup.md) guide

## Compile the Examples

The `build.sh` script builds one example or all of them:

```console
$ ./build.sh <example|all> [release|debug]
$ ./build.sh clean
```

The available examples are `hello_world`, `hello_world_boot`, `rpmsg_str_echo`, and `rpmsg_pingpong`. The
default configuration is `release`.

For example, to build all examples as release builds and `hello_world` as a debug build, run the following
commands:

```console
$ . scripts/env.sh
$ ./build.sh all
$ ./build.sh hello_world debug
```

## Build Outputs

Each build places the following files in `output/<example>/`:

| File                             | Use                                                                   |
|----------------------------------|-----------------------------------------------------------------------|
| `output/<example>/<example>.elf` | U-Boot `bootaux <address>` or Linux RemoteProc (`/lib/firmware`)      |
| `output/<example>/<example>.bin` | U-Boot raw image: copy it to TCML `0x7F8000`, then `bootaux 0x7F8000` |
| `output/<example>/<example>.map` | Linker map                                                            |

Debug builds are placed in `output/<example>-debug/`, with the same file names, so release and debug builds can
coexist. The CMake build directories are `build/<example>-<config>/`. The `./build.sh clean` command removes
`build/` and `output/`, including the overlay and the Linux tool.

## Memory Usage

At the end of each build, the linker prints the memory usage, for example:

```text
Memory region         Used Size  Region Size  %age Used
m_stacktop_and_pc:           8 B          8 B    100.00%
    m_interrupts:         576 B        576 B    100.00%
          m_text:        5424 B      32192 B     16.85%
          m_data:        2128 B        32 KB      6.49%
```

`m_stacktop_and_pc` and `m_interrupts` are always at 100 %, because they are exactly as large as their content.
`m_text` is the TCML (code and constants), and `m_data` is the TCMU (variables, heap, and stack).

The following table lists the memory usage of the release builds with Arm GNU Toolchain 15.2.rel1:

| Example            | TCML used (of 32 KiB) | TCMU used (of 32 KiB) | `.bin` size |
|--------------------|-----------------------|-----------------------|-------------|
| `hello_world`      | 5424 B (17 %)         | 2128 B (6 %)          | 6000 B      |
| `hello_world_boot` | 5556 B (17 %)         | 2128 B (6 %)          | 6132 B      |
| `rpmsg_str_echo`   | 17560 B (55 %)        | 23688 B (72 %)        | 18136 B     |
| `rpmsg_pingpong`   | 17680 B (55 %)        | 23656 B (72 %)        | 18256 B     |

Most of the TCMU usage of the RPMsg examples is the FreeRTOS heap (20 KiB, `configTOTAL_HEAP_SIZE`).

## Debug Builds

The `debug` configuration uses `-O0 -g`. It fits in the TCML for `hello_world` and `hello_world_boot` (the
`hello_world` debug build uses 11440 B of TCML).

> [!WARNING]
> The RPMsg examples do not fit in the TCML as debug builds. Without optimization, FreeRTOS and rpmsg-lite
> need about 34 KiB of code, more than the 32 KiB TCML, and the link fails with `region 'm_text' overflowed`.
> Use the release configuration and `PRINTF` on the debug console for these examples. This repository has no
> JTAG debugger setup.

## Compiler Settings

The compiler flags follow the MCUXpresso SDK armgcc builds:

| Setting | Value                                                                                                                                 |
|---------|---------------------------------------------------------------------------------------------------------------------------------------|
| CPU     | `-mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16`                                                                          |
| C       | `-std=gnu99 -Wall -fno-common -ffunction-sections -fdata-sections -fno-builtin`                                                       |
| Release | `-Os -DNDEBUG`                                                                                                                        |
| Debug   | `-O0 -g -DDEBUG`                                                                                                                      |
| Linker  | `--specs=nano.specs --specs=nosys.specs -Wl,--gc-sections`, `device/MCIMX7D5/gcc/MCIMX7D5_cm4_ram.ld`, 1 KiB stack (`__stack_size__`) |
| Defines | `CPU_MCIMX7D5_cm4`, `SDK_DEBUGCONSOLE=1`, `__STARTUP_CLEAR_BSS`; the RPMsg examples add `SDK_OS_FREE_RTOS` and `__USE_SHMEM`          |

### Use CMake Directly

The examples can also be built with CMake directly, without `build.sh`:

```console
$ cmake -S . -B build/my -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake -DEXAMPLE=hello_world -DCMAKE_BUILD_TYPE=Release
$ cmake --build build/my
```

## Add a New Example

To add a new example, follow the steps below:

1. Create the `examples/<name>/` directory with a `main.c` file. Every `*.c` file in the directory is compiled.
2. Add `<name>` to `EXAMPLES` in `CMakeLists.txt` and in `build.sh`.
3. If the name starts with `rpmsg_`, the build adds FreeRTOS, rpmsg-lite, the MU driver, and the RPMsg resource
   table. In that case, the directory also needs `app.h`, `FreeRTOSConfig.h`, and `rpmsg_config.h`, which can be
   copied from `examples/rpmsg_pingpong/`. Other examples get the empty resource table.

## Next Steps

Follow the [How to Build and Enable the Device Tree Overlay](04-linux-overlay.md) guide to prepare Linux for
the Cortex-M4.

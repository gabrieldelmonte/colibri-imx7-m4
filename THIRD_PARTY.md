# Third-Party Software

## Introduction

The `third_party/` directory contains unmodified copies of the open-source files that this repository needs to
build the Cortex-M4 firmware. The build never requires the MCUXpresso SDK; the SDK was only the source of these
copies.

All files were copied from an MCUXpresso SDK `west` workspace, **SDK version 26.12.00-pvw1**, with
`tools/vendor_third_party.sh` and the list of files in `tools/third_party_files.txt`. Every file keeps its original
copyright header, and each component directory contains the license file of its upstream repository. The paths
below `third_party/<component>/` are the same as in the upstream repository.

## Vendored Components

| Directory                          | Upstream repository                                                                            | Revision       | License                        | Files                                                                                 |
|------------------------------------|------------------------------------------------------------------------------------------------|----------------|--------------------------------|---------------------------------------------------------------------------------------|
| `third_party/cmsis/`               | [mcu-sdk-cmsis](https://github.com/nxp-mcuxpresso/mcu-sdk-cmsis)                               | `6cadb0dd5137` | Apache-2.0 (`LICENSE.txt`)     | CMSIS-Core headers for Cortex-M4 (6)                                                  |
| `third_party/freertos-kernel/`     | [FreeRTOS-Kernel](https://github.com/FreeRTOS/FreeRTOS-Kernel)                                 | `3a22924e0a9d` | MIT (`LICENSE.md`)             | Kernel sources, `include/`, `portable/GCC/ARM_CM4F`, `portable/MemMang/heap_4.c` (24) |
| `third_party/nxp-freertos-kernel/` | [freertos-kernel](https://github.com/nxp-mcuxpresso/freertos-kernel)                           | `7d3700a395c1` | BSD-3-Clause (`LICENSE`)       | `include/freertos_tasks_c_additions.h` (1)                                            |
| `third_party/rpmsg-lite/`          | [rpmsg-lite](https://github.com/nxp-mcuxpresso/rpmsg-lite)                                     | `f864946607af` | BSD-3-Clause (`LICENSE`)       | Core, virtqueue, FreeRTOS environment, `imx8mq_m4` platform layer (18)                |
| `third_party/mcux-multicore/`      | [mcuxsdk-middleware-multicore](https://github.com/nxp-mcuxpresso/mcuxsdk-middleware-multicore) | `cc8a77934444` | BSD-3-Clause (`LICENSE`)       | `remoteproc/remoteproc.h`, `remoteproc/empty_rsc_table.c` (2)                         |
| `third_party/mcux-sdk-core/`       | [mcuxsdk-core](https://github.com/nxp-mcuxpresso/mcuxsdk-core)                                 | `b2cee0c457e7` | BSD-3-Clause (`COPYING-BSD-3`) | Drivers: `common`, `iuart`, `igpio`, `rdc`, `mu` (12)                                 |

> [!NOTE]
> The rpmsg-lite `imx8mq_m4` platform layer is used unchanged for the i.MX 7Dual: the Messaging Unit (B side at
> `0x30AB0000`, `MU_M4_IRQn` 97), the channel, and the message format used by the Linux `imx_rproc` driver are the
> same on both processors.

> [!NOTE]
> The NXP components (`debug_console_lite`, UART adapter, `str`, `assert`, `misc_utilities`) are not included:
> their repository ([mcux-component](https://github.com/nxp-mcuxpresso/mcux-component)) is distributed under the
> NXP `LA_OPT_Online_Code_Hosting` agreement. This repository uses its own small debug console and system call
> stubs instead (`common/`, BSD-3-Clause), with the same `PRINTF`, `PUTCHAR`, and `GETCHAR` API.

## Files Derived from the MCUXpresso SDK

The i.MX 7Dual device support (`device/MCIMX7D5/`), the Colibri iMX7D board files (`board/colibri_imx7d/`), and
the `examples/rpmsg_str_echo/` example (`main.c`, `FreeRTOSConfig.h`, `rpmsg_config.h`, `hardware_init.c`, and
`app.h`; `examples/rpmsg_pingpong/` reuses its `FreeRTOSConfig.h` and `rpmsg_config.h`) are modified copies of
MCUXpresso SDK files (BSD-3-Clause). They come mostly from the i.MX 8M Quad (MIMX8MQ6) device, the `evkmimx8mq`
board, and the `rpmsg_lite_str_echo_rtos` example, and are adapted for the i.MX 7Dual Cortex-M4 (also with
`for (;;)` loops written as `while (1)`). Each file keeps the NXP copyright notice.

The derived files come from the following repositories:

| Repository                                                             | Revision       | License      |
|------------------------------------------------------------------------|----------------|--------------|
| [mcux-devices-imx](https://github.com/nxp-mcuxpresso/mcux-devices-imx) | `c80524e51b7e` | BSD-3-Clause |
| [mcuxsdk-examples](https://github.com/nxp-mcuxpresso/mcuxsdk-examples) | `7f27ca7c319e` | BSD-3-Clause |
| [mcuxsdk-core](https://github.com/nxp-mcuxpresso/mcuxsdk-core)         | `b2cee0c457e7` | BSD-3-Clause |

## Update the Third-Party Files

To update the files from another SDK version, install that SDK with `west`, run
`tools/vendor_third_party.sh <path>/mcuxsdk`, and update the revisions in this file. Refer to the
[How to Maintain the Repository](docs/08-maintaining.md#update-the-third-party-code) guide for more information.

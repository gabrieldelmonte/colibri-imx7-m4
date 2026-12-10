# colibri-imx7-m4

> [!WARNING]
> This is a personal project, not a Toradex or NXP product.

This repository provides Cortex-M4 firmware examples for the **Toradex Colibri iMX7D** System-on-Module, running
next to Linux on the Cortex-A7 cores (heterogeneous multicore processing, HMP). Everything required to build the
examples is included in this repository, without the MCUXpresso SDK, `west`, or a Linux kernel tree. The host
only needs two Arm GNU Toolchains, which a script downloads, CMake, and Ninja.

The following examples are available:

| Example            | Description                                                              | Start method                                          |
|--------------------|--------------------------------------------------------------------------|-------------------------------------------------------|
| `hello_world`      | Prints a banner on the Cortex-M4 console and echoes the typed characters | U-Boot `bootaux` (`.elf` or `.bin`), Linux RemoteProc |
| `hello_world_boot` | Started from U-Boot, prints a line every second while Linux boots        | U-Boot `bootaux`                                      |
| `rpmsg_str_echo`   | RPMsg string echo; the Linux side is `/dev/ttyRPMSG0`                    | Linux RemoteProc, or U-Boot with Linux attaching      |
| `rpmsg_pingpong`   | RPMsg ping-pong with a Linux tool (`/dev/rpmsgN`), with round-trip times | Linux RemoteProc, or U-Boot with Linux attaching      |

Every firmware build produces an `.elf` file, for U-Boot or Linux RemoteProc, and a `.bin` file, a raw image for
U-Boot.

## Download

Prebuilt files are attached to each release on the GitHub **Releases** page: the four firmware examples (`.elf`
and `.bin`), the overlay `colibri-imx7d-m4-rpmsg.dtbo`, the Linux tool `rpmsg_pingpong-linux-armhf`, and a
`.tar.gz` archive with all of them. GitHub Actions also builds every push (`.github/workflows/build.yml`); the
files of each run are available under **Actions** → the run → **Artifacts**.

## Quick Start

The commands below follow the [Typographic Conventions](docs/00-typographic-conventions.md): `$` for the host
computer and `#` for the module.

On a Linux host (x86_64 or aarch64) with CMake 3.20 or later, Ninja, dtc, curl, and xz installed, as described in
[Setting Up the Host and Toolchains for HMP Development](docs/02-host-setup.md), clone the repository, download
the toolchains, and build everything:

```console
$ git clone <repository-url> colibri-imx7-m4
$ cd colibri-imx7-m4
$ scripts/get-toolchains.sh
$ . scripts/env.sh
$ ./build.sh all
$ scripts/build-overlay.sh
$ scripts/build-linux-app.sh
```

The build places the files in `output/`:

| Output                                       | Content                             |
|----------------------------------------------|-------------------------------------|
| `output/<example>/<example>.{elf,bin,map}`   | Cortex-M4 firmware                  |
| `output/overlay/colibri-imx7d-m4-rpmsg.dtbo` | Linux device tree overlay           |
| `output/linux/rpmsg_pingpong`                | Linux side of the ping-pong example |

Then, enable the overlay on the module, as described in
[How to Build and Enable the Device Tree Overlay](docs/04-linux-overlay.md), and start a firmware, as described in
[How to Load and Run Firmware on the Cortex-M4](docs/05-load-and-run.md). For example, from Linux:

```console
$ scp output/hello_world/hello_world.elf root@<module-ip>:/lib/firmware/
$ ssh root@<module-ip>
# echo hello_world.elf > /sys/class/remoteproc/remoteproc0/firmware
# echo start > /sys/class/remoteproc/remoteproc0/state
```

The Cortex-M4 prints on Colibri **UART_B** (Aster carrier board: X20 pin 8 TX, pin 10 RX, 3.3 V, 115200 8N1).

## Documentation

0. [Typographic Conventions](docs/00-typographic-conventions.md): command prompts, placeholders, notes, warnings,
   and cautions
1. [Cortex-M4 Overview for the Colibri iMX7D](docs/01-overview.md): processor cores, memory map, firmware formats,
   device tree overlay
2. [Setting Up the Host and Toolchains for HMP Development](docs/02-host-setup.md): host packages, toolchains,
   serial consoles
3. [How to Compile the Cortex-M4 Firmware](docs/03-build-firmware.md): `build.sh`, outputs, memory usage, debug
   builds
4. [How to Build and Enable the Device Tree Overlay](docs/04-linux-overlay.md): build, test, and enable the
   overlay
5. [How to Load and Run Firmware on the Cortex-M4](docs/05-load-and-run.md): U-Boot `bootaux`, automatic start,
   Linux RemoteProc
6. [HMP RPMsg Guide](docs/06-rpmsg-examples.md): string echo and ping-pong examples
7. [Troubleshooting](docs/07-troubleshooting.md): common problems and solutions
8. [How to Maintain the Repository](docs/08-maintaining.md): third-party updates, code style, CI, and releases

## Tested Setup

The examples were tested with the following hardware and software:

| Item          | Version                                                                                   |
|---------------|-------------------------------------------------------------------------------------------|
| Module        | Colibri iMX7D 1GB (eMMC) V1.1A                                                            |
| Carrier board | Aster V1.1B                                                                               |
| Linux image   | Toradex BSP 8.0 (Linux 6.18.59-8.0, upstream-based kernel, `imx_rproc` + `rpmsg` drivers) |
| U-Boot        | 2026.07-8.0 (Toradex)                                                                     |
| Toolchains    | Arm GNU Toolchain 15.2.rel1 (`arm-none-eabi`, `arm-none-linux-gnueabihf`)                 |

Other Colibri iMX7 variants and carrier boards should work with minor changes (UART pins, device tree name, and
boot partition), but they have not been tested.

## Repository Layout

The repository is organized as follows:

```text
colibri-imx7-m4
├── .github/workflows/   - GitHub Actions: build on every push and pull request, release on a v* tag
├── board/colibri_imx7d/ - Board support: pins, clocks, MPU, resource table, FreeRTOS settings
├── cmake/               - CMake toolchain file (arm-none-eabi)
├── common/              - Own debug console, newlib system calls, assert
├── device/MCIMX7D5/     - i.MX 7Dual Cortex-M4 device support: registers, startup, linker script, clocks
├── docs/                - Documentation
├── examples/            - The M4 firmware examples
├── linux/               - Linux side: device tree overlay and the ping-pong tool
├── scripts/             - Toolchain download and environment, overlay and Linux tool builds, release packaging
├── third_party/         - Unmodified upstream sources (CMSIS, FreeRTOS, rpmsg-lite, NXP drivers)
├── tools/               - Maintenance: vendoring, header generator, code formatting
├── .clang-format        - C code style, applied by tools/format.sh
├── .gitignore           - Keeps build/, output/ and toolchains/ out of git
├── build.sh             - Firmware build entry point (CMake + Ninja)
├── CMakeLists.txt       - Firmware build description: sources, flags, outputs per example
├── LICENSE              - BSD-3-Clause license of the own code
├── README.md            - This file
└── THIRD_PARTY.md       - Origin, revision and license of every third-party file
```

## License

- Own code: BSD-3-Clause ([LICENSE](LICENSE)).
- Device tree overlay: GPL-2.0-or-later OR MIT, as the Toradex device tree overlays.
- Third-party code: the original licenses (BSD-3-Clause, MIT, and Apache-2.0) apply, as listed in
  [THIRD_PARTY.md](THIRD_PARTY.md) and in the license files in `third_party/`.

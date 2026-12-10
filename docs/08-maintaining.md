# How to Maintain the Repository

## Introduction

This guide describes how to maintain this repository: how to update the third-party code, regenerate the device
headers, format the source code, and create releases with GitHub Actions.

This guide complies with the [Typographic Conventions](00-typographic-conventions.md).

## Prerequisites

- A host computer set up as described in the [Setting Up the Host and Toolchains for HMP Development](02-host-setup.md)
  guide
- For third-party updates: an MCUXpresso SDK workspace, installed with `west` as described in the NXP MCUXpresso
  SDK documentation

## Update the Third-Party Code

The `third_party/` directory contains unmodified copies of upstream files, together with the license file of each
project. The list of files is `tools/third_party_files.txt`, and the origin, revision, and license of each
directory are listed in [THIRD_PARTY.md](../THIRD_PARTY.md). Files that were changed for this port are located
outside `third_party/` (`device/`, `board/`, and `examples/rpmsg_str_echo/`) and are also listed there.

> [!WARNING]
> Do not edit files in `third_party/`. To change a file, copy it outside `third_party/` instead.

To update the third-party code to a newer MCUXpresso SDK, follow the steps below:

1. Install the new SDK revision with `west`, as described in the NXP MCUXpresso SDK documentation.
2. Copy the files again:

   ```console
   $ tools/vendor_third_party.sh <path-to-mcuxsdk>
   ```

3. Update the revisions in `THIRD_PARTY.md`, then build all examples and test them on the module.
4. Compare the derived files in `device/` and `board/` with their new upstream versions (the i.MX 8M Quad files
   they come from), and carry over fixes manually.

## Regenerate the Device Headers

`device/MCIMX7D5/MCIMX7D5_cm4_COMMON.h` (interrupt list and peripheral instances), the `periph/PERI_*.h` headers,
and the startup file are generated from the i.MX 8M Quad files of the SDK, which have the same peripherals, and
from the NXP FreeRTOS BSP for the i.MX 7Dual ([FreeRTOS-Colibri-iMX7](https://github.com/toradex/FreeRTOS-Colibri-iMX7)),
which provides the interrupt numbers, base addresses, and RDC lists. To regenerate them, run the following
command:

```console
$ python3 -I tools/gen_mcimx7d5.py <path-to-mcuxsdk> <path-to-FreeRTOS-Colibri-iMX7> [repository]
```

The script is kept so that the headers can be regenerated from a newer SDK; its output is identical to the files
in the repository. The UART_B pad definitions in `device/MCIMX7D5/drivers/fsl_iomuxc.h` are written by hand from
the i.MX 7Dual reference manual.

## Format the Source Code

The C code outside `third_party/` follows `.clang-format` (clang-format 18): 4 spaces, opening braces on the same
line, no braces around single-statement bodies, `while (1)` for endless loops, and 120 columns.

To format all C files outside `third_party/`, `build/`, `output/`, and `toolchains/`, run the following command:

```console
$ tools/format.sh
```

To only report the files that are not formatted, without changing them, run the following command:

```console
$ tools/format.sh --check
```

## Continuous Integration and Releases

The `.github/workflows/build.yml` workflow runs on every push to `main`, on pull requests, and manually from
**Actions** → **build** → **Run workflow**. On an Ubuntu 24.04 runner, it performs the following steps:

1. Installs CMake, Ninja, dtc, and clang-format, and checks the code style with `tools/format.sh --check`.
2. Downloads the toolchains with `scripts/get-toolchains.sh`. The toolchains are cached, and a new version in that
   script refreshes the cache.
3. Builds everything with `./build.sh all`, `scripts/build-overlay.sh`, and `scripts/build-linux-app.sh`.
4. Packages the outputs with `scripts/package-release.sh` and uploads them as the artifact of the run.

A pushed tag that starts with `v`, for example `v1.0.0`, also creates a GitHub release with the same files and
release notes generated from the commits since the previous release.

The package can also be created locally, after the three builds:

```console
$ scripts/package-release.sh v1.0.0
```

The package is created as `output/dist/colibri-imx7-m4-v1.0.0.tar.gz`, and the individual release files are
placed in `output/dist/assets/`.

### Create a Release

> [!WARNING]
> The CI workflow only builds the firmware; it does not test it. Test a release on a module before tagging it.

To create a release, tag the commit and push the tag:

```console
$ git tag -a v1.0.0 -m "colibri-imx7-m4 v1.0.0"
$ git push origin v1.0.0
```

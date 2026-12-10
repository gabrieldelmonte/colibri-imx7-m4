#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Build the Colibri iMX7D Cortex-M4 examples.
#
#   ./build.sh <example|all> [release|debug]
#   ./build.sh clean
#
# Examples: hello_world, hello_world_boot, rpmsg_str_echo, rpmsg_pingpong
# Output:   output/<example>/<example>.elf   U-Boot "bootaux <addr>" or Linux remoteproc (/lib/firmware)
#           output/<example>/<example>.bin   U-Boot raw image: copy to 0x7F8000 (TCML) and "bootaux 0x7F8000"
#           output/<example>/<example>.map   linker map
#           (debug builds go to output/<example>-debug/, with the same file names)
# Needs: Arm GNU Toolchain arm-none-eabi: ARMGCC_DIR=<toolchain root>, or toolchains/arm-none-eabi
#        (scripts/get-toolchains.sh), or arm-none-eabi-gcc in PATH; cmake >= 3.20, ninja.
#        After switching toolchains, run "./build.sh clean" (CMake keeps the compiler path in build/).
# Default configuration is "release" (-Os). "debug" (-O0 -g) only fits the 32 KiB TCM for the bare-metal
# examples; the FreeRTOS/RPMsg examples overflow it.

set -euo pipefail

EXAMPLES="hello_world hello_world_boot rpmsg_str_echo rpmsg_pingpong"
ROOT=$(cd "$(dirname "$0")" && pwd)

usage() {
    echo "usage: $0 <example|all> [release|debug]   |   $0 clean"
    echo "examples: $EXAMPLES"
    exit 1
}

[ $# -ge 1 ] || usage

if [ "$1" = "clean" ]; then
    rm -rf "$ROOT/build" "$ROOT/output"
    echo "removed build/ and output/"
    exit 0
fi

target=$1
config=${2:-release}
case "$config" in
    release) build_type=Release ;;
    debug)   build_type=Debug ;;
    *)       usage ;;
esac

if [ "$target" = "all" ]; then
    list=$EXAMPLES
else
    case " $EXAMPLES " in
        *" $target "*) list=$target ;;
        *) echo "unknown example: $target"; usage ;;
    esac
fi

# tool checks; toolchain: $ARMGCC_DIR, else toolchains/arm-none-eabi (scripts/get-toolchains.sh), else PATH
if [ -z "${ARMGCC_DIR:-}" ] && [ -x "$ROOT/toolchains/arm-none-eabi/bin/arm-none-eabi-gcc" ]; then
    export ARMGCC_DIR="$ROOT/toolchains/arm-none-eabi"
fi
if [ -n "${ARMGCC_DIR:-}" ]; then
    gcc="$ARMGCC_DIR/bin/arm-none-eabi-gcc"
else
    gcc=$(command -v arm-none-eabi-gcc || true)
fi
if [ -z "$gcc" ] || [ ! -x "$gcc" ]; then
    echo "arm-none-eabi-gcc not found: run scripts/get-toolchains.sh, set ARMGCC_DIR or add it to PATH" >&2
    exit 1
fi
for tool in cmake ninja; do
    command -v "$tool" >/dev/null || { echo "$tool not found in PATH" >&2; exit 1; }
done
echo "toolchain: $("$gcc" --version | head -n 1)"

for ex in $list; do
    bdir="$ROOT/build/$ex-$config"
    if [ "$config" = "debug" ]; then
        odir_name="$ex-debug"
    else
        odir_name="$ex"
    fi
    odir="$ROOT/output/$odir_name"
    echo "=== $ex ($config)"
    cmake -S "$ROOT" -B "$bdir" -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/arm-none-eabi.cmake" \
        -DEXAMPLE="$ex" -DCMAKE_BUILD_TYPE="$build_type" >/dev/null
    cmake --build "$bdir"
    mkdir -p "$odir"
    cp "$bdir/$ex.elf" "$bdir/$ex.bin" "$bdir/$ex.map" "$odir/"
    bin_size=$(stat -c %s "$odir/$ex.bin")
    if [ "$bin_size" -gt 32768 ]; then
        echo "error: $ex.bin is $bin_size bytes, larger than the 32 KiB TCML" >&2
        exit 1
    fi
    echo "-> output/$odir_name/$ex.elf, output/$odir_name/$ex.bin ($bin_size bytes)"
done

#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Cross-compile the Linux-side test tools for the Colibri iMX7D (Cortex-A7, 32-bit Arm, hard float).
#
#   scripts/build-linux-app.sh
#
# Output: output/linux/rpmsg_pingpong   copy it to the module, e.g. scp output/linux/rpmsg_pingpong root@<module-ip>:
# Needs:  the Linux cross compiler arm-none-linux-gnueabihf (Arm GNU Toolchain), first found of:
#         ARMLINUXGCC_DIR=<toolchain root>, toolchains/arm-none-linux-gnueabihf (scripts/get-toolchains.sh),
#         CROSS_COMPILE=<prefix> (e.g. /opt/gcc/bin/arm-none-linux-gnueabihf-), arm-none-linux-gnueabihf-gcc in PATH.
# The tool is linked statically, so it runs whatever C library version the module image has.

set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
ODIR="$ROOT/output/linux"
APPS="rpmsg_pingpong"

if [ $# -ne 0 ]; then
    echo "usage: $0" >&2
    exit 1
fi

if [ -n "${ARMLINUXGCC_DIR:-}" ]; then
    cc="$ARMLINUXGCC_DIR/bin/arm-none-linux-gnueabihf-gcc"
elif [ -x "$ROOT/toolchains/arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-gcc" ]; then
    cc="$ROOT/toolchains/arm-none-linux-gnueabihf/bin/arm-none-linux-gnueabihf-gcc"
else
    cc="${CROSS_COMPILE:-arm-none-linux-gnueabihf-}gcc"
fi
command -v "$cc" >/dev/null || {
    echo "$cc not found: run scripts/get-toolchains.sh, set ARMLINUXGCC_DIR or CROSS_COMPILE, or add it to PATH" >&2
    exit 1
}
echo "compiler: $("$cc" --version | head -n 1)"

mkdir -p "$ODIR"
for app in $APPS; do
    "$cc" -std=gnu11 -O2 -Wall -Wextra -static -s -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard \
        -o "$ODIR/$app" "$ROOT/linux/$app/$app.c"
    echo "-> output/linux/$app ($(stat -c %s "$ODIR/$app") bytes)"
done

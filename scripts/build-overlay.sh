#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Build the Linux device tree overlay that enables the Cortex-M4 (remoteproc + RPMsg).
#
#   scripts/build-overlay.sh [--test <base.dtb>]
#
# Output: output/overlay/colibri-imx7d-m4-rpmsg.dtbo
#         copy it to /boot/overlays/ on the module and add it to fdt_overlays in /boot/overlays.txt.
# --test <base.dtb>: also apply the overlay to a base device tree with fdtoverlay (like U-Boot does at boot)
#         and check the merged result. Use the module's own base DTB, e.g. copied from the module:
#         scp root@<module-ip>:/boot/imx7d-colibri-emmc-aster.dtb .
# Needs: dtc (device-tree-compiler package); --test also needs fdtoverlay and fdtget (same package).

set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
NAME=colibri-imx7d-m4-rpmsg
SRC="$ROOT/linux/overlays/$NAME.dtso"
ODIR="$ROOT/output/overlay"
DTBO="$ODIR/$NAME.dtbo"

usage() {
    echo "usage: $0 [--test <base.dtb>]"
    exit 1
}

base=""
case "${1:-}" in
    "") ;;
    --test)
        [ $# -eq 2 ] || usage
        base=$2
        [ -f "$base" ] || { echo "base DTB not found: $base" >&2; exit 1; }
        ;;
    *) usage ;;
esac

tools="dtc"
[ -z "$base" ] || tools="dtc fdtoverlay fdtget"
for tool in $tools; do
    command -v "$tool" >/dev/null || { echo "$tool not found: install the device-tree-compiler package" >&2; exit 1; }
done
echo "dtc: $(dtc --version | head -n 1)"

mkdir -p "$ODIR"
# -@: keep the label symbols (__fixups__/__local_fixups__), needed to apply an overlay
dtc -@ -I dts -O dtb -o "$DTBO" "$SRC"
echo "(dtc warnings reg_format/ranges_format/avoid_default_addr_size are expected for an overlay, see docs/04-linux-overlay.md)"
echo "-> output/overlay/$NAME.dtbo ($(stat -c %s "$DTBO") bytes)"

[ -n "$base" ] || exit 0

merged="$ODIR/$NAME-test-merged.dtb"
fdtoverlay -i "$base" -o "$merged" "$DTBO"

# Spot checks on the merged tree: the nodes the overlay adds or changes.
fail=0
check() { # <node> <property> <expected> [fdtget type, e.g. x for hex cells]
    local node=$1 prop=$2 expected=$3 value
    value=$(fdtget ${4:+-t "$4"} "$merged" "$node" "$prop" 2>/dev/null) || value="(missing)"
    if [ "$value" = "$expected" ]; then
        echo "  ok    $node $prop = $value"
    else
        echo "  FAIL  $node $prop = $value (expected $expected)" >&2
        fail=1
    fi
}
check_label() { # <label> <property> <expected>: node found through the base DTB's /__symbols__
    local path
    if path=$(fdtget "$merged" /__symbols__ "$1" 2>/dev/null); then
        check "$path" "$2" "$3"
    else
        echo "  FAIL  label $1 not in /__symbols__ (base DTB built without dtc -@?)" >&2
        fail=1
    fi
}
echo "fdtoverlay on $(basename "$base"): OK, checking the merged tree:"
check /imx7d-cm4 compatible "fsl,imx7d-cm4"
check /imx7d-cm4 mbox-names "tx rx rxdb"
check /reserved-memory/vdev0buffer@afe00000 compatible "shared-dma-pool"
check /reserved-memory/vdev0buffer@afe00000 reg "afe00000 100000" x
check /reserved-memory/vdev0vring0@aff00000 reg "aff00000 8000" x
check /reserved-memory/vdev0vring1@aff08000 reg "aff08000 8000" x
check /reserved-memory/rsc-table@affff000 reg "affff000 1000" x
check /soc/sram@180000 compatible "mmio-sram"
check_label mu0a status "okay"
check_label uart2 status "reserved"
rm -f "$merged"
[ "$fail" -eq 0 ] || { echo "merged tree check failed" >&2; exit 1; }
echo "all checks passed"

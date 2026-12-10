#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Copy the third-party sources this repository needs from an MCUXpresso SDK west workspace into
# third_party/, unmodified, together with each component's license file.
# Maintainer tool only: building the firmware never needs the SDK.
#
# Usage: tools/vendor_third_party.sh <path-to-mcuxsdk>    (the "mcuxsdk" folder of a west workspace)
#
# The SDK path prefix decides the destination component folder (internal paths are kept as in the
# component's own upstream repository, see THIRD_PARTY.md for URLs and revisions).

set -euo pipefail

if [ $# -ne 1 ] || [ ! -d "$1/drivers" ]; then
    echo "usage: $0 <path-to-mcuxsdk>" >&2
    exit 1
fi

SDK=$(cd "$1" && pwd)
REPO=$(cd "$(dirname "$0")/.." && pwd)
LIST="$REPO/tools/third_party_files.txt"
DEST="$REPO/third_party"

# <SDK path prefix>  <destination folder under third_party/>  <license file of that component (SDK path)>
MAP=(
    "arch/arm/CMSIS/|cmsis/|arch/arm/CMSIS/LICENSE.txt"
    "rtos/freertos/freertos-kernel-upstream/|freertos-kernel/|rtos/freertos/freertos-kernel-upstream/LICENSE.md"
    "rtos/freertos/freertos-kernel/|nxp-freertos-kernel/|rtos/freertos/freertos-kernel/LICENSE"
    "middleware/multicore/rpmsg-lite/|rpmsg-lite/|middleware/multicore/rpmsg-lite/LICENSE"
    "middleware/multicore/|mcux-multicore/|middleware/multicore/LICENSE"
    "drivers/|mcux-sdk-core/drivers/|COPYING-BSD-3"
)

map_path() {
    local f=$1 entry prefix dst
    for entry in "${MAP[@]}"; do
        prefix=${entry%%|*}
        dst=${entry#*|}; dst=${dst%%|*}
        if [[ "$f" == "$prefix"* ]]; then
            echo "${dst}${f#"$prefix"}"
            return 0
        fi
    done
    return 1
}

count=0
while IFS= read -r f; do
    [[ -z "$f" || "$f" == \#* ]] && continue
    if [ ! -f "$SDK/$f" ]; then
        echo "missing in SDK: $f" >&2
        exit 1
    fi
    rel=$(map_path "$f") || { echo "no mapping for: $f" >&2; exit 1; }
    mkdir -p "$DEST/$(dirname "$rel")"
    cp -p "$SDK/$f" "$DEST/$rel"
    count=$((count + 1))
done < "$LIST"

# license files: one per component folder
for entry in "${MAP[@]}"; do
    dst=${entry#*|}; dst=${dst%%|*}
    lic=${entry##*|}
    top=${dst%%/*}
    if [ -d "$DEST/$top" ]; then
        cp -p "$SDK/$lic" "$DEST/$top/$(basename "$lic")"
    fi
done

echo "vendored $count files into $DEST"

#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Collect the build outputs into the files published on GitHub (workflow artifacts and releases).
#
#   scripts/package-release.sh [version]
#
# Run after ./build.sh all, scripts/build-overlay.sh and scripts/build-linux-app.sh.
# version: e.g. v1.0.0; default: "git describe --tags --always --dirty", or "dev" outside a git checkout.
#
# Output in output/dist/:
#   colibri-imx7-m4-<version>.tar.gz   everything below in one folder, plus README.md, LICENSE, THIRD_PARTY.md
#   assets/                            the same files flat, for a GitHub release page:
#     <example>.elf, <example>.bin     M4 firmware (release builds)
#     colibri-imx7d-m4-rpmsg.dtbo      Linux device tree overlay
#     rpmsg_pingpong-linux-armhf       Linux side of the ping-pong example (static, Cortex-A7)
#     SHA256SUMS                       checksums of the files above

set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
EXAMPLES="hello_world hello_world_boot rpmsg_str_echo rpmsg_pingpong"
OVERLAY=colibri-imx7d-m4-rpmsg.dtbo

if [ $# -gt 1 ]; then
    echo "usage: $0 [version]" >&2
    exit 1
fi
version=${1:-$(git -C "$ROOT" describe --tags --always --dirty 2>/dev/null || echo dev)}
name="colibri-imx7-m4-$version"

# everything must have been built
missing=0
for ex in $EXAMPLES; do
    for ext in elf bin map; do
        [ -f "$ROOT/output/$ex/$ex.$ext" ] || { echo "missing output/$ex/$ex.$ext (run ./build.sh all)" >&2; missing=1; }
    done
done
[ -f "$ROOT/output/overlay/$OVERLAY" ] || { echo "missing output/overlay/$OVERLAY (run scripts/build-overlay.sh)" >&2; missing=1; }
[ -f "$ROOT/output/linux/rpmsg_pingpong" ] ||
    { echo "missing output/linux/rpmsg_pingpong (run scripts/build-linux-app.sh)" >&2; missing=1; }
[ "$missing" -eq 0 ] || exit 1

dist="$ROOT/output/dist"
rm -rf "$dist"
pkg="$dist/$name"
assets="$dist/assets"
mkdir -p "$pkg/firmware" "$pkg/overlay" "$pkg/linux" "$assets"

for ex in $EXAMPLES; do
    mkdir -p "$pkg/firmware/$ex"
    cp "$ROOT/output/$ex/$ex.elf" "$ROOT/output/$ex/$ex.bin" "$ROOT/output/$ex/$ex.map" "$pkg/firmware/$ex/"
    cp "$ROOT/output/$ex/$ex.elf" "$ROOT/output/$ex/$ex.bin" "$assets/"
done
cp "$ROOT/output/overlay/$OVERLAY" "$pkg/overlay/"
cp "$ROOT/output/overlay/$OVERLAY" "$assets/"
cp "$ROOT/output/linux/rpmsg_pingpong" "$pkg/linux/"
cp "$ROOT/output/linux/rpmsg_pingpong" "$assets/rpmsg_pingpong-linux-armhf"
cp "$ROOT/README.md" "$ROOT/LICENSE" "$ROOT/THIRD_PARTY.md" "$pkg/"

(cd "$pkg" && find . -type f ! -name SHA256SUMS | sort | xargs sha256sum >SHA256SUMS)
(cd "$assets" && sha256sum -- * >SHA256SUMS)
tar -C "$dist" -czf "$dist/$name.tar.gz" "$name"

echo "-> output/dist/$name.tar.gz"
echo "-> output/dist/assets/ ($(ls "$assets" | wc -l) files)"

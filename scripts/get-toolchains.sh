#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Download the two Arm GNU Toolchains this repository uses into toolchains/ (ignored by git):
#
#   toolchains/arm-none-eabi/              Cortex-M4 firmware (build.sh)
#   toolchains/arm-none-linux-gnueabihf/   Linux tools for the Cortex-A7 (scripts/build-linux-app.sh)
#
#   scripts/get-toolchains.sh
#
# The version is pinned below and every archive is checked against the SHA-256 published by Arm.
# Running it again does nothing if the same version is already installed. Host: Linux x86_64 or aarch64.
# Needs: curl or wget, tar with xz support, sha256sum; about 300 MB download, 2 GB on disk.
# Afterwards build.sh and the scripts find the toolchains on their own; ". scripts/env.sh" also puts them in PATH.

set -euo pipefail

VERSION=15.2.rel1
URL_BASE="https://developer.arm.com/-/media/Files/downloads/gnu/$VERSION/binrel"
TARGETS="arm-none-eabi arm-none-linux-gnueabihf"
ROOT=$(cd "$(dirname "$0")/.." && pwd)
DEST="$ROOT/toolchains"

# SHA-256 of the archives, from Arm's <archive>.sha256asc files
sha256_of() {
    case "$1" in
        arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-eabi.tar.xz)
            echo 597893282ac8c6ab1a4073977f2362990184599643b4c5ee34870a8215783a16 ;;
        arm-gnu-toolchain-15.2.rel1-x86_64-arm-none-linux-gnueabihf.tar.xz)
            echo 3c65d820a6b8f677f8f6fbfc749fe00a4f16dde12341436c9df5b7092a47c0fb ;;
        arm-gnu-toolchain-15.2.rel1-aarch64-arm-none-eabi.tar.xz)
            echo d061559d814b205ed30c5b7c577c03317ec447ca51cd5a159d26b12a5bbeb20c ;;
        arm-gnu-toolchain-15.2.rel1-aarch64-arm-none-linux-gnueabihf.tar.xz)
            echo 6e5871df39a38b3a4c1374ea06f82fe0fe0c2927ddd2c060401fd60a5d045859 ;;
        *) return 1 ;;
    esac
}

if [ $# -ne 0 ]; then
    echo "usage: $0" >&2
    exit 1
fi

case "$(uname -s)-$(uname -m)" in
    Linux-x86_64)          host=x86_64 ;;
    Linux-aarch64 | Linux-arm64) host=aarch64 ;;
    *)
        echo "unsupported host $(uname -s) $(uname -m): get the toolchains from" >&2
        echo "https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads and set ARMGCC_DIR / ARMLINUXGCC_DIR" >&2
        exit 1
        ;;
esac

if command -v curl >/dev/null; then
    fetch() { curl -fL --retry 3 -o "$2" "$1"; }
elif command -v wget >/dev/null; then
    fetch() { wget -O "$2" "$1"; }
else
    echo "curl or wget is needed" >&2
    exit 1
fi
for tool in tar xz sha256sum; do
    command -v "$tool" >/dev/null || { echo "$tool not found in PATH" >&2; exit 1; }
done

mkdir -p "$DEST"
for target in $TARGETS; do
    dir="$DEST/$target"
    stamp="$VERSION-$host-$target"
    if [ -f "$dir/.installed" ] && [ "$(cat "$dir/.installed")" = "$stamp" ]; then
        echo "=== $target: $VERSION already installed"
        continue
    fi

    archive="arm-gnu-toolchain-$VERSION-$host-$target.tar.xz"
    sha=$(sha256_of "$archive") || { echo "no SHA-256 known for $archive" >&2; exit 1; }
    echo "=== $target: downloading $archive"
    fetch "$URL_BASE/$archive" "$DEST/$archive.part"
    echo "$sha  $DEST/$archive.part" | sha256sum -c --quiet - || {
        echo "SHA-256 mismatch for $archive, download removed" >&2
        rm -f "$DEST/$archive.part"
        exit 1
    }

    # unpack next to the final folder first, so an interrupted run never leaves a half toolchain behind
    echo "=== $target: unpacking"
    tmp="$DEST/.unpack-$target"
    rm -rf "$tmp"
    mkdir -p "$tmp"
    tar -xJf "$DEST/$archive.part" -C "$tmp" --strip-components=1
    rm -f "$DEST/$archive.part"
    [ -x "$tmp/bin/$target-gcc" ] || { echo "unexpected archive layout: $tmp/bin/$target-gcc missing" >&2; exit 1; }
    echo "$stamp" >"$tmp/.installed"
    rm -rf "$dir"
    mv "$tmp" "$dir"
    echo "-> toolchains/$target: $("$dir/bin/$target-gcc" --version | head -n 1)"
done

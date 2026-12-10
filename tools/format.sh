#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-3-Clause
#
# Format all C sources outside third_party/ with the repository's .clang-format.
#
#   tools/format.sh          format in place
#   tools/format.sh --check  only report files that are not formatted (exit 1 if any)

set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)
CLANG_FORMAT=${CLANG_FORMAT:-clang-format}

command -v "$CLANG_FORMAT" >/dev/null || { echo "$CLANG_FORMAT not found (e.g. sudo apt install clang-format)" >&2; exit 1; }

mapfile -t files < <(cd "$ROOT" && find . -path ./third_party -prune -o -path ./build -prune -o -path ./output -prune -o -path ./toolchains -prune -o \
    -type f \( -name '*.c' -o -name '*.h' \) -print | sort)

cd "$ROOT"
if [ "${1:-}" = "--check" ]; then
    "$CLANG_FORMAT" --style=file --dry-run --Werror "${files[@]}"
    echo "all ${#files[@]} files formatted"
else
    "$CLANG_FORMAT" --style=file -i "${files[@]}"
    echo "formatted ${#files[@]} files ($("$CLANG_FORMAT" --version | head -n 1))"
fi

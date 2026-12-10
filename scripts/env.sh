# SPDX-License-Identifier: BSD-3-Clause
#
# Toolchain environment for this repository. Must be SOURCED (bash or zsh), from any directory:
#
#   . scripts/env.sh
#
# Sets:  ARMGCC_DIR       root of the arm-none-eabi toolchain (Cortex-M4 firmware, build.sh)
#        ARMLINUXGCC_DIR  root of the arm-none-linux-gnueabihf toolchain (Linux tools, scripts/build-linux-app.sh)
#        PATH             both bin/ folders in front (added only once, so sourcing again is harmless)
# Defaults are the toolchains/ folders created by scripts/get-toolchains.sh. To use toolchains installed
# elsewhere, export ARMGCC_DIR and/or ARMLINUXGCC_DIR before sourcing; values already set are kept.
# (build.sh and the scripts also work without this file: they use these variables, then toolchains/, then PATH.)

# Path of this file: bash exposes it in BASH_SOURCE; zsh sets $0 to the sourced file.
if [ -n "${BASH_SOURCE:-}" ]; then
    _env_self=${BASH_SOURCE[0]}
else
    _env_self=$0
fi
_env_root=$(cd "$(dirname "${_env_self}")/.." && pwd)

# Variables are always written as ${name}: zsh would read "$dir:a..." as the :a path modifier.
for _env_target in arm-none-eabi arm-none-linux-gnueabihf; do
    if [ "${_env_target}" = "arm-none-eabi" ]; then
        _env_dir=${ARMGCC_DIR:-${_env_root}/toolchains/arm-none-eabi}
    else
        _env_dir=${ARMLINUXGCC_DIR:-${_env_root}/toolchains/arm-none-linux-gnueabihf}
    fi
    if [ -x "${_env_dir}/bin/${_env_target}-gcc" ]; then
        if [ "${_env_target}" = "arm-none-eabi" ]; then
            export ARMGCC_DIR="${_env_dir}"
        else
            export ARMLINUXGCC_DIR="${_env_dir}"
        fi
        case ":${PATH}:" in
            *":${_env_dir}/bin:"*) ;;
            *) export PATH="${_env_dir}/bin:${PATH}" ;;
        esac
        echo "${_env_target}: $("${_env_dir}/bin/${_env_target}-gcc" --version | head -n 1)"
    else
        # nothing is set, so the build scripts can still fall back to PATH
        echo "env.sh: ${_env_target}-gcc not found in ${_env_dir}/bin (run scripts/get-toolchains.sh)" >&2
    fi
done

unset _env_self _env_root _env_dir _env_target

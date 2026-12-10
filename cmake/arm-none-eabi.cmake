# SPDX-License-Identifier: BSD-3-Clause
#
# CMake toolchain file: Arm GNU Toolchain (arm-none-eabi) for the i.MX 7Dual Cortex-M4F.
# The toolchain is taken from $ARMGCC_DIR/bin if ARMGCC_DIR is set, else from toolchains/arm-none-eabi
# (scripts/get-toolchains.sh) if present, otherwise from PATH.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(DEFINED ENV{ARMGCC_DIR} AND NOT "$ENV{ARMGCC_DIR}" STREQUAL "")
    set(_tc_prefix "$ENV{ARMGCC_DIR}/bin/arm-none-eabi-")
elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/../toolchains/arm-none-eabi/bin/arm-none-eabi-gcc")
    set(_tc_prefix "${CMAKE_CURRENT_LIST_DIR}/../toolchains/arm-none-eabi/bin/arm-none-eabi-")
else()
    set(_tc_prefix "arm-none-eabi-")
endif()

set(CMAKE_C_COMPILER   "${_tc_prefix}gcc")
set(CMAKE_ASM_COMPILER "${_tc_prefix}gcc")
set(CMAKE_OBJCOPY      "${_tc_prefix}objcopy" CACHE FILEPATH "objcopy")
set(CMAKE_SIZE         "${_tc_prefix}size" CACHE FILEPATH "size")

# Cross compiler: do not try to link a host executable while checking the compiler.
# (The .elf suffix is set on the target in CMakeLists.txt.)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

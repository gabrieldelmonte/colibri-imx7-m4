# SPDX-License-Identifier: BSD-3-Clause
#
# Colibri iMX7D Cortex-M4 examples. Use ./build.sh; direct use:
#   cmake -S . -B build/hello_world -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake \
#         -DEXAMPLE=hello_world -DCMAKE_BUILD_TYPE=Release
#   cmake --build build/hello_world
# Output: <example>.elf (U-Boot bootaux or Linux remoteproc) and <example>.bin (U-Boot bootaux, raw TCML image).

cmake_minimum_required(VERSION 3.20)

project(colibri_imx7_m4 LANGUAGES C ASM)

set(EXAMPLES hello_world hello_world_boot rpmsg_str_echo rpmsg_pingpong)
set(EXAMPLE "" CACHE STRING "Example to build: ${EXAMPLES}")
if(NOT EXAMPLE IN_LIST EXAMPLES)
    message(FATAL_ERROR "Set -DEXAMPLE=<name>, one of: ${EXAMPLES}")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Only the flags set below are used (CMake's defaults would add e.g. -O3 for Release).
foreach(lang C ASM)
    foreach(cfg "" _RELEASE _DEBUG _RELWITHDEBINFO _MINSIZEREL)
        set(CMAKE_${lang}_FLAGS${cfg} "")
    endforeach()
endforeach()

set(TP   ${CMAKE_SOURCE_DIR}/third_party)
set(DEV  ${CMAKE_SOURCE_DIR}/device/MCIMX7D5)
set(BRD  ${CMAKE_SOURCE_DIR}/board/colibri_imx7d)
set(EXD  ${CMAKE_SOURCE_DIR}/examples/${EXAMPLE})
set(DRV  ${TP}/mcux-sdk-core/drivers)
set(RTOS ${TP}/freertos-kernel)
set(RPL  ${TP}/rpmsg-lite/lib)

# --------------------------------------------------------------------------------------------------
# Sources
# --------------------------------------------------------------------------------------------------
set(SOURCES
    ${DEV}/gcc/startup_MCIMX7D5_cm4.S
    ${DEV}/system_MCIMX7D5_cm4.c
    ${DEV}/drivers/fsl_clock.c
    ${DRV}/common/fsl_common.c
    ${DRV}/common/fsl_common_arm.c
    ${DRV}/iuart/fsl_uart.c
    ${DRV}/rdc/fsl_rdc.c
    ${BRD}/board.c
    ${BRD}/clock_config.c
    ${BRD}/pin_mux.c
    ${CMAKE_SOURCE_DIR}/common/fsl_debug_console.c
    ${CMAKE_SOURCE_DIR}/common/assert.c
    ${CMAKE_SOURCE_DIR}/common/syscalls.c
)
set(INCLUDES
    ${EXD}
    ${BRD}
    ${CMAKE_SOURCE_DIR}/common
    ${DEV}
    ${DEV}/periph
    ${DEV}/drivers
    ${TP}/cmsis/Core/Include
    ${DRV}/common
    ${DRV}/iuart
    ${DRV}/rdc
)
set(DEFINES
    CPU_MCIMX7D5_cm4
    MCIMX7D5_cm4_SERIES
    MCUXPRESSO_SDK
    SDK_DEBUGCONSOLE=1
    __STARTUP_CLEAR_BSS
)

if(EXAMPLE MATCHES "^rpmsg_")
    # FreeRTOS kernel + rpmsg-lite (FreeRTOS environment, i.MX 8M Quad / i.MX 7Dual MU platform layer)
    list(APPEND SOURCES
        ${RTOS}/croutine.c
        ${RTOS}/event_groups.c
        ${RTOS}/list.c
        ${RTOS}/queue.c
        ${RTOS}/stream_buffer.c
        ${RTOS}/tasks.c
        ${RTOS}/timers.c
        ${RTOS}/portable/GCC/ARM_CM4F/port.c
        ${RTOS}/portable/MemMang/heap_4.c
        ${RPL}/common/llist.c
        ${RPL}/virtio/virtqueue.c
        ${RPL}/rpmsg_lite/rpmsg_lite.c
        ${RPL}/rpmsg_lite/rpmsg_ns.c
        ${RPL}/rpmsg_lite/rpmsg_queue.c
        ${RPL}/rpmsg_lite/porting/environment/rpmsg_env_freertos.c
        ${RPL}/rpmsg_lite/porting/platform/imx8mq_m4/rpmsg_platform.c
        ${DRV}/mu/fsl_mu.c
        ${BRD}/rsc_table.c
    )
    list(APPEND INCLUDES
        ${RTOS}/include
        ${RTOS}/portable/GCC/ARM_CM4F
        ${TP}/nxp-freertos-kernel/include
        ${RPL}/include
        ${RPL}/include/platform/imx8mq_m4
        ${RPL}/include/environment/freertos
        ${TP}/mcux-multicore/remoteproc
        ${DRV}/mu
    )
    list(APPEND DEFINES SDK_OS_FREE_RTOS __USE_SHMEM)
else()
    # bare-metal examples: empty resource table, so Linux remoteproc can also start them
    list(APPEND SOURCES ${TP}/mcux-multicore/remoteproc/empty_rsc_table.c)
endif()

file(GLOB EXAMPLE_SOURCES ${EXD}/*.c)
list(APPEND SOURCES ${EXAMPLE_SOURCES})

# --------------------------------------------------------------------------------------------------
# Flags (same as the MCUXpresso SDK armgcc build of these examples)
# --------------------------------------------------------------------------------------------------
set(CPU_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
set(LINKER_SCRIPT ${DEV}/gcc/MCIMX7D5_cm4_ram.ld)

add_executable(${EXAMPLE} ${SOURCES})
target_include_directories(${EXAMPLE} PRIVATE ${INCLUDES})
target_compile_definitions(${EXAMPLE} PRIVATE ${DEFINES} $<$<CONFIG:Debug>:DEBUG> $<$<CONFIG:Release>:NDEBUG>)
target_compile_options(${EXAMPLE} PRIVATE
    ${CPU_FLAGS}
    $<$<COMPILE_LANGUAGE:C>:-std=gnu99 -Wall -fno-common -ffunction-sections -fdata-sections -fno-builtin>
    $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
    $<$<CONFIG:Debug>:-O0 -g>
    $<$<CONFIG:Release>:-Os>
)
target_link_options(${EXAMPLE} PRIVATE
    ${CPU_FLAGS}
    --specs=nano.specs --specs=nosys.specs
    -Wl,--gc-sections -Wl,-static -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments
    -Wl,-Map=${EXAMPLE}.map
    -Wl,--defsym=__stack_size__=0x400
    -T ${LINKER_SCRIPT}
)
target_link_libraries(${EXAMPLE} PRIVATE -Wl,--start-group m c gcc nosys -Wl,--end-group)
# .elf suffix set here: the toolchain file's CMAKE_EXECUTABLE_SUFFIX is reset by CMake's Generic platform
set_target_properties(${EXAMPLE} PROPERTIES SUFFIX ".elf" LINK_DEPENDS ${LINKER_SCRIPT})

# .bin: raw image of TCML (vector table at offset 0) for "bootaux 0x7F8000"; the 8-byte .stacktop_and_pc
# section at M4 address 0x0 (OCRAM_S) is only needed in the .elf and would make the .bin ~512 MiB.
add_custom_command(TARGET ${EXAMPLE} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -Obinary --remove-section=.stacktop_and_pc ${EXAMPLE}.elf ${EXAMPLE}.bin
    COMMAND ${CMAKE_SIZE} ${EXAMPLE}.elf
    BYPRODUCTS ${EXAMPLE}.bin ${EXAMPLE}.map
    COMMENT "Creating ${EXAMPLE}.bin"
)

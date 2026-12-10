/*
** ###################################################################
**     Processor:           MCIMX7D5_cm4 (Colibri iMX7D, i.MX 7Dual Cortex-M4)
**     Compiler:            GNU C Compiler
**     Reference manual:    IMX7DRM, Rev. 1, 01/2018
**
**     Abstract:
**         Linker file for the GNU C Compiler: code in TCML, data in TCMU.
**         Derived from MIMX8MQ6xxxJZ_ram.ld with these i.MX7D/port-specific changes:
**         - TCML = 32 KiB @ 0x1FFF8000 (A7: 0x007F8000), TCMU = 32 KiB @ 0x20000000 (A7: 0x00800000)
**         - m_stacktop_and_pc (8 bytes) @ 0x00000000 = OCRAM_S alias: the M4 fetches its initial SP/PC
**           there at reset (no boot ROM, RM 4.2.5). Linux remoteproc loads it; U-Boot bootaux loads it and
**           then writes SP=0/PC=e_entry. Removed from the .bin (examples/_boards/evkmimx8mq/project_common.cmake).
**         - vector table at the start of TCML -> the .bin is one contiguous TCML image (vectors at offset 0),
**           loadable with "load ... 0x7F8000 x.bin; bootaux 0x7F8000".
**         - NonCacheable(.init) placed in TCMU (TCM is not cached by LMEM). The 8MQ file used DDR 0x80000000,
**           which is Linux kernel memory on this board.
**         - .bss/.heap/.stack get LMA == VMA (own PT_LOAD in TCMU), so ELF loaders (Linux remoteproc,
**           U-Boot bootaux) zero-fill them in TCMU and not after the .data load image in TCML.
**         - overflow checks are strict (<): Linux imx_rproc rejects a segment that ends exactly at the
**           end of a TCM (da + len < end).
**
**     Copyright 2016 Freescale Semiconductor, Inc.
**     Copyright 2016-2024 NXP
**     SPDX-License-Identifier: BSD-3-Clause
** ###################################################################
*/

/* Entry Point (U-Boot bootaux takes the PC from e_entry for ELF files) */
ENTRY(Reset_Handler)

HEAP_SIZE  = DEFINED(__heap_size__)  ? __heap_size__  : 0x0400;
STACK_SIZE = DEFINED(__stack_size__) ? __stack_size__ : 0x0400;

/* Specify the memory areas */
MEMORY
{
  m_stacktop_and_pc     (R)   : ORIGIN = 0x00000000, LENGTH = 0x00000008
  m_interrupts          (RX)  : ORIGIN = 0x1FFF8000, LENGTH = 0x00000240
  m_text                (RX)  : ORIGIN = 0x1FFF8240, LENGTH = 0x00007DC0
  m_data                (RW)  : ORIGIN = 0x20000000, LENGTH = 0x00008000
}

/* Define output sections */
SECTIONS
{
  /*
   * Initial SP/PC for the M4 at its address 0x0 (OCRAM_S). Not part of the .bin, convert with:
   * arm-none-eabi-objcopy -Obinary --remove-section=.stacktop_and_pc x.elf x.bin
   */
  .stacktop_and_pc :
  {
    . = ALIGN(4);
    KEEP(*(.stacktop_and_pc))
    . = ALIGN(4);
  } > m_stacktop_and_pc

/* The startup code goes first into internal RAM */
  .interrupts :
  {
    __VECTOR_TABLE = .;
    __Vectors = .;
    . = ALIGN(4);
    KEEP(*(.isr_vector))     /* Startup code */
    . = ALIGN(4);
  } > m_interrupts

  .resource_table :
  {
    . = ALIGN(8);
    KEEP(*(.resource_table)) /* Resource table */
    . = ALIGN(8);
  } > m_text

  /* The program code and other data goes into internal RAM */
  .text :
  {
    . = ALIGN(4);
    *(.text)                 /* .text sections (code) */
    *(.text*)                /* .text* sections (code) */
    *(.rodata)               /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)              /* .rodata* sections (constants, strings, etc.) */
    *(.glue_7)               /* glue arm to thumb code */
    *(.glue_7t)              /* glue thumb to arm code */
    *(.eh_frame)
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(4);
  } > m_text

  .ARM.extab :
  {
    *(.ARM.extab* .gnu.linkonce.armextab.*)
  } > m_text

  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } > m_text

 .ctors :
  {
    __CTOR_LIST__ = .;
    KEEP (*crtbegin.o(.ctors))
    KEEP (*crtbegin?.o(.ctors))
    KEEP (*(EXCLUDE_FILE(*crtend?.o *crtend.o) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    __CTOR_END__ = .;
  } > m_text

  .dtors :
  {
    __DTOR_LIST__ = .;
    KEEP (*crtbegin.o(.dtors))
    KEEP (*crtbegin?.o(.dtors))
    KEEP (*(EXCLUDE_FILE(*crtend?.o *crtend.o) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
    __DTOR_END__ = .;
  } > m_text

  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } > m_text

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } > m_text

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } > m_text

  __etext = .;    /* define a global symbol at end of code */
  __DATA_ROM = .; /* Symbol is used by startup for data initialization */

  .data : AT(__DATA_ROM)
  {
    . = ALIGN(4);
    __DATA_RAM = .;
    __data_start__ = .;      /* create a global symbol at data start */
    *(.data)                 /* .data sections */
    *(.data*)                /* .data* sections */
    KEEP(*(.jcr*))
    . = ALIGN(4);
    __data_end__ = .;        /* define a global symbol at data end */
  } > m_data

  __CACHE_REGION_START = ORIGIN(m_interrupts);
  __CACHE_REGION_SIZE  = 0;
  __NDATA_ROM = __DATA_ROM + SIZEOF(.data); /* Symbol is used by startup for ncache data initialization */

  /* Non-cacheable data: TCMU (TCM is never cached by the LMEM caches) */
  .ncache.init : AT(__NDATA_ROM)
  {
    __noncachedata_start__ = .;   /* create a global symbol at ncache data start */
    *(NonCacheable.init)
    . = ALIGN(4);
    __noncachedata_init_end__ = .;   /* create a global symbol at initialized ncache data end */
  } > m_data

  __DATA_END = __NDATA_ROM + (__noncachedata_init_end__ - __noncachedata_start__);
  text_end = ORIGIN(m_text) + LENGTH(m_text);
  ASSERT(__DATA_END < text_end, "region m_text overflowed with text and data (TCML 32 KiB)")

  /* Uninitialized data: own load segment with LMA == VMA (zero-filled in TCMU by ELF loaders) */
  .ncache (NOLOAD) : AT(ADDR(.ncache))
  {
    *(NonCacheable)
    . = ALIGN(4);
    __noncachedata_end__ = .;     /* define a global symbol at ncache data end */
  } > m_data

  .bss : AT(ADDR(.bss))
  {
    /* This is used by the startup in order to initialize the .bss section */
    . = ALIGN(4);
    __START_BSS = .;
    __bss_start__ = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
    __END_BSS = .;
  } > m_data

  .heap : AT(ADDR(.heap))
  {
    . = ALIGN(8);
    __end__ = .;
    PROVIDE(end = .);
    __HeapBase = .;
    . += HEAP_SIZE;
    __HeapLimit = .;
    __heap_limit = .; /* Add for _sbrk */
  } > m_data

  .stack : AT(ADDR(.stack))
  {
    . = ALIGN(8);
    . += STACK_SIZE;
  } > m_data

  /* Initializes stack on the end of block */
  __StackTop   = ORIGIN(m_data) + LENGTH(m_data);
  __StackLimit = __StackTop - STACK_SIZE;
  PROVIDE(__stack = __StackTop);

  .ARM.attributes 0 : { *(.ARM.attributes) }

  ASSERT(__StackLimit >= __HeapLimit, "region m_data overflowed with stack and heap (TCMU 32 KiB)")
  ASSERT((ADDR(.stack) + SIZEOF(.stack)) < (ORIGIN(m_data) + LENGTH(m_data)), "region m_data completely full: Linux imx_rproc would reject the segment")
}

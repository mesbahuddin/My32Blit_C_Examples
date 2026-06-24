/* Voxel-specific linker script — based on app.ld, .bss in RAM_D2 */

MEMORY
{
  DTCMRAM (xrw)       : ORIGIN = 0x2000A000, LENGTH = 64K
  AXI_RAM_LTDC (rw)   : ORIGIN = 0x24000000, LENGTH = 150K
  AXI_RAM_FB (rw)     : ORIGIN = 0x24025800, LENGTH = 150K
  AXI_RAM_DATA (xrw)  : ORIGIN = 0x2404B000, LENGTH = 212K
  RAM_D2 (xrw)        : ORIGIN = 0x30000000, LENGTH = 288K
  FLASH (rx)          : ORIGIN = 0x90000000, LENGTH = 32768K
  API (rw)            : ORIGIN = 0x0000f800, LENGTH = 2K
}

SECTIONS
{
  .text :
  {
    . = ALIGN(4);
    KEEP(*(.game_header))
    *(.text)
    *(.text*)
    . = ALIGN(4);
    __preinit_array_start = .;
    KEEP (*(.preinit_array))
    __preinit_array_end = .;
    . = ALIGN(4);
    __init_array_start = .;
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array))
    __init_array_end = .;
    . = ALIGN(4);
    __fini_array_start = .;
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array))
    __fini_array_end = .;
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .got : { . = ALIGN(4); _gotstart = .; *(.got*) _gotend = .; } > FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
    _etext_rodata = .;
  } >FLASH

  .ARM.extab   : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >AXI_RAM_DATA AT> FLASH

  _flash_end = LOADADDR(.data) + SIZEOF(.data);

  /* Voxel: .bss too large for AXI_RAM_DATA, put in RAM_D2 */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM_D2

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM_D2

  .dtcm_data (NOLOAD):
  {
    . = ALIGN(4);
    _dtcm_start = .;
    *(.dtcm_data)
    *(.dtcm_data*)
    . = ALIGN(4);
    _dtcm_end = .;
  } >DTCMRAM

  .fb (NOLOAD):
  {
    . = ALIGN(4);
    __fb_start = .;
    . = . + (320 * 240 * 2);
    __fb_end = .;
  } >AXI_RAM_FB

  .api (NOLOAD):
  {
    . = ALIGN(4);
    __api_start = .;
    KEEP(*(.api))
    __api_end = .;
  } >API
}

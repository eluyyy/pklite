ENTRY(_start)

PHDRS
{
  text PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
}

SECTIONS
{
  . = 0x40080000;

  .text : {
    __image_start = .;
    *(.text.boot)
    *(.text*)
  } :text

  .vectors : ALIGN(2048) {
    *(.vectors)
  } :text

  .rodata : ALIGN(16) {
    *(.rodata*)
    __rodata_end = .;
  } :text

  . = ALIGN(4096);
  .data : {
    __data_start = .;
    *(.data*)
    __data_end = .;
    __image_end = .;
  } :data

  . = ALIGN(4096);
  __bss_start = .;
  .bss : {
    *(.bss*)
    *(COMMON)
  } :data
  . = ALIGN(4096);
  __bss_end = .;

  . = ALIGN(4096);
  __stack_bottom = .;
  . = . + 0x8000;
  __stack_top = .;
}

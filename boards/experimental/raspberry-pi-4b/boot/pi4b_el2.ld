/* Pi 4B EL2 stub. Firmware loads kernel8.img at 0x80000. RX and RW stay in separate segments. */
ENTRY(_start)

PHDRS
{
  text PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
}

SECTIONS
{
  . = 0x80000;

  .text : {
    *(.text.boot)
    *(.text*)
  } :text

  .rodata : ALIGN(16) {
    *(.rodata*)
  } :text

  . = ALIGN(64);
  .data : {
    *(.data*)
  } :data

  .bss (NOLOAD) : ALIGN(16) {
    __bss_start = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(16);
    __bss_end = .;
  } :data

  /DISCARD/ : {
    *(.comment*)
    *(.eh_frame*)
    *(.note*)
    *(.ARM.attributes*)
  }
}

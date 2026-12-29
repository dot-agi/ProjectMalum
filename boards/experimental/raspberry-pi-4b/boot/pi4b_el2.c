/* SPDX-License-Identifier: MIT */
/* Pi 4B EL2 bring-up. Prints on the mini UART, checks the core, then stops.
 *
 * BLOCKED: Cortex-A72 has no 16 KiB granule and no LSE atomics. macOS 27.2.1 vma2
 * needs both. This stub does not enter that kernel. A later change that does
 * must also keep Device memory at 0xfc000000 out of the DRAM map; the Pi 5
 * stage-1 tables map 0-16 GiB as DRAM and would treat Pi 4 peripherals as RAM. */

#include <stdint.h>

#define AUX_ENABLES  ((volatile uint32_t *)0xfe215004ULL)
#define MU_IO        ((volatile uint32_t *)0xfe215040ULL)
#define MU_LSR       ((volatile uint32_t *)0xfe215054ULL)
#define MU_CNTL      ((volatile uint32_t *)0xfe215060ULL)

static void uart_init(void) {
    *AUX_ENABLES |= 1u;
    *MU_CNTL = 3u;
}

static void uart_putc(char c) {
    for (uint32_t i = 0; i < 100000u && (*MU_LSR & (1u << 5)) == 0u; ++i) {
        __asm__ volatile("yield");
    }
    *MU_IO = (uint32_t)(unsigned char)c;
}

static void uart_puts(const char *s) {
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}

static void uart_hex(uint64_t v) {
    static const char h[] = "0123456789abcdef";
    uart_puts("0x");
    for (int i = 60; i >= 0; i -= 4) uart_putc(h[(v >> i) & 0xf]);
}

static uint64_t read_mmfr0(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(v));
    return v;
}

static uint64_t read_isar0(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(v));
    return v;
}

static uint64_t read_midr(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, midr_el1" : "=r"(v));
    return v;
}

void pi4b_el2_main(void) {
    uart_init();
    uart_puts("[MALUM-PI4B] EL2 stub at 0x80000\n");
    uart_puts("[MALUM-PI4B] MIDR_EL1 ");
    uart_hex(read_midr());
    uart_puts("\n");

    const uint64_t mmfr0 = read_mmfr0();
    const uint64_t isar0 = read_isar0();
    uart_puts("[MALUM-PI4B] ID_AA64MMFR0_EL1 ");
    uart_hex(mmfr0);
    uart_puts("\n");
    uart_puts("[MALUM-PI4B] ID_AA64ISAR0_EL1 ");
    uart_hex(isar0);
    uart_puts("\n");

    const int tgran16 = ((mmfr0 >> 20) & 0xfu) != 0u;
    const int lse = ((isar0 >> 20) & 0xfu) >= 2u;
    if (!tgran16) uart_puts("[MALUM-PI4B] BLOCKED: no 16 KiB granule (Cortex-A72)\n");
    if (!lse) uart_puts("[MALUM-PI4B] BLOCKED: no LSE atomics (ARMv8.0)\n");
    uart_puts("[MALUM-PI4B] BLOCKED: vma2 needs 16 KiB pages, LSE and ARMv8.2; Apple IPSW is not packed here\n");
    uart_puts("[MALUM-PI4B] halt\n");
    for (;;) __asm__ volatile("wfe");
}

// SPDX-License-Identifier: MIT
#include "uart_mini_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {
namespace {

MmioRegion g_aux;
MmioRegion g_mu;
bool g_ready = false;

} // namespace

bool mini_uart_ready() noexcept {
    if (g_ready) return true;
    if (!g_aux.map(platform::kAuxPhys, 0x8u) || !g_mu.map(platform::kMiniUartPhys, 0x40u)) return false;
    /* Firmware leaves the mini UART enabled when enable_uart=1. Do not reprogram baud here. */
    g_ready = (g_aux.rd32(0x04u) & 1u) != 0u;
    return g_ready;
}

void mini_uart_puts(const char *s) noexcept {
    if (!s || !mini_uart_ready()) return;
    for (; *s; ++s) {
        if (!platform::wait_us_until(10000u, 10u, [] { return (g_mu.rd32(0x14u) & (1u << 5)) != 0u; })) return;
        g_mu.wr32(0x00u, static_cast<uint32_t>(static_cast<unsigned char>(*s)));
    }
}

} // namespace malum::bcm2711

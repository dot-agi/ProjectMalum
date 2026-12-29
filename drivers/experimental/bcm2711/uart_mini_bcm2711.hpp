// SPDX-License-Identifier: MIT
#pragma once
/* Mini UART (AUX UART1) on GPIO 14/15, the header console when enable_uart=1. */

namespace malum::bcm2711 {

bool mini_uart_ready() noexcept;
void mini_uart_puts(const char *s) noexcept;

} // namespace malum::bcm2711

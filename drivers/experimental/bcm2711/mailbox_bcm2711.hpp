// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::bcm2711 {

bool mailbox_init() noexcept;
bool mailbox_board_revision(uint32_t *revision) noexcept;
bool mailbox_arm_clock_hz(uint32_t *hz) noexcept;
bool mailbox_temperature_millic(uint32_t *millic) noexcept;
/* Firmware framebuffer the Pi already programmed. Returns false if the mailbox has none. */
bool mailbox_framebuffer(uint32_t *width, uint32_t *height, uint32_t *pitch, uint32_t *bus_addr) noexcept;

} // namespace malum::bcm2711

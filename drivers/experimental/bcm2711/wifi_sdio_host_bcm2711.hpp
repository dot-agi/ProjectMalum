// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::bcm2711 {

/* Probe the Arasan SDHCI that the Pi 4B uses for CYW43455. Firmware download is not done here.
 * BLOCKED: Pi 4B Wi-Fi also needs WL_ON on the expander GPIO and the SDIO protocol on this host. */
bool wifi_sdio_host_present(uint32_t *caps) noexcept;

} // namespace malum::bcm2711

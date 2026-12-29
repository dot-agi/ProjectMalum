// SPDX-License-Identifier: MIT
#include "wifi_sdio_host_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {

bool wifi_sdio_host_present(uint32_t *caps) noexcept {
    MmioRegion host;
    if (!caps || !host.map(platform::kSdioWifiPhys, 0x100u)) return false;
    *caps = host.rd32(0x40u); /* SDHCI Capabilities */
    return *caps != 0u && *caps != 0xffffffffu;
}

} // namespace malum::bcm2711

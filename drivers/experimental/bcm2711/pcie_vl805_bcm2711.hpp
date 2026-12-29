// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::bcm2711 {

struct Vl805Probe {
    uint32_t rc_status;
    uint16_t vendor;
    uint16_t device;
    bool link_up;
};

/* Read the BCM2711 PCIe link and the VL805 USB controller firmware already enumerated.
 * BLOCKED: a full xHCI host needs BAR programming, MSI and DMA, untested without a Pi 4B. */
bool vl805_probe(Vl805Probe *out) noexcept;

} // namespace malum::bcm2711

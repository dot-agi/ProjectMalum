// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::bcm2711 {

struct GenetProbe {
    uint32_t sys_rev;
    uint16_t phy_id1;
    uint16_t phy_id2;
};

/* Read GENET revision and PHY ID 1 at MDIO address 1 (Pi 4B device tree). No packet I/O yet. */
bool genet_probe(GenetProbe *out) noexcept;

} // namespace malum::bcm2711

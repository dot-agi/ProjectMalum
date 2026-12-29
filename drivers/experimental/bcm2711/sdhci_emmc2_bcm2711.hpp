// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::bcm2711 {

struct SdIdentity {
    uint32_t rca;
    uint32_t blocks;
    uint32_t cid[4];
    bool sdhc;
};

/* Reset EMMC2, identify the card, leave it ready for later block reads.
 * Does not register an IOKit disk: APFS root needs the rest of the SDHCI data path, untested on hardware. */
bool sdhci_identify(SdIdentity *out) noexcept;
bool sdhci_read_block(uint32_t lba, void *buf512) noexcept;

} // namespace malum::bcm2711

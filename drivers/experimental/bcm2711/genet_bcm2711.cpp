// SPDX-License-Identifier: MIT
/* GENET v5 at 0xfd580000. MDIO block is genet_mdio@e14 in bcm2711.dtsi. */

#include "genet_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {
namespace {

constexpr uint32_t kMdioCmd = 0x00u; /* relative to mdio@e14 */
constexpr uint32_t kStartBusy = 1u << 29;
constexpr uint32_t kRead = 2u << 26;
constexpr uint32_t kFail = 1u << 28;

MmioRegion g;

bool mdio_read(uint8_t phy, uint8_t reg, uint16_t *value) noexcept {
    const uint32_t cmd = kStartBusy | kRead | (static_cast<uint32_t>(phy) << 21) | (static_cast<uint32_t>(reg) << 16);
    g.wr32(0xe14u + kMdioCmd, cmd);
    if (!platform::wait_us_until(10000u, 5u, [] { return (g.rd32(0xe14u + kMdioCmd) & kStartBusy) == 0u; }))
        return false;
    const uint32_t done = g.rd32(0xe14u + kMdioCmd);
    if ((done & kFail) != 0u) return false;
    *value = static_cast<uint16_t>(done & 0xffffu);
    return true;
}

} // namespace

bool genet_probe(GenetProbe *out) noexcept {
    if (!out || !g.map(platform::kGenetPhys, 0x10000u)) return false;
    out->sys_rev = g.rd32(0x00u);
    out->phy_id1 = 0;
    out->phy_id2 = 0;
    if (!mdio_read(1u, 2u, &out->phy_id1) || !mdio_read(1u, 3u, &out->phy_id2)) return false;
    return out->sys_rev != 0u && out->sys_rev != 0xffffffffu;
}

} // namespace malum::bcm2711

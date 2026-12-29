// SPDX-License-Identifier: MIT
/* pcie@7d500000 in bcm2711.dtsi. MISC_PCIE_STATUS is at RC + 0x4068, same STB block as later chips.
 * Config cycles use EXT_CFG_INDEX 0x9000 / DATA 0x8000 (Linux pcie-brcmstb.c). */

#include "pcie_vl805_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {
namespace {

constexpr uint32_t kMiscStatus = 0x4068u;
constexpr uint32_t kExtIndex = 0x9000u;
constexpr uint32_t kExtData = 0x8000u;
constexpr uint32_t kLinkUp = 1u << 4; /* PCIE_MISC_PCIE_STATUS_PCIE_PHYLINKUP */

MmioRegion g_rc;

uint32_t cfg_rd32(uint8_t bus, uint8_t dev, uint8_t fn, uint16_t off) noexcept {
    const uint32_t index = (static_cast<uint32_t>(bus) << 20) | (static_cast<uint32_t>(dev) << 15) |
                           (static_cast<uint32_t>(fn) << 12) | (off & 0xffcu);
    g_rc.wr32(kExtIndex, index);
    return g_rc.rd32(kExtData);
}

} // namespace

bool vl805_probe(Vl805Probe *out) noexcept {
    if (!out || !g_rc.map(platform::kPcieRcPhys, 0x9310u)) return false;
    out->rc_status = g_rc.rd32(kMiscStatus);
    out->link_up = (out->rc_status & kLinkUp) != 0u;
    out->vendor = 0xffffu;
    out->device = 0xffffu;
    if (!out->link_up) return false;
    /* Firmware places VL805 at 01:00.0 on Pi 4B. */
    const uint32_t id = cfg_rd32(1u, 0u, 0u, 0u);
    out->vendor = static_cast<uint16_t>(id & 0xffffu);
    out->device = static_cast<uint16_t>(id >> 16);
    return out->vendor == 0x1106u; /* VIA */
}

} // namespace malum::bcm2711

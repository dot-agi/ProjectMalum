// SPDX-License-Identifier: MIT
#include "mailbox_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {
namespace {

constexpr uint32_t kRead = 0x00u;
constexpr uint32_t kStatus = 0x18u;
constexpr uint32_t kWrite = 0x20u;
constexpr uint32_t kFull = 0x80000000u;
constexpr uint32_t kEmpty = 0x40000000u;
constexpr uint32_t kChanProp = 8u;
constexpr uint64_t kDmaPhys = 0x06000000ULL; /* same low-RAM slot the Pi 5 packer reserves */

MmioRegion g_reg;
MmioRegion g_dma;
bool g_ready = false;

bool transact(uint32_t *words, uint32_t count) noexcept {
    if (!g_ready || !words || count < 3u || count > 64u) return false;
    auto *slot = reinterpret_cast<volatile uint32_t *>(g_dma.raw());
    for (uint32_t i = 0; i < count; ++i) slot[i] = words[i];
    platform::dsb_sy();
    const uint32_t bus = static_cast<uint32_t>(platform::phys_to_vc_bus(kDmaPhys));
    if (bus == 0u) return false;
    if (!platform::wait_us_until(100000u, 10u, [] { return (g_reg.rd32(kStatus) & kFull) == 0u; })) return false;
    g_reg.wr32(kWrite, bus | kChanProp);
    if (!platform::wait_us_until(200000u, 10u, [] { return (g_reg.rd32(kStatus) & kEmpty) == 0u; })) return false;
    const uint32_t reply = g_reg.rd32(kRead);
    if ((reply & 0xfu) != kChanProp) return false;
    platform::dsb_sy();
    for (uint32_t i = 0; i < count; ++i) words[i] = slot[i];
    return (words[1] & 0x80000000u) != 0u;
}

bool tag_u32(uint32_t tag, uint32_t *out) noexcept {
    uint32_t req[8] = {32u, 0u, tag, 4u, 0u, 0u, 0u, 0u};
    if (!transact(req, 8u) || req[2] != tag || (req[4] & 0x7fffffffu) < 4u) return false;
    *out = req[5];
    return true;
}

} // namespace

bool mailbox_init() noexcept {
    if (g_ready) return true;
    if (!g_reg.map(platform::kMailboxPhys, 0x40u) || !g_dma.map(kDmaPhys, 0x1000u)) return false;
    g_ready = true;
    return true;
}

bool mailbox_board_revision(uint32_t *revision) noexcept {
    return revision && tag_u32(0x00010002u, revision);
}

bool mailbox_arm_clock_hz(uint32_t *hz) noexcept {
    uint32_t req[8] = {32u, 0u, 0x00030002u, 8u, 4u, 3u, 0u, 0u}; /* clock id 3 = ARM */
    if (!hz || !transact(req, 8u) || req[2] != 0x00030002u) return false;
    *hz = req[6];
    return true;
}

bool mailbox_temperature_millic(uint32_t *millic) noexcept {
    uint32_t req[8] = {32u, 0u, 0x00030006u, 8u, 4u, 0u, 0u, 0u};
    if (!millic || !transact(req, 8u) || req[2] != 0x00030006u) return false;
    *millic = req[6];
    return true;
}

bool mailbox_framebuffer(uint32_t *width, uint32_t *height, uint32_t *pitch, uint32_t *bus_addr) noexcept {
    uint32_t size[8] = {32u, 0u, 0x00040003u, 8u, 0u, 0u, 0u, 0u};
    uint32_t pitch_req[8] = {32u, 0u, 0x00040008u, 4u, 0u, 0u, 0u, 0u};
    uint32_t addr[8] = {32u, 0u, 0x00040001u, 8u, 0u, 0u, 0u, 0u};
    if (!width || !height || !pitch || !bus_addr) return false;
    if (!transact(size, 8u) || !transact(pitch_req, 8u) || !transact(addr, 8u)) return false;
    *width = size[5];
    *height = size[6];
    *pitch = pitch_req[5];
    *bus_addr = addr[5];
    return *width != 0u && *height != 0u && *bus_addr != 0u;
}

} // namespace malum::bcm2711

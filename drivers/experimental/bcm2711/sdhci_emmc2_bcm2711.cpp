// SPDX-License-Identifier: MIT
/* BCM2711 EMMC2 (mmc@7e340000) is SDHCI. Register map: SD Host Controller Simplified Spec 3.00. */

#include "sdhci_emmc2_bcm2711.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::bcm2711 {
namespace {

constexpr uint32_t kArg = 0x08u;
constexpr uint32_t kCmdTm = 0x0cu;
constexpr uint32_t kResp0 = 0x10u;
constexpr uint32_t kData = 0x20u;
constexpr uint32_t kState = 0x24u;
constexpr uint32_t kIrq = 0x30u;
constexpr uint32_t kIrqEn = 0x34u;
constexpr uint32_t kCmdInhibit = 1u;
constexpr uint32_t kDatInhibit = 2u;
constexpr uint32_t kCmdDone = 1u;
constexpr uint32_t kReadDone = 1u << 5;

MmioRegion g;
bool g_ready = false;
SdIdentity g_id{};

uint8_t rd8(uint32_t off) noexcept {
    return g.raw()[off];
}
void wr8(uint32_t off, uint8_t val) noexcept {
    g.raw()[off] = val;
    platform::dsb_sy();
}

bool wait_idle(uint32_t mask) noexcept {
    return platform::wait_us_until(200000u, 10u, [mask] { return (g.rd32(kState) & mask) == 0u; });
}

bool send_cmd(uint32_t index, uint32_t arg, uint32_t flags, uint32_t *resp) noexcept {
    if (!wait_idle(kCmdInhibit | ((flags & 0x20u) ? kDatInhibit : 0u))) return false;
    g.wr32(kIrq, 0xffffffffu);
    g.wr32(kArg, arg);
    g.wr32(kCmdTm, (index << 24) | flags);
    if (!platform::wait_us_until(200000u, 10u, [] { return (g.rd32(kIrq) & kCmdDone) != 0u; })) return false;
    if (resp) *resp = g.rd32(kResp0);
    return (g.rd32(kIrq) & 0x8000u) == 0u;
}

} // namespace

bool sdhci_identify(SdIdentity *out) noexcept {
    if (!out || !g.map(platform::kEmmc2Phys, 0x100u)) return false;
    g.wr32(kIrqEn, 0u);
    wr8(0x2fu, 1u); /* software reset for all */
    if (!platform::wait_us_until(100000u, 10u, [] { return (rd8(0x2fu) & 1u) == 0u; })) return false;
    g.wr16(0x2cu, 0x0e01u); /* ~400 kHz identify clock, internal clock enable */
    if (!platform::wait_us_until(100000u, 10u, [] { return (g.rd16(0x2cu) & 2u) != 0u; })) return false;
    g.wr16(0x2cu, static_cast<uint16_t>(g.rd16(0x2cu) | 4u));
    wr8(0x29u, 0x0fu); /* SD bus power, 3.3 V */
    kpi_IODelay(2000u);

    uint32_t resp = 0;
    if (!send_cmd(0u, 0u, 0u, nullptr)) return false;
    const bool cmd8 = send_cmd(8u, 0x1aau, 0x1au, &resp) && ((resp & 0xfffu) == 0x1aau);
    uint32_t ocr = 0;
    bool ready = false;
    for (uint32_t i = 0; i < 1000u; ++i) {
        if (!send_cmd(55u, 0u, 0x1au, &resp)) return false;
        if (!send_cmd(41u, 0x40ff8000u, 0x02u, &ocr)) return false;
        if ((ocr & 0x80000000u) != 0u) {
            ready = true;
            break;
        }
        kpi_IODelay(1000u);
    }
    if (!ready) return false;
    if (!send_cmd(2u, 0u, 0x09u, nullptr)) return false;
    out->cid[0] = g.rd32(kResp0);
    out->cid[1] = g.rd32(0x14u);
    out->cid[2] = g.rd32(0x18u);
    out->cid[3] = g.rd32(0x1cu);
    if (!send_cmd(3u, 0u, 0x1au, &resp)) return false;
    out->rca = resp >> 16;
    if (!send_cmd(9u, out->rca << 16, 0x09u, nullptr)) return false;
    out->sdhc = ((ocr & 0x40000000u) != 0u) || cmd8;
    /* BLOCKED: C_SIZE decode and IOBlockStorageDevice registration need a Pi 4B. */
    out->blocks = 0u;
    g_id = *out;
    g_ready = out->rca != 0u;
    return g_ready;
}

bool sdhci_read_block(uint32_t lba, void *buf512) noexcept {
    if (!g_ready || !buf512) return false;
    if (!send_cmd(7u, g_id.rca << 16, 0x1bu, nullptr)) return false;
    g.wr32(0x04u, 512u | (1u << 16));
    const uint32_t addr = g_id.sdhc ? lba : lba * 512u;
    if (!send_cmd(17u, addr, 0x3au, nullptr)) return false;
    if (!platform::wait_us_until(500000u, 10u, [] { return (g.rd32(kIrq) & kReadDone) != 0u; })) return false;
    auto *dst = static_cast<uint32_t *>(buf512);
    for (uint32_t i = 0; i < 128u; ++i) dst[i] = g.rd32(kData);
    return true;
}

} // namespace malum::bcm2711

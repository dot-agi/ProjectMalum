// SPDX-License-Identifier: MIT
#pragma once
/* Cortex-A72 features that macOS 27.2.1 (vma2, 16 KiB pages, ARMv8.1 LSE) needs.
 *
 * ARM Cortex-A72 TRM (DDI 100095), ID_AA64MMFR0_EL1: TGran16 returns 0, "16KB granule is not supported".
 * ID_AA64ISAR0_EL1.Atomic is 0 on this ARMv8.0 core, so CAS/LDADD/SWP are undefined.
 * The translator in core/kernel/malum_xlate.py targets ARMv8.2-A (Cortex-A76) and does not rewrite those. */

#include <stdint.h>

namespace malum::bcm2711 {

inline constexpr uint32_t kTGran16Shift = 20u;
inline constexpr uint32_t kAtomicShift = 20u;

constexpr bool tgran16_supported(uint64_t mmfr0) noexcept {
    return ((mmfr0 >> kTGran16Shift) & 0xfu) != 0u;
}

constexpr bool lse_supported(uint64_t isar0) noexcept {
    return ((isar0 >> kAtomicShift) & 0xfu) >= 2u;
}

/* Firmware new-style revision: bit 23 set, type in bits 4..11, processor in bits 12..15.
 * Raspberry Pi firmware wiki: type 0x11 is Pi 4 Model B, processor 3 is BCM2711. */
constexpr bool is_pi4b_revision(uint32_t revision) noexcept {
    return (revision & (1u << 23)) != 0u && ((revision >> 12) & 15u) == 3u && ((revision >> 4) & 255u) == 0x11u;
}

constexpr uint32_t revision_ram_mib(uint32_t revision) noexcept {
    const uint32_t code = (revision >> 20) & 7u;
    return (code <= 7u) ? (256u << code) : 0u;
}

} // namespace malum::bcm2711

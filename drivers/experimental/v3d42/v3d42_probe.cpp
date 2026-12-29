// SPDX-License-Identifier: MIT
#include "v3d42_probe.hpp"

#include "malum_platform.hpp"
#include "vma2_kpi.hpp"

namespace malum::v3d42 {

bool probe(Ident *out) noexcept {
    MmioRegion hub;
    MmioRegion core;
    if (!out || !hub.map(platform::kV3dHubPhys, 0x40u) || !core.map(platform::kV3dCore0Phys, 0x40u)) return false;
    out->hub_ident0 = hub.rd32(0x00u);
    out->hub_ident1 = hub.rd32(0x04u);
    out->core_ident0 = core.rd32(0x00u);
    return is_v3d42(*out);
}

bool is_v3d42(const Ident &id) noexcept {
    /* Hub IDENT0 magic is "V3D" in the low 24 bits on V3D 4.x (Mesa v3d_debug). */
    return (id.hub_ident0 & 0x00ffffffu) == 0x00443356u;
}

} // namespace malum::v3d42

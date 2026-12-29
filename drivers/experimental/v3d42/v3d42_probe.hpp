// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

namespace malum::v3d42 {

struct Ident {
    uint32_t hub_ident0;
    uint32_t hub_ident1;
    uint32_t core_ident0;
};

/* Read V3D 4.2 identification. Metal in this tree is V3D 7.1 only.
 * BLOCKED: VideoCore VI packets, ISA and MMU are not the v3d71 driver. */
bool probe(Ident *out) noexcept;
bool is_v3d42(const Ident &id) noexcept;

} // namespace malum::v3d42

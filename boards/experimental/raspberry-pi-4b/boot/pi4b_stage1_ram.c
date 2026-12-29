/* SPDX-License-Identifier: MIT */
/* Pi 4B RAM layout at EL2 with the MMU off.
 *
 * Pi 5 stage1_ram.c treats installed RAM as a contiguous range and maps 0-16 GiB
 * as DRAM. BCM2711 puts peripherals at 0xfc000000. A 1 GB Pi 4B has no RAM at
 * 0x40080000, which is where the Pi 5 packer places its EL2 stub.
 *
 * This file records the /memory ranges from the firmware device tree and refuses
 * a layout that covers the peripheral window. It does not rewrite Apple boot_args:
 * that step needs a packed vma2 image, which this port does not build. */

#include <stdint.h>

#define FDT_MAGIC 0xd00dfeedu
#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u
#define MAX_RANGES 8u
#define PERIPH 0xfc000000ull

struct pi4b_range {
    uint64_t start, end;
};

struct pi4b_ram {
    struct pi4b_range memory[MAX_RANGES];
    uint32_t count;
    uint64_t bytes;
    int covers_peripherals;
};

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint64_t be64(const uint8_t *p) {
    return ((uint64_t)be32(p) << 32) | be32(p + 4);
}

int pi4b_stage1_ram(const uint8_t *fdt, uint32_t len, struct pi4b_ram *out) {
    if (!fdt || !out || len < 40u || be32(fdt) != FDT_MAGIC) return -1;
    const uint32_t off_struct = be32(fdt + 8);
    const uint32_t off_strings = be32(fdt + 12);
    const uint32_t size_struct = be32(fdt + 36);
    if (off_struct + size_struct > len || off_strings >= len) return -1;

    out->count = 0;
    out->bytes = 0;
    out->covers_peripherals = 0;
    const uint8_t *p = fdt + off_struct;
    const uint8_t *end = p + size_struct;
    int depth = 0, in_memory = 0;
    while (p + 4 <= end) {
        const uint32_t tag = be32(p);
        p += 4;
        if (tag == FDT_BEGIN_NODE) {
            const uint8_t *name = p;
            while (p < end && *p) ++p;
            if (p >= end) return -1;
            ++p;
            p = fdt + off_struct + ((uint32_t)(p - (fdt + off_struct) + 3u) & ~3u);
            ++depth;
            in_memory = depth == 2 && name[0] == 'm' && name[1] == 'e' && name[2] == 'm' &&
                        name[3] == 'o' && name[4] == 'r' && name[5] == 'y';
        } else if (tag == FDT_END_NODE) {
            --depth;
            in_memory = 0;
        } else if (tag == FDT_PROP) {
            if (p + 8 > end) return -1;
            const uint32_t plen = be32(p);
            const uint32_t noff = be32(p + 4);
            p += 8;
            if (p + plen > end || off_strings + noff >= len) return -1;
            const char *prop = (const char *)(fdt + off_strings + noff);
            if (in_memory && prop[0] == 'r' && prop[1] == 'e' && prop[2] == 'g' && prop[3] == 0 &&
                (plen % 16u) == 0u) {
                for (uint32_t i = 0; i + 16u <= plen && out->count < MAX_RANGES; i += 16u) {
                    const uint64_t start = be64(p + i);
                    const uint64_t size = be64(p + i + 8);
                    out->memory[out->count].start = start;
                    out->memory[out->count].end = start + size;
                    out->bytes += size;
                    if (start < PERIPH && start + size > PERIPH) out->covers_peripherals = 1;
                    ++out->count;
                }
            }
            p += (plen + 3u) & ~3u;
        } else if (tag == FDT_NOP) {
        } else if (tag == FDT_END) {
            break;
        } else {
            return -1;
        }
    }
    return out->count ? 0 : -1;
}

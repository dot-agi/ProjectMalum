// SPDX-License-Identifier: MIT
/* Raspberry Pi 4B entry. build_malum_kext.py still looks up the Pi 5 hook names. */

#include "bcm2711_cpu.hpp"
#include "genet_bcm2711.hpp"
#include "mailbox_bcm2711.hpp"
#include "malum_platform.hpp"
#include "pcie_vl805_bcm2711.hpp"
#include "sdhci_emmc2_bcm2711.hpp"
#include "trap_census.hpp"
#include "uart_mini_bcm2711.hpp"
#include "v3d42_probe.hpp"
#include "vma2_kpi.hpp"
#include "wifi_sdio_host_bcm2711.hpp"

__attribute__((used, section(".data.malum_trap_abi"))) constinit malum::trap_census::Abi malum_trap_census_abi = [] {
    malum::trap_census::Abi abi{};
    abi.magic = malum::trap_census::kAbiMagic;
    return abi;
}();

static uint64_t read_mmfr0() noexcept {
    uint64_t value = 0;
    __asm__ volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(value));
    return value;
}

static uint64_t read_isar0() noexcept {
    uint64_t value = 0;
    __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(value));
    return value;
}

extern "C" int malum_pi5_before_find_bsd_root(char *name, unsigned int name_size, uint32_t *device,
                                              uint32_t *flags) {
    using namespace malum;
    klog("[MALUM-PI4B] Raspberry Pi 4B bring-up (BCM2711 / VideoCore VI)\n");
    const uint64_t mmfr0 = read_mmfr0();
    const uint64_t isar0 = read_isar0();
    if (!bcm2711::tgran16_supported(mmfr0)) {
        klog("[MALUM-PI4B] BLOCKED: Cortex-A72 reports no 16 KiB granule (ID_AA64MMFR0_EL1=%llx)\n",
             static_cast<unsigned long long>(mmfr0));
    }
    if (!bcm2711::lse_supported(isar0)) {
        klog("[MALUM-PI4B] BLOCKED: this core has no LSE atomics (ID_AA64ISAR0_EL1=%llx)\n",
             static_cast<unsigned long long>(isar0));
    }
    bcm2711::mini_uart_puts("[MALUM-PI4B] mini UART console\r\n");

    if (bcm2711::mailbox_init()) {
        uint32_t rev = 0, hz = 0, temp = 0, w = 0, h = 0, pitch = 0, fb = 0;
        if (bcm2711::mailbox_board_revision(&rev)) {
            klog("[MALUM-PI4B] board revision %x pi4b=%d ram=%u MiB\n", rev, bcm2711::is_pi4b_revision(rev) ? 1 : 0,
                 bcm2711::revision_ram_mib(rev));
        }
        if (bcm2711::mailbox_arm_clock_hz(&hz)) klog("[MALUM-PI4B] ARM clock %u Hz\n", hz);
        if (bcm2711::mailbox_temperature_millic(&temp)) klog("[MALUM-PI4B] temperature %u mC\n", temp);
        if (bcm2711::mailbox_framebuffer(&w, &h, &pitch, &fb))
            klog("[MALUM-PI4B] firmware framebuffer %ux%u pitch %u bus %x\n", w, h, pitch, fb);
        else
            klog("[MALUM-PI4B] firmware framebuffer not reported\n");
    } else {
        klog("[MALUM-PI4B] mailbox map failed\n");
    }

    bcm2711::SdIdentity sd{};
    if (bcm2711::sdhci_identify(&sd))
        klog("[MALUM-PI4B] EMMC2 card RCA %x SDHC %d\n", sd.rca, sd.sdhc ? 1 : 0);
    else
        klog("[MALUM-PI4B] EMMC2 identify failed (needs a Pi 4B and a card)\n");

    bcm2711::GenetProbe eth{};
    if (bcm2711::genet_probe(&eth))
        klog("[MALUM-PI4B] GENET rev %x PHY %x:%x\n", eth.sys_rev, eth.phy_id1, eth.phy_id2);
    else
        klog("[MALUM-PI4B] GENET probe failed\n");

    bcm2711::Vl805Probe usb{};
    if (bcm2711::vl805_probe(&usb))
        klog("[MALUM-PI4B] VL805 %x:%x link status %x\n", usb.vendor, usb.device, usb.rc_status);
    else
        klog("[MALUM-PI4B] VL805 not seen (PCIe status %x)\n", usb.rc_status);

    uint32_t wifi_caps = 0;
    if (bcm2711::wifi_sdio_host_present(&wifi_caps))
        klog("[MALUM-PI4B] Wi-Fi SDHCI caps %x\n", wifi_caps);
    else
        klog("[MALUM-PI4B] Wi-Fi SDHCI not mapped\n");

    v3d42::Ident gpu{};
    if (v3d42::probe(&gpu))
        klog("[MALUM-PI4B] V3D hub ident %x core %x (Metal is V3D 7.1 only)\n", gpu.hub_ident0, gpu.core_ident0);
    else
        klog("[MALUM-PI4B] V3D 4.2 ident not recognised\n");

    klog("[MALUM-PI4B] BLOCKED: no APFS disk, USB HID, Ethernet frames, Wi-Fi join, HDMI KMS or Metal\n");
    return kpi_IOFindBSDRoot(name, name_size, device, flags);
}

extern "C" int malum_hv_vmm_present_hook(void *oid, void *, int, void *request) {
    uint32_t set = 0u;
    (void)kpi_PE_get_default("vmm-present", &set, sizeof(set));
    int present = set != 0u;
    return kpi_sysctl_handle_int(oid, &present, 0, request);
}

extern "C" void malum_halt_hook(uint32_t) {}

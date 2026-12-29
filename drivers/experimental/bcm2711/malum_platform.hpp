// SPDX-License-Identifier: MIT
#pragma once
/* BCM2711 (Raspberry Pi 4B) device addresses. Bus addresses 0x7Ennnnnn / 0x7Dnnnnnn are the
 * ARM physical addresses Linux's bcm2711.dtsi and bcm283x.dtsi publish:
 *   peripherals 0x7e000000 -> 0xfe000000, 0x7c000000 -> 0xfc000000, ARM-local 0x40000000 -> 0xff800000.
 * Sources: raspberrypi/linux rpi-6.6.y bcm2711.dtsi, bcm283x.dtsi, bcm2711-rpi-4-b.dts. */

#include "platform_helpers.hpp"

namespace malum::platform {

inline constexpr phys_addr_t kPeriphBase = 0xfe000000ULL;
inline constexpr phys_addr_t kExtPeriphBase = 0xfc000000ULL;
inline constexpr phys_addr_t kArmLocalBase = 0xff800000ULL;

inline constexpr phys_addr_t kMailboxPhys = 0xfe00b880ULL;     /* mailbox@7e00b880 */
inline constexpr phys_addr_t kSystemTimerPhys = 0xfe003000ULL; /* timer@7e003000 */
inline constexpr phys_addr_t kGpioPhys = 0xfe200000ULL;
inline constexpr phys_addr_t kUart0Phys = 0xfe201000ULL; /* PL011, Bluetooth on Pi 4B */
inline constexpr phys_addr_t kMiniUartPhys = 0xfe215040ULL; /* AUX UART1, GPIO 14/15 console */
inline constexpr phys_addr_t kAuxPhys = 0xfe215000ULL;
inline constexpr phys_addr_t kSdioWifiPhys = 0xfe300000ULL; /* Arasan, Wi-Fi SDIO on Pi 4B */
inline constexpr phys_addr_t kEmmc2Phys = 0xfe340000ULL;    /* SD card */
inline constexpr phys_addr_t kUsbDwc2Phys = 0xfe980000ULL;
inline constexpr phys_addr_t kV3dHubPhys = 0xfec00000ULL;
inline constexpr phys_addr_t kV3dCore0Phys = 0xfec04000ULL;
inline constexpr phys_addr_t kPcieRcPhys = 0xfd500000ULL;
inline constexpr phys_addr_t kPcieWindowPhys = 0xf8000000ULL; /* outbound window, 64 MiB */
inline constexpr phys_addr_t kGenetPhys = 0xfd580000ULL;
inline constexpr phys_addr_t kGicdPhys = 0xff841000ULL;
inline constexpr phys_addr_t kGiccPhys = 0xff842000ULL;
inline constexpr phys_addr_t kHvsPhys = 0xfe400000ULL;
inline constexpr phys_addr_t kHdmi0Phys = 0xfef00700ULL;

/* VideoCore sees the first 1 GiB of RAM through the 0xc0000000 alias. */
inline constexpr dma_addr_t kVcRamAlias = 0xc0000000ULL;
inline constexpr uint64_t kDma32Limit = 0x40000000ULL; /* GENET and PCIe: first 1 GiB */

inline constexpr dma_addr_t phys_to_vc_bus(phys_addr_t phys) noexcept {
    return (phys < kDma32Limit) ? (phys | kVcRamAlias) : 0;
}

inline constexpr dma_addr_t phys_to_dma(phys_addr_t phys) noexcept {
    return phys; /* GENET and VL805 use ARM physical addresses below 1 GiB */
}

} // namespace malum::platform

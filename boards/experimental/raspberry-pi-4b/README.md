# Raspberry Pi 4B

Experimental. `docs/BOARDS.md` keeps a board here until something of ours has run on the real hardware.

The Pi 5 port is unchanged. This board is built only with:

```bash
python3 core/kext/build_malum_kext.py --board raspberry-pi-4b --experimental --compile-only --synthetic-kpi
```

## What is different from the Pi 5

| | Pi 5 | Pi 4B |
|---|---|---|
| SoC / CPU | BCM2712, Cortex-A76 | BCM2711, Cortex-A72 |
| GPU | VideoCore VII, V3D 7.1 | VideoCore VI, V3D 4.2 |
| I/O | RP1 | On-SoC GENET, VL805 USB, GPIO |
| Kernel file | `kernel_2712.img` | `kernel8.img` |
| Firmware | EEPROM | `start4.elf` + `fixup4.dat` on the boot partition |
| Console | RP1 UART0 | mini UART on GPIO 14/15 |
| Peripherals | `0x10_0000_0000` | `0xfe000000` / `0xfc000000` |
| RAM | 4/8/16 GB, no MMIO in the first 4 GB | 1/2/4/8 GB, peripherals at `0xfc000000` |

## What still blocks a real macOS boot

1. **16 KiB pages.** Cortex-A72 `ID_AA64MMFR0_EL1.TGran16` is 0 (ARM TRM). macOS 27.2.1 `vma2` uses 16 KiB pages. The EL2 stub refuses to enter the kernel on that core.
2. **LSE atomics.** Cortex-A72 is ARMv8.0. The translated kernel and Apple userspace use CAS/LDADD. There is no A72 LSE emulator yet.
3. **ARMv8.2 target.** `malum_xlate.py` lowers Apple code to ARMv8.2-A, which is the Pi 5 core.
4. **Root disk.** EMMC2 can identify a card; it does not publish an `IOBlockStorageDevice`.
5. **USB, Ethernet, Wi-Fi.** Probe only.
6. **Display and GPU.** Firmware framebuffer query only. HDMI KMS and Metal are V3D 7.1 / BCM2712.
7. **No Pi 4B** was attached to this port, and packing a real kernel still needs the user's own IPSW from Apple.

The installer accepts `--board raspberry-pi-4b --experimental` and writes the Pi 4B firmware settings. It will not claim that the card boots.

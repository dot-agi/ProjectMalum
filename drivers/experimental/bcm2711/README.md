# BCM2711

Experimental drivers and addresses for the Raspberry Pi 4B. Nothing here has run on that board.

| File | What it does |
|---|---|
| `malum_platform.hpp` | ARM physical addresses from Linux `bcm2711.dtsi` |
| `bcm2711_cpu.hpp` | Board revision, 16 KiB granule and LSE checks |
| `mailbox_bcm2711.cpp` | VideoCore property mailbox at `0xfe00b880` |
| `uart_mini_bcm2711.cpp` | Header mini UART |
| `sdhci_emmc2_bcm2711.cpp` | SD card identify and one-block read; no IOKit disk |
| `genet_bcm2711.cpp` | GENET revision and PHY ID |
| `pcie_vl805_bcm2711.cpp` | PCIe link and VL805 ID |
| `wifi_sdio_host_bcm2711.cpp` | Arasan SDHCI used by the on-board radio |

The Metal stack in `drivers/v3d71/` does not apply. See `drivers/experimental/v3d42/`.

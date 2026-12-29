# V3D 4.2

VideoCore VI on BCM2711. `v3d42_probe.cpp` reads the hub and core identification registers at `0xfec00000` and `0xfec04000`.

Metal in this tree is `drivers/v3d71/` (VideoCore VII, V3D 7.1). The command ISA, MMU and tile layout of V3D 4.2 are different, so this driver does not draw.

BLOCKED: a Metal back end for V3D 4.2 needs a Pi 4B and a separate GPU port.

"""Host checks for the Pi 4B CPU and board-revision helpers."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPU = ROOT / "drivers/experimental/bcm2711/bcm2711_cpu.hpp"
PLATFORM = ROOT / "drivers/experimental/bcm2711/malum_platform.hpp"


class CpuTest(unittest.TestCase):
    def test_header_constants(self):
        text = CPU.read_text(encoding="utf-8")
        self.assertIn("TGran16", text)
        self.assertIn("0x11", text)
        plat = PLATFORM.read_text(encoding="utf-8")
        self.assertIn("0xfe00b880", plat)
        self.assertIn("0xfe340000", plat)
        self.assertIn("0xfd580000", plat)
        self.assertIn("0xfec00000", plat)
        self.assertNotIn("0x10_0000_0000", plat)

    def test_host_compile(self):
        src = r"""
#include "bcm2711_cpu.hpp"
#include <stdio.h>
int main() {
    using namespace malum::bcm2711;
    if (tgran16_supported(0)) return 1;
    if (!tgran16_supported(1ull << 20)) return 2;
    if (lse_supported(0)) return 3;
    if (!lse_supported(2ull << 20)) return 4;
    /* type 0x11, BCM2711, 4 GB: revision 0xc03111 */
    if (!is_pi4b_revision(0xc03111u)) return 5;
    if (is_pi4b_revision(0xc04170u)) return 6; /* Pi 5 type */
    if (revision_ram_mib(0xc03111u) != 4096u) return 7;
    return 0;
}
"""
        with tempfile.TemporaryDirectory() as work:
            cpp = Path(work) / "cpu.cpp"
            exe = Path(work) / "cpu"
            cpp.write_text(src)
            subprocess.run(
                ["clang++", "-std=c++20", f"-I{CPU.parent}", str(cpp), "-o", str(exe)],
                check=True,
            )
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()

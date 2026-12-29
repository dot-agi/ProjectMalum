"""Pi 4B packer and installer: firmware pins, halt stub, and the macOS install refusal."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "boards/experimental/raspberry-pi-4b/boot/pi4b_pack.py"
INSTALL = ROOT / "boards/experimental/raspberry-pi-4b/installer/pi4b_install.py"
FIRMWARE = ROOT / "boards/experimental/raspberry-pi-4b/installer/pi4b_firmware.py"


class PackTest(unittest.TestCase):
    def test_rejects_apple_kernelcache(self):
        result = subprocess.run(
            [sys.executable, str(PACK), "--kc", "vma2.img"],
            capture_output=True,
            text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("BLOCKED", result.stderr + result.stdout)

    def test_builds_halt_stub(self):
        with tempfile.TemporaryDirectory() as work:
            out = Path(work) / "kernel8.img"
            result = subprocess.run(
                [sys.executable, str(PACK), "--out", str(out), "--work", str(Path(work) / "obj")],
                capture_output=True,
                text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr + result.stdout)
            blob = out.read_bytes()
            self.assertGreater(len(blob), 64)
            self.assertLess(len(blob), 0x10000)
            self.assertIn(b"MALUM-PI4B", blob)
            self.assertIn(b"BLOCKED", blob)

    def test_installer_refuses_disk(self):
        result = subprocess.run(
            [sys.executable, str(INSTALL), "--experimental", "--disk", "disk9"],
            capture_output=True,
            text=True,
        )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("BLOCKED", result.stderr + result.stdout)

    def test_firmware_pins(self):
        text = FIRMWARE.read_text(encoding="utf-8")
        self.assertIn("start4.elf", text)
        self.assertIn("fixup4.dat", text)
        self.assertIn("bcm2711-rpi-4-b.dtb", text)
        self.assertIn("65b6a5a78b5b8e9e9f1832ade0bb8749bca72c98", text)


if __name__ == "__main__":
    unittest.main()

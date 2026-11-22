"""Deprecated FAT writer. Use build-wsl.sh with a validated Raspberry Pi OS image.

The former implementation used incomplete FAT32 handling and a placeholder root
PARTUUID. It is intentionally disabled so it cannot overwrite a valid image.
"""
from pathlib import Path
import sys


def main() -> int:
    builder = Path(__file__).with_name("build-wsl.sh")
    print("This legacy builder is disabled because its FAT writer can corrupt the boot partition.")
    print(f"Use: sudo bash {builder} /path/to/validated-raspios-arm64.img")
    print("The safe builder preserves the base Pi firmware and validates a candidate before replacing output.")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())


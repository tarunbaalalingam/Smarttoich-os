# Installation and bring-up

SmartTouch OS is under development for Raspberry Pi 4 Model B (1 GB RAM), HDMI televisions, USB-HID infrared touch frames, and external SSD boot.

## Build a validated bring-up image

Use a real Raspberry Pi OS 64-bit base image. Do not use the previously supplied `SmartTouch-OS-v1.0.0.img`; it is missing Pi 4 boot firmware and has an invalid root PARTUUID.

```bash
python3 tools/validate-image.py image/raspios-trixie-arm64-lite.img
sudo bash ./build-wsl.sh ./image/raspios-trixie-arm64-lite.img
python3 tools/validate-image.py image/SmartTouch-OS-v1.0.0.img
```

The script requires Linux or WSL2 with root privileges, loop-device partition scanning, and mount support. It keeps the original base image untouched, preserves its boot files and partition table, stages the Python app, and validates a temporary candidate before moving it to the output path. It does not create a default password, configure phone pairing, or enable remote file access.

This is a bootable-base bring-up step, not the final SmartTouch desktop image. It does not yet start the kiosk app or prove external SSD compatibility. Validate on the Pi before classroom use.

## Current prototype

The Python app provides a basic whiteboard canvas. PDF rendering, secure SmartTransfer, cloud phone connection, lesson organization, accessibility, user management, backup/recovery, and the remaining requested modules are not implemented. See [the feature and image audit](audits/image-v1.0.0.md).


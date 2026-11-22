# Image artifacts

The supplied `SmartTouch-OS-v1.0.0.img` is an audit artifact, not a supported flash image. See [the audit report](../docs/audits/image-v1.0.0.md) and run `python tools/validate-image.py <image>` before flashing any build.

Do not distribute an image as a release until the Raspberry Pi 4 firmware/kernel files are present, `cmdline.txt` resolves to the root partition, and a hardware boot check succeeds.


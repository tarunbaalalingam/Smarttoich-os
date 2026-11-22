# Raspberry Pi OS image build

This path starts with the official Raspberry Pi OS Lite stages and appends a pinned custom stage. It compiles the Qt desktop for ARM64 inside the target root filesystem, installs QML and Wayland runtime packages, and starts SmartTouch Desktop in a dedicated Wayland session on tty1.

## Build host and output

Use a native ARM64 Debian 13 (Trixie) Linux build host with root, loop-device, and mount support. The repository workflow uses a GitHub-hosted ARM64 runner. It builds the image, runs the repository structural validator against the decompressed image, and uploads the compressed image and checksum as a private Actions artifact.

The build suppresses pi-gen's intermediate Stage 2 image export and emits only the final custom-stage image. The workflow runs on pushes to feature/stage-* and can also be started manually. Artifacts are named by commit and retained for 14 days. They are not public releases.

## Kiosk account and security

The image creates a locked-password smarttouch account for local kiosk autologin. The stage removes the account from sudo and disables SSH. This is a development image for controlled physical access: anyone at the display can operate the classroom interface. It does not implement OS account administration, remote recovery, or touchscreen calibration. Do not use it with sensitive data until OS account provisioning and classroom access controls are completed.

## Device requirements still to validate

The generated image is a structural build artifact, not a hardware acceptance result. Test boot from the intended USB SSD, the target HDMI TV, the exact IR frame and coordinate mapping on a Raspberry Pi 4 Model B with 1 GB RAM. Record cold boot, memory, video/audio codecs, and power-loss recovery before classroom release.

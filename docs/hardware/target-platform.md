# Target hardware and compatibility

## Primary target

- Raspberry Pi 4 Model B, 1 GB RAM, BCM2711 / ARM Cortex-A72.
- External USB SSD used as the primary system and data drive.
- HDMI-connected LED television, initially targeting a stable 1920x1080 display mode.
- USB infrared touch frame.
- USB keyboard or recovery input for setup and maintenance.

## OS and architecture decision

Start from Raspberry Pi OS Lite, not the full desktop image, and add only the required session and application dependencies. The 1 GB target favours a lean userspace and lazy application startup.

The Pi 4 supports 64-bit ARM. The choice between a 32-bit image (lower memory overhead) and a 64-bit image (broader modern package and library compatibility) remains a measured decision. Build application code without unnecessary architecture-specific assumptions, then compare both images on the board before locking the release target.

Use the supported Wayland/labwc path. Do not make X11 a dependency. Confirm the selected image, kernel, compositor, Qt version, package versions and firmware revision in a hardware test record.

## SSD, boot and data

- Confirm the Pi EEPROM bootloader supports the selected USB SSD and that the enclosure is stable across cold boots.
- Use a reliable Pi 4 power supply and verify SSD current draw under load; avoid marginal power or unpowered hubs.
- Separate operating system and user data so recovery or re-imaging cannot silently remove lessons.
- Before packaging, document partition sizes and filesystem choices based on the minimum SSD size.
- Test boot after a clean shutdown, unexpected power removal and one automatic restart.
- Define the backup target separately. The system SSD alone is not a backup.

## HDMI and graphics

- Use 1080p as the first acceptance mode; add other resolutions after the UI scales cleanly.
- Test safe startup when the TV is disconnected, slow to wake, or reports a different EDID.
- Verify touch coordinate mapping after display rotation and mode changes.
- The Pi 4 has dual micro-HDMI outputs, but simultaneous multi-display workflows are not part of the first milestone. Measure GPU memory and compositor behaviour before enabling them.

## USB IR touch compatibility

IR frames may present as a USB HID mouse, a single-touch device, or a multi-touch device. Record the exact make/model, firmware, USB identifiers, reported input events, maximum contacts and coordinate range.

Use the Linux kernel input stack and libinput when the frame is HID-compatible. Verify:
- tap, drag, long press and edge accuracy across the full display;
- contact mapping after rotation and reconnect;
- palm/large-contact behaviour if reported;
- whether the frame needs a vendor utility or calibration tool;
- operation with no keyboard or mouse attached.

Do not promise multi-touch until the exact frame reports the required contacts through the kernel input stack. The Linux multi-touch protocol defines the event model used by drivers and user-space clients.

## Provisional acceptance record

For each test board, record the Pi board revision, OS image checksum, kernel, firmware, SSD/enclosure, TV model, touch frame identifiers, resolution, boot time, idle memory and the heaviest supported lesson workflow. The first board trial must establish real memory and thermal limits before release targets are fixed.

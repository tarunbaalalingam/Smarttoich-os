# Decision 0001: initial platform stack

- Status: accepted for the first launcher milestone; OS bitness remains open.
- Date: 2026-11-22.

## Decision

Use Raspberry Pi OS Lite as the base, Wayland with labwc for the display session, and native Qt 6/C++ with QML for the touch-oriented shell and apps. Use CMake/Ninja for builds, SQLite for structured local metadata, systemd for service lifecycle and D-Bus for narrow local APIs.

## Reasons

- Raspberry Pi OS provides the platform-specific kernel, firmware and board support.
- Lite avoids carrying a full general-purpose desktop when the product supplies its own shell.
- Wayland/labwc is the supported modern Raspberry Pi OS session path.
- Qt provides native graphics and touch-oriented UI without embedding a full web browser in every app.
- Local SQLite plus ordinary files supports offline operation and portable lesson backups.

## Constraints and open questions

- The 1 GB target may require 32-bit userspace. Compare 32-bit and 64-bit builds on the actual Pi before fixing the supported image.
- Qt/QML and video decoder memory use must be measured on the target.
- IR frame behaviour depends on the exact hardware and its Linux input events.
- A/B updates, full-disk encryption, remote sync and cloud-assisted features are not part of the first implementation.

## Revisit when

- the selected IR touch frame lacks supported HID/input behaviour;
- the 1 GB memory target cannot meet responsiveness goals;
- Qt runtime footprint prevents a stable classroom session;
- Raspberry Pi OS changes its supported display/session stack.

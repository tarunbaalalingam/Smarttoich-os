# Verification strategy

This is the planned verification approach; hardware-dependent checks cannot be replaced by a desktop build. No release image should be considered supported until the Pi hardware checks pass.

## Build checks

- Configure and compile the desktop shell on a clean Debian-based build host.
- Build on the target ARM board before each hardware milestone.
- Keep warnings visible and review compiler output; do not mask errors in CI.
- Later CI should build the application and run unit/integration checks on supported branches.

## Unit and component checks

When the corresponding components are implemented, cover:
- module manifest parsing and invalid entries;
- settings schema migration and atomic writes;
- SQLite record validation and local search;
- lesson bundle import/export, checksums and unsafe archive paths;
- accessibility labels, keyboard focus and scaling behaviour.

## Integration checks

- Boot to the desktop shell after a cold start and after reboot.
- Launch and close an app repeatedly without memory growth or stale lock files.
- Save and reopen a board while offline.
- Import/export a user-selected PDF and media file.
- Confirm network loss does not block local lesson work.
- Verify user and administrator actions are separated.

## Hardware checks

On each supported board:
- HDMI at the target resolution; disconnect/reconnect and TV sleep/wake.
- Touch accuracy in all corners and after rotation; drag, long press, reconnect and multitouch only when supported by the frame.
- USB SSD cold boot, restart, filesystem check and safe shutdown.
- Video and audio playback with and without hardware acceleration.
- Wi-Fi/Ethernet loss and restoration, including offline classroom operation.
- Measure idle and peak RAM, boot time, temperature and sustained responsiveness.

## Reliability and recovery checks

- Interrupt power during a test data write and verify database/filesystem recovery.
- Back up and restore a lesson bundle.
- For a future update system, test signature rejection, failed update rollback and data preservation.
- Keep release records with hardware models, image checksum, OS/kernel/Qt versions and results.

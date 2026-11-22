# Security model

## Scope and assumptions

SmartTouch OS is a shared classroom device. A student may have short physical access; a teacher or administrator configures the system. USB media and local-network peers are not trusted automatically. The Pi may be disconnected from the internet for long periods.

The first milestone is a desktop launcher. This document sets boundaries for later system services; it is not a claim that all controls are implemented.

## Identity and privileges

- Desktop applications run as the signed-in classroom user, never as root.
- Use system accounts and PAM for authentication; do not invent or store password hashes in app settings.
- Separate teacher/administrator actions from normal classroom actions.
- Privileged operations are narrow typed methods with authorization checks. Never expose an arbitrary command or file-write endpoint over D-Bus.
- Isolate long-running services with systemd hardening appropriate to their function, while preserving required Wayland and D-Bus access.

## Data handling

- Keep lessons and metadata on the device by default.
- Require an explicit user action before sharing content with another device, exporting it, or syncing it to a service.
- Do not silently record audio, video, screens, or interaction history.
- Store secrets in an OS credential store when a future feature requires them; never place secrets in the Git repository, logs, exports, or crash reports.
- Make delete, export, and backup behaviours clear. A backup must not silently include credentials.

## Files and removable media

- Treat imported PDFs, media and archives as untrusted.
- Validate file type and size; reject path traversal and archive symlinks that escape the chosen destination.
- Do not auto-run files from USB.
- Limit app file access to user-approved files and the app data directory.
- Use atomic writes and checksums for exported lesson bundles.

## Network

- Do not expose a listener by default.
- Network sharing requires explicit pairing, visible device identity and user approval for each share.
- Use encrypted authenticated transport for remote transfer; do not rely on local Wi-Fi as a trust boundary.
- Offline operation must not be weakened when optional network features are disabled.

## Updates and recovery

- The release process must authenticate image and update artifacts.
- Do not install a final OS image until rollback, backup and restore procedures have been validated on hardware.
- Keep recovery independent from user lesson data.
- Publish checksums and a software bill of materials with each release.

## Privacy boundaries for named features

- Lesson Memory is a local index over user-selected content, not passive monitoring.
- Continuity shares only an explicit handoff bundle.
- Originality Lab records provenance and revision notes; it must not present an automated plagiarism or authorship score as definitive.
- Explain Mode must disclose when it uses remote services; core explanatory content remains available offline.

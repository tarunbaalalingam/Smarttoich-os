# SmartTouch OS system architecture

## Goals

SmartTouch OS is a classroom desktop for a Raspberry Pi 4 Model B with 1 GB RAM. It must start predictably, work offline for local lesson tasks, support touch input, and keep privileged operations out of application code.

The first delivery is a bootable desktop foundation. The repository does not yet contain a distributable image, update system, or finished classroom applications.

## System layers

1. **Boot and base OS** — Raspberry Pi OS Lite, selected for the Pi firmware, kernel, and device support. Use a lean userspace. Pin supported packages and document the tested image.
2. **Display session** — Wayland with labwc. Start the session through systemd and launch the SmartTouch Desktop shell as the session home.
3. **Desktop shell** — Native Qt 6/C++ host with QML touch views. The shell provides app discovery, launch, status and basic system navigation. It must not bundle a web browser runtime.
4. **Applications** — Independent processes started on demand. Apps use versioned local APIs and should not require one another to start.
5. **Core service** — Planned user-session service for module discovery, settings, lesson metadata and lightweight events. Keep it a single service rather than one daemon per app.
6. **System adapters** — Narrow D-Bus/systemd interfaces for display, network, storage and user actions. These run with only the privileges they need.

## Process and API boundaries

- The shell and classroom applications run as the signed-in, unprivileged classroom user.
- The Core service owns application-neutral metadata and exposes documented D-Bus methods or local IPC.
- Only the system adapter may request privileged operations. It validates every action and does not expose a generic shell command API.
- Applications exchange file references and typed records, not direct access to each other's databases.
- App manifests declare an id, label, entry point, required capabilities and supported API version. Unknown capabilities fail closed.
- Heavy apps are launched only when requested and should release memory when closed.

The initial desktop launcher uses a static, resource-embedded module catalog. It does not yet start external modules or call privileged system APIs.

## Data and offline behaviour

- Store settings, lesson indexes, source notes and small structured records in a versioned SQLite database under the user's data directory.
- Store boards, PDFs, media and exports as normal files with stable IDs and human-readable names where appropriate.
- Use atomic write/rename for saved documents and journaled database updates.
- Keep local functions usable without a network connection. Network-dependent features must show a clear unavailable state and queue or defer sync rather than block the desktop.
- Treat cloud sync and classroom discovery as optional adapters. Do not make the core data model depend on a vendor cloud service.
- Provide export/import formats so lesson data can be backed up or moved without a running service.

## Startup and recovery

Initial startup sequence:

1. Firmware boots the selected Raspberry Pi OS image from SSD.
2. systemd starts the graphical seat and labwc session.
3. labwc launches the SmartTouch Desktop shell.
4. The shell reads the embedded catalog and shows available modules.
5. The shell may start the Core service on demand or as a single user-session service.
6. The user starts one classroom application at a time.

The first implementation does not install or update the operating system. Before image packaging, define boot partitions, recovery behaviour, signed update policy and data-backup/restore behaviour. A failed update must not erase the lesson data partition.

## Resource strategy

The 1 GB board is the limiting target. Use a lean base image, limit simultaneously active apps, avoid background indexing of media, bound caches, and measure real idle and workload memory on hardware. Treat any numeric budgets as provisional until measured on the Pi.

Hardware video decode, GPU composition and multi-display behaviour must be verified on the selected OS image. Multi-View initially means arranging content panes in one workspace; it does not promise independent output streams on both HDMI ports.

## Security boundaries

- No credentials, personal data, or device-specific secrets in Git.
- No application runs as root.
- No network listener by default.
- Validate imports and file types, and restrict file access to user-approved paths.
- System actions use fixed, allowlisted D-Bus methods with authorization checks.
- Updates and image artifacts must be authenticated before release.
- See [security model](../security/security-model.md).

## Initial milestone

The initial milestone is a Qt launcher with a clearly labelled catalog, reproducible build instructions and architecture documents. Board drawing, persistent settings, PDF editing, network sharing, multi-user management and final image creation are later milestones.

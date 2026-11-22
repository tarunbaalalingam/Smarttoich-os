# SmartTouch OS

A modular, offline-first Linux desktop for classroom touch displays, initially targeting Raspberry Pi 4 Model B (1 GB RAM), HDMI televisions, USB infrared touch frames, and SSD storage.

## Project status

The private repository contains the Qt 6/C++ SmartTouch Desktop and classroom modules, an ARM64 Raspberry Pi OS image pipeline, and staged feature branches. A private CI artifact is available for successful image builds. There is no release image, and the build has not been boot-tested on the target Raspberry Pi hardware.

The current image pipeline builds a bring-up image with a locked-password kiosk account and SSH disabled. It is not suitable for sensitive classroom deployment until OS account provisioning, classroom access controls, recovery, and hardware acceptance are complete.

## Implemented modules

- SmartTouch Desktop, Board, LessonSpace, Lesson Memory, Continuity, Multi-View, Explain Mode, PDF Studio, SmartTransfer, and Media Centre.
- Settings Centre, First-Boot Wizard, accessibility preferences, local profile management, Originality Lab, and encrypted application-data backup/recovery.
- Classroom Bridge with optional synchronization through a provider-neutral HTTPS relay. The Pi and phone must be configured with a hosted relay URL and a device token; local work remains available offline.

See the [feature guides](docs/features/classroom-bridge.md) for current behaviours and limits.

## Platform direction

- Raspberry Pi OS Lite (Debian Trixie) with a Wayland/labwc session.
- Native Qt 6 and C++ for the desktop and applications; QML for touch-first views.
- systemd for boot and session integration.
- Offline-first app data and explicit optional cloud synchronization.
- A 64-bit ARM image is built in a private ARM64 GitHub Actions runner. Memory and performance still require measurement on a Pi 4 with 1 GB RAM.

## Build the desktop shell

Install a C++ compiler, CMake, Ninja, Qt 6 base and declarative development packages, and the Qt Quick Controls QML runtime modules. Then run:

\`\`\`sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/desktop/smarttouch-desktop
\`\`\`

See [docs/development/build.md](docs/development/build.md) for package and target notes.

## Architecture and project plan

- [System architecture](docs/architecture/system-overview.md)
- [Application map](docs/architecture/application-map.md)
- [Target hardware](docs/hardware/target-platform.md)
- [Security model](docs/security/security-model.md)
- [Development guide](docs/development/build.md)
- [Testing strategy](docs/development/testing-strategy.md)
- [Platform decision record](docs/decisions/0001-platform-stack.md)
- [Pi image pipeline](os/pi-gen/README.md)

## Development principles

- Keep the OS modular; do not run every application at once.
- Prefer local storage and offline operation.
- Run applications as an unprivileged kiosk user.
- Do not store credentials or private configuration in the repository.
- Validate display, touch, media, memory, and recovery on the actual Raspberry Pi before release.
- Do not flash a release image until hardware and recovery are validated.

## Supplied image audit

The supplied SmartTouch-OS-v1.0.0.img was inspected and is not ready to flash: its FAT partition lacks the Raspberry Pi 4 kernel and firmware, and its cmdline.txt contains a placeholder root PARTUUID. See the [audit report](docs/audits/image-v1.0.0.md) and run the read-only [image validator](tools/validate-image.py) before using a build. The image is not the basis for the current generated artifact.

## Python prototype

The user-provided Python whiteboard and safe bring-up scripts are preserved under [prototype/](prototype/README.md) for migration and comparison. The primary OS direction is the Qt 6/C++ desktop; the prototype is not a release image or a second production desktop.

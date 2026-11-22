# SmartTouch OS

A modular, offline-first Linux desktop for classroom touch displays, initially targeting Raspberry Pi 4 Model B (1 GB RAM), HDMI televisions, USB infrared touch frames, and SSD storage.

## Project status

This repository contains the first implementation foundation: the system architecture, engineering guidance, and a touch-first desktop launcher. The launcher is a starting point; the listed applications are not yet implemented. The project does not include a final OS image.

## Target experience

SmartTouch OS is intended to provide a dependable classroom workspace with a local-first lesson flow, accessible touch controls, and modular applications. Core classroom work should remain usable without internet access. Optional network features must never be required for local content.

## Platform direction

- Raspberry Pi OS Lite as the Debian-based starting point, with a Wayland/labwc session.
- Native Qt 6 and C++ for the desktop shell and applications.
- QML for touch-oriented views.
- SQLite for local metadata and settings; content remains in ordinary files.
- systemd and D-Bus for session and narrowly scoped system services.

The exact 32-bit versus 64-bit image choice remains a hardware acceptance decision. The 1 GB target favours a lean userspace, lazy app startup, and measured memory use.

## Build the desktop shell

Install a C++ compiler, CMake, Ninja, Qt 6 base and declarative development packages, and the Qt Quick Controls QML runtime modules. Then run:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/desktop/smarttouch-desktop
```

See [docs/development/build.md](docs/development/build.md) for package and target notes.

## Architecture and project plan

- [System architecture](docs/architecture/system-overview.md)
- [Application map](docs/architecture/application-map.md)
- [Target hardware](docs/hardware/target-platform.md)
- [Security model](docs/security/security-model.md)
- [Development guide](docs/development/build.md)
- [Testing strategy](docs/development/testing-strategy.md)
- [Platform decision record](docs/decisions/0001-platform-stack.md)

## Development principles

- Keep the OS modular; do not run every application at once.
- Prefer local storage and offline operation.
- Run applications as an unprivileged user.
- Do not store credentials or private configuration in the repository.
- Validate display, touch, media, memory, and recovery on the actual Raspberry Pi before release.
- Build incrementally; do not produce the final OS image until the hardware and update path are validated.

## Supplied image audit

The supplied `SmartTouch-OS-v1.0.0.img` was inspected and is not ready to flash: its FAT partition lacks the Raspberry Pi 4 kernel and firmware, and its `cmdline.txt` contains a placeholder root PARTUUID. See the [audit report](docs/audits/image-v1.0.0.md) and run the read-only [image validator](tools/validate-image.py) before using a build. No final image is published from this artifact.

## Python prototype

The user-provided Python whiteboard and safe bring-up scripts are preserved under [`prototype/`](prototype/README.md) for migration and comparison. The primary OS direction remains the Qt 6/C++ desktop described above; the prototype is not a release image or a second production desktop.

# Development build guide

## Current build target

The repository currently builds a minimal Qt 6 desktop launcher. It is not yet an OS image and the application catalog contains planned modules that do not launch.

## Dependencies

Install a C++ compiler, CMake, Ninja, Qt 6 Core/Gui/Qml/Quick development packages and Qt Quick Controls QML runtime modules. On Debian-family distributions, package names vary slightly by release; verify them against the selected Raspberry Pi OS release. Build on a current Debian-based host or directly on a Raspberry Pi.

The intended runtime is Qt 6 on Wayland/labwc. Do not add a browser-engine runtime to the desktop shell.

## Configure and build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/desktop/smarttouch-desktop
```

For a debug build, omit `-DCMAKE_BUILD_TYPE=Release`. Build artifacts stay under `build/` and are ignored by Git.

## Target hardware

The first target is Raspberry Pi 4 Model B with 1 GB RAM. Before adding dependencies, measure their idle and peak memory on the target. Validate the session in both a clean graphical boot and after unplug/reconnect of the HDMI display and USB touch frame.

## Build and packaging rules

- Use CMake targets and declared Qt modules; avoid global include paths and machine-specific paths.
- Keep device paths and credentials out of source.
- Add systemd units and package metadata only when the service is implemented and its privilege boundary is reviewed.
- Do not produce a flashable image or automatic updater in the first milestone.
- Record the compiler, Qt and OS versions used for each target release.

# SmartTouch Desktop

This is the initial Qt Quick home screen. It loads an embedded module catalog and clearly marks unfinished modules as planned. The desktop entry is not yet a full Wayland session, module process manager, settings app, or system image.

Build from the repository root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/desktop/smarttouch-desktop
```

The first hardware milestone is to launch this window in the selected Raspberry Pi OS Wayland/labwc session and measure memory use at 1080p with the actual USB IR frame attached.

# SmartTouch Desktop

The Qt Quick desktop shell embeds the module catalog and opens the classroom apps in one touch-oriented window. Local classroom work remains available offline. Classroom Bridge can optionally sync lesson notes and the latest handoff with a provider-neutral HTTPS relay configured from its own screen.

The implementation includes Board, LessonSpace, Lesson Memory, Continuity, Multi-View, Explain Mode, PDF Studio, SmartTransfer, Media Centre, Settings Centre, First-Boot Wizard, Accessibility, Security and User Management, Originality Lab, and encrypted application-data backup/recovery. See the feature guides in ../../docs/features for their current scope and limits.

Build from the repository root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/apps/desktop/smarttouch-desktop
```

The Pi image pipeline is documented in ../../os/pi-gen/README.md. It produces a structural build artifact; boot, touch calibration, video playback, memory use, and power-loss recovery still require acceptance testing on the actual Raspberry Pi 4 Model B with 1 GB RAM.

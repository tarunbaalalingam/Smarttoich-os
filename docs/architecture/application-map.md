# Application map

All entries below are planned modules in one modular desktop. The repo currently implements only a minimal desktop launcher; other entries are product scope, not working features.

| Module | Responsibility | Initial boundary |
|---|---|---|
| SmartTouch Desktop | Home screen, app launch, status, navigation | Implement first; no privileged settings operations |
| SmartTouch Board | Touch-first canvas, shapes, ink, save/export | Local files; independent of network |
| SmartTouch LessonSpace | Group lesson materials into workspaces | Uses file references and shared lesson metadata |
| SmartTouch Lesson Memory | Index and search saved lesson material | Local index; no silent capture |
| SmartTouch Continuity System | Save/restore a lesson handoff | Portable bundle first; sync is optional |
| SmartTouch Classroom Bridge | Share materials with classroom devices | Explicit pairing and local network adapter |
| SmartTouch Multi-View | Arrange lesson panes in one workspace | Single-display composition first; test dual HDMI separately |
| SmartTouch Explain Mode | Present guided explanations and annotations | Offline content and templates; no local LLM assumption |
| SmartTouch PDF Studio | View, annotate and export PDFs | Keep large-document memory bounded |
| SmartTouch SmartTransfer | Import/export through USB or local transfer | User-selected files and explicit destinations |
| SmartTouch Media Centre | Browse and play local media | Hardware decode where available; graceful fallback |
| SmartTouch Settings Centre | Display, network, input, sound, storage | Calls narrow system APIs, never shells out arbitrary commands |
| First-Boot Wizard | Initial user, display, storage and network setup | Runs once; supports skip/offline |
| Accessibility System | Contrast, scale, keyboard access, optional speech | Shared tokens and controls used across apps |
| Security and User Management | Users, authorization, updates and recovery | Polkit/system adapters; no app-level root |
| SmartTouch Originality Lab | Source notes and revision history | Local provenance; not a plagiarism verdict |

## Shared contracts

- **Module manifest:** stable id, display name, version, launch target, required capabilities and API compatibility.
- **Lesson record:** stable id, title, timestamps, tags and file references. Large binary content stays in files, not SQLite blobs.
- **Export bundle:** versioned manifest plus referenced files and checksums; imports validate paths, sizes and types.
- **Settings API:** typed values, schema version and defaults. Modules cannot write arbitrary system configuration.
- **Accessibility:** keyboard focus order, scalable text, visible focus and adequate touch targets are release requirements for every module.

## Delivery order

1. Desktop launcher and module catalog.
2. Shared local data and settings APIs.
3. Board and LessonSpace as the first end-to-end local workflow.
4. PDF Studio and SmartTransfer.
5. Lesson Memory, Continuity and Explain Mode.
6. Media Centre and Multi-View.
7. Classroom Bridge and cross-device features.
8. First-Boot Wizard, Settings Centre, Accessibility, Security/User Management and recovery integration.
9. Hardware validation and image packaging.

The ordering is a starting plan and can change after the first Pi hardware trial. Do not mark a module complete until its UI, persistence, offline behavior and failure states are implemented.

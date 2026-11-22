# Existing Python prototype

This directory mirrors the original Python whiteboard prototype while the primary repository implementation follows the Qt 6/C++ architecture documented at the repository root. The prototype is preserved for reference and incremental migration; it is not the production desktop or a release image.

The first-stage fixes correct configuration initialization, disable automatic network file serving, and make the image builder start from a validated Raspberry Pi OS base image. The builder stages app files but does not start kiosk mode or claim the classroom modules are complete.

See `docs/audits/image-v1.0.0.md` for the supplied image findings. Image files and base OS binaries are intentionally excluded from Git.

The whiteboard undo/redo history is bounded to eight frames and 64 MiB of estimated canvas memory for the 1 GB target.

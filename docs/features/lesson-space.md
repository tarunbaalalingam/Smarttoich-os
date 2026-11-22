# SmartTouch LessonSpace

Stage 2 adds an offline lesson workspace catalog in the Qt desktop shell.

Included: create and rename workspaces, compact JSON manifests, atomic metadata writes, 80-character title bounds, 64 KiB manifest bounds, and filtering of malformed entries and symbolic links.

Not included: lesson materials or attachments, deletion and recovery UI, Board association, search/indexing, or cloud synchronization. This stage enables only the create/rename catalog.

Each workspace has a UUID directory containing a manifest with schema version, ID, title, and UTC timestamps. Data is stored in the current user's Qt application data directory.

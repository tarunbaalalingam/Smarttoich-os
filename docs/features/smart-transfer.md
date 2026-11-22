# SmartTouch SmartTransfer

Stage 9 imports and exports local lesson bundles with the .stlesson extension. A bundle contains a lesson title and text notes in a versioned JSON format. Imports validate the entire bundle before creating a new workspace, generate new note IDs, and write the workspace files atomically.

Bundles are limited to 8 MiB, 100 notes, 80-character lesson titles, 100-character note titles, and 2,000-character note bodies. Import rejects symlinks and unsupported versions. Export never edits the source lesson.

This stage transfers notes only. It does not package PDF files or annotations, explanation steps, whiteboard drawings, or cloud credentials.

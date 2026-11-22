# SmartTouch Lesson Memory

Stage 3 adds offline text notes inside LessonSpace workspaces. Teachers can save up to 100 short notes per lesson and search note titles and bodies locally.

Each lesson stores a bounded memories.json file (256 KiB maximum); each note body is limited to 2,000 characters. Writes use QSaveFile. Search is scoped to the selected lesson.

This stage does not index PDFs, images, audio, or external documents and does not synchronize to cloud services.

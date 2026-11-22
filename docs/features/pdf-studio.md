# SmartTouch PDF Studio

Stage 8 opens local PDF files with Qt PDF, supports text search and page navigation, and lets a teacher draw touch annotations over a page. Ink is saved in a separate per-file JSON sidecar; the original PDF is never modified.

The viewer rejects files that are not local PDFs or exceed 100 MiB. Annotation sidecars are written atomically, limited to 2 MiB per file and bounded per page. The annotations are keyed by the file's canonical path, size, and modification time.

The build requires Qt 6.5 or later with the Qt PDF and Qt Quick Dialogs modules. Qt's PDF module renders documents with PDFium and provides the built-in multi-page and single-page viewer components; this app uses the single-page viewer to keep page rendering bounded on a 1 GB Pi. See the [Qt PDF module overview](https://doc.qt.io/qt-6/qtpdf-index.html), [PdfPageView](https://doc.qt.io/qt-6/qml-qtquick-pdf-pdfpageview.html), and [FileDialog](https://doc.qt.io/qt-6/qml-qtquick-dialogs-filedialog.html) documentation.

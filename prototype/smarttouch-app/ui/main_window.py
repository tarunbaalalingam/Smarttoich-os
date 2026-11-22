"""
SmartTouch Main Window
Full-screen kiosk interface with toolbar, whiteboard canvas, and menus.
"""

from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QVBoxLayout, QHBoxLayout, QToolBar, 
    QPushButton, QLabel, QFileDialog, QMessageBox, QSlider,
    QFrame, QSplitter, QColorDialog
)
from PyQt6.QtGui import QIcon, QColor, QAction, QFont
from PyQt6.QtCore import Qt, QTimer, QSize
import sys
from datetime import datetime

from core.whiteboard import WhiteboardCanvas, Tool
from core.config import Config


class SmartTouchMainWindow(QMainWindow):
    """Main SmartTouch application window"""
    
    def __init__(self, config, kiosk=False):
        super().__init__()
        self.config = config
        self.kiosk = kiosk
        
        # Window setup
        self.setWindowTitle("SmartTouch — Interactive Whiteboard")
        self.setMinimumSize(800, 600)
        
        # Central widget
        central = QWidget()
        self.setCentralWidget(central)
        main_layout = QHBoxLayout(central)
        main_layout.setContentsMargins(0, 0, 0, 0)
        main_layout.setSpacing(0)
        
        # Create components
        self.canvas = WhiteboardCanvas(config)
        self.toolbar = self.create_toolbar()
        
        # Layout
        main_layout.addWidget(self.toolbar)
        main_layout.addWidget(self.canvas, 1)
        main_layout.setStretch(0, 0)
        main_layout.setStretch(1, 1)
        
        # Status bar
        self.statusBar().showMessage("SmartTouch v1.0.0 — Ready")
        
        # Initialize canvas size
        self.resize(1920, 1080)
        self.canvas.initialize_canvas(self.canvas.width(), self.canvas.height())
        
        # Check first boot
        if config.is_first_boot():
            self.show_first_boot_wizard()
        
        # Hide cursor in kiosk mode after 3 seconds
        if kiosk:
            self.hide_cursor_timer = QTimer(self)
            self.hide_cursor_timer.timeout.connect(lambda: self.setCursor(Qt.CursorShape.BlankCursor))
            self.hide_cursor_timer.start(3000)
        
        # Show window
        if not kiosk:
            self.showMaximized()
    
    def create_toolbar(self):
        """Create the right-side toolbar"""
        toolbar = QFrame()
        toolbar.setFixedWidth(70)
        toolbar.setStyleSheet("""
            QFrame {
                background-color: #2c3e50;
                border-left: 2px solid #34495e;
            }
            QPushButton {
                background-color: #34495e;
                color: white;
                border: none;
                border-radius: 8px;
                padding: 10px;
                margin: 3px;
                font-size: 18px;
            }
            QPushButton:hover {
                background-color: #1abc9c;
            }
            QPushButton:checked {
                background-color: #16a085;
            }
        """)
        
        layout = QVBoxLayout(toolbar)
        layout.setContentsMargins(5, 5, 5, 5)
        layout.setSpacing(2)
        
        # Title
        title = QLabel("SmartTouch")
        title.setStyleSheet("color: #1abc9c; font-size: 14px; font-weight: bold; padding: 5px;")
        title.setAlignment(Qt.AlignmentFlag.AlignCenter)
        layout.addWidget(title)
        
        # Separator
        sep = QFrame()
        sep.setFrameShape(QFrame.Shape.HLine)
        sep.setFrameShadow(QFrame.Shadow.Sunken)
        sep.setStyleSheet("color: #34495e;")
        layout.addWidget(sep)
        
        # Tool buttons
        self.btn_pen = self.create_tool_button("✏️", "Pen", Tool.PEN)
        self.btn_marker = self.create_tool_button("🖍️", "Marker", Tool.MARKER)
        self.btn_eraser = self.create_tool_button("🧹", "Eraser", Tool.ERASER)
        self.btn_line = self.create_tool_button("📏", "Line", Tool.LINE)
        self.btn_rect = self.create_tool_button("⬜", "Rectangle", Tool.RECTANGLE)
        self.btn_circle = self.create_tool_button("⭕", "Circle", Tool.CIRCLE)
        
        for btn in [self.btn_pen, self.btn_marker, self.btn_eraser, 
                     self.btn_line, self.btn_rect, self.btn_circle]:
            layout.addWidget(btn)
        
        # Set pen as default
        self.btn_pen.setChecked(True)
        
        layout.addWidget(sep)
        
        # Color buttons
        colors = ["#000000", "#e74c3c", "#3498db", "#2ecc71", "#f39c12", "#9b59b6"]
        for color in colors:
            btn = QPushButton()
            btn.setFixedSize(50, 30)
            btn.setStyleSheet(f"""
                QPushButton {{
                    background-color: {color};
                    border: 2px solid #34495e;
                    border-radius: 5px;
                }}
                QPushButton:hover {{
                    border-color: #1abc9c;
                }}
            """)
            btn.clicked.connect(lambda _, c=color: self.canvas.set_pen_color(c))
            layout.addWidget(btn)
        
        layout.addWidget(sep)
        
        # Action buttons
        self.btn_undo = self.create_tool_button("↩️", "Undo")
        self.btn_undo.clicked.connect(self.canvas.undo)
        layout.addWidget(self.btn_undo)
        
        self.btn_redo = self.create_tool_button("↪️", "Redo")
        self.btn_redo.clicked.connect(self.canvas.redo)
        layout.addWidget(self.btn_redo)
        
        self.btn_clear = self.create_tool_button("🗑️", "Clear")
        self.btn_clear.clicked.connect(self.clear_canvas)
        layout.addWidget(self.btn_clear)
        
        layout.addWidget(sep)
        
        # File buttons
        self.btn_save = self.create_tool_button("💾", "Save")
        self.btn_save.clicked.connect(self.save_canvas)
        layout.addWidget(self.btn_save)
        
        self.btn_load = self.create_tool_button("📂", "Load")
        self.btn_load.clicked.connect(self.load_canvas)
        layout.addWidget(self.btn_load)
        
        self.btn_pdf = self.create_tool_button("📄", "PDF")
        self.btn_pdf.clicked.connect(self.import_pdf)
        layout.addWidget(self.btn_pdf)
        
        layout.addWidget(sep)
        
        # System buttons
        self.btn_record = self.create_tool_button("🔴", "Record")
        self.btn_record.clicked.connect(self.toggle_recording)
        layout.addWidget(self.btn_record)
        
        self.btn_settings = self.create_tool_button("⚙️", "Settings")
        self.btn_settings.clicked.connect(self.show_settings)
        layout.addWidget(self.btn_settings)
        
        self.btn_exit = self.create_tool_button("🚪", "Exit")
        self.btn_exit.clicked.connect(self.close)
        layout.addWidget(self.btn_exit)
        
        layout.addStretch()
        
        return toolbar
    
    def create_tool_button(self, icon, text, tool=None):
        """Create a toolbar button"""
        btn = QPushButton(icon)
        btn.setFixedSize(50, 50)
        btn.setToolTip(text)
        btn.setCheckable(True)
        if tool:
            btn.clicked.connect(lambda: self.canvas.set_tool(tool))
        return btn
    
    def clear_canvas(self):
        """Clear canvas with confirmation"""
        reply = QMessageBox.question(
            self, "Clear Canvas", 
            "Are you sure you want to clear the canvas?",
            QMessageBox.StandardButton.Yes | QMessageBox.StandardButton.No
        )
        if reply == QMessageBox.StandardButton.Yes:
            self.canvas.clear_canvas()
            self.statusBar().showMessage("Canvas cleared")
    
    def save_canvas(self):
        """Save canvas to file"""
        filepath, _ = QFileDialog.getSaveFileName(
            self, "Save Whiteboard",
            str(self.config.saves_dir / f"smarttouch-{datetime.now().strftime('%Y%m%d-%H%M')}.png"),
            "PNG Images (*.png);;All Files (*)"
        )
        if filepath:
            self.canvas.save_canvas(filepath)
            self.statusBar().showMessage(f"Saved: {filepath}")
    
    def load_canvas(self):
        """Load canvas from file"""
        filepath, _ = QFileDialog.getOpenFileName(
            self, "Load Whiteboard",
            str(self.config.saves_dir),
            "PNG Images (*.png);;All Files (*)"
        )
        if filepath:
            self.canvas.load_canvas(filepath)
            self.statusBar().showMessage(f"Loaded: {filepath}")
    
    def import_pdf(self):
        """Import PDF as background"""
        filepath, _ = QFileDialog.getOpenFileName(
            self, "Import PDF",
            "",
            "PDF Files (*.pdf);;All Files (*)"
        )
        if filepath:
            self.statusBar().showMessage(f"PDF imported: {filepath}")
            # PDF rendering would be implemented here
    
    def toggle_recording(self):
        """Toggle screen recording"""
        self.statusBar().showMessage("Screen recording — coming soon")
    
    def show_settings(self):
        """Show settings dialog"""
        self.statusBar().showMessage("Settings — coming soon")
    
    def show_first_boot_wizard(self):
        """Show first boot setup wizard"""
        msg = QMessageBox(self)
        msg.setWindowTitle("Welcome to SmartTouch")
        msg.setIcon(QMessageBox.Icon.Information)
        msg.setText("Welcome to SmartTouch OS!")
        msg.setInformativeText(
            "This is your first time running SmartTouch.\n\n"
            "The interactive whiteboard is ready to use.\n"
            "Connect your IR touch frame via USB for touch input.\n\n"
            "Features:\n"
            "✏️ Pen, Marker, Eraser tools\n"
            "📏 Line, Rectangle, Circle shapes\n"
            "💾 Save and Load whiteboards\n"
            "🔴 Screen recording (coming soon)\n"
            "📱 Wireless screen sharing (coming soon)\n"
            "🤖 AI teaching assistant (coming soon)"
        )
        msg.setStandardButtons(QMessageBox.StandardButton.Ok)
        msg.exec()
        
        self.config.mark_first_boot_done()
        self.statusBar().showMessage("Welcome to SmartTouch!")
    
    def mouseMoveEvent(self, event):
        """Show cursor on mouse move in kiosk mode"""
        if self.kiosk:
            self.unsetCursor()
            self.hide_cursor_timer.start(3000)
        super().mouseMoveEvent(event)
    
    def keyPressEvent(self, event):
        """Handle keyboard shortcuts"""
        if event.key() == Qt.Key.Key_Escape:
            if self.kiosk:
                self.close()
        elif event.key() == Qt.Key.Key_F11:
            if self.isFullScreen():
                self.showNormal()
            else:
                self.showFullScreen()
        elif event.key() == Qt.Key.Key_Z and event.modifiers() & Qt.KeyboardModifier.ControlModifier:
            self.canvas.undo()
        elif event.key() == Qt.Key.Key_Y and event.modifiers() & Qt.KeyboardModifier.ControlModifier:
            self.canvas.redo()
        else:
            super().keyPressEvent(event)
    
    def closeEvent(self, event):
        """Handle window close"""
        if self.kiosk:
            # In kiosk mode, restart the app instead of closing
            event.ignore()
            import subprocess
            import sys
            subprocess.Popen([sys.executable] + sys.argv)
            sys.exit(0)
        else:
            event.accept()


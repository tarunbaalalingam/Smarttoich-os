"""
SmartTouch Whiteboard Canvas
Handles drawing, touch input, and rendering on the whiteboard.
"""

from PyQt6.QtWidgets import QWidget
from PyQt6.QtGui import QPainter, QPen, QBrush, QColor, QPixmap, QImage
from PyQt6.QtCore import Qt, QPoint, QPointF, QRectF
from enum import Enum
import json
from pathlib import Path


class Tool(Enum):
    PEN = "pen"
    MARKER = "marker"
    ERASER = "eraser"
    LINE = "line"
    RECTANGLE = "rectangle"
    CIRCLE = "circle"
    TEXT = "text"
    SELECT = "select"


class WhiteboardCanvas(QWidget):
    """Main whiteboard drawing canvas"""
    
    def __init__(self, config, parent=None):
        super().__init__(parent)
        self.config = config
        
        # Set background to white
        self.setBackgroundRole(Qt.ColorRole.Base)
        self.setAttribute(Qt.WidgetAttribute.WA_StaticContents)
        
        # Drawing state
        self.current_tool = Tool.PEN
        self.pen_color = QColor(config.default_pen_color)
        self.pen_size = config.default_pen_size
        self.drawing = False
        
        # Canvas
        self.canvas = QPixmap()
        self.last_pos = QPoint()
        self.current_path = []
        
        # Undo/Redo
        self.undo_stack = []
        self.redo_stack = []
        self.max_undo_steps = 8
        self.max_history_bytes = 64 * 1024 * 1024
        
        # Shape drawing
        self.shape_start = QPoint()
        self.shape_preview = QPixmap()
        
        # Touch support
        self.touch_points = {}
        
        # Initialize blank canvas
        self.resize(800, 600)
        self.canvas = QPixmap(self.size())
        self.canvas.fill(Qt.GlobalColor.white)
        
    def initialize_canvas(self, width, height):
        """Initialize canvas with specific size"""
        self.canvas = QPixmap(width, height)
        self.canvas.fill(Qt.GlobalColor.white)
        self.update()
    
    def _snapshot_bytes(self, image):
        """Estimate the uncompressed canvas memory used by a history frame."""
        return max(0, image.width() * image.height() * 4)

    def _trim_history(self):
        while len(self.undo_stack) > self.max_undo_steps:
            self.undo_stack.pop(0)
        while sum(self._snapshot_bytes(frame) for frame in self.undo_stack + self.redo_stack) > self.max_history_bytes:
            if self.undo_stack:
                self.undo_stack.pop(0)
            elif self.redo_stack:
                self.redo_stack.pop(0)
            else:
                break

    def _push_undo_snapshot(self):
        self.undo_stack.append(self.canvas.copy())
        self.redo_stack.clear()
        self._trim_history()

    def set_tool(self, tool):
        """Set current drawing tool"""
        self.current_tool = tool
    
    def set_pen_color(self, color):
        """Set pen color"""
        self.pen_color = QColor(color)
        self.config.set("pen_color", color.name())
    
    def set_pen_size(self, size):
        """Set pen size"""
        self.pen_size = size
        self.config.set("pen_size", size)
    
    def mousePressEvent(self, event):
        """Handle mouse/touch press"""
        if event.button() == Qt.MouseButton.LeftButton:
            self.drawing = True
            self.last_pos = event.pos()
            self.current_path = [self.last_pos]
            
            if self.current_tool in [Tool.LINE, Tool.RECTANGLE, Tool.CIRCLE]:
                self.shape_start = event.pos()
            
            # Save state for undo within the configured RAM budget.
            self._push_undo_snapshot()
            
            # Draw single dot for pen/marker
            if self.current_tool in [Tool.PEN, Tool.MARKER]:
                painter = QPainter(self.canvas)
                pen = QPen(self.pen_color, self.pen_size, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap)
                if self.current_tool == Tool.MARKER:
                    pen.setAlpha(128)
                painter.setPen(pen)
                painter.drawPoint(self.last_pos)
                painter.end()
                self.update()
    
    def mouseMoveEvent(self, event):
        """Handle mouse/touch move"""
        if not self.drawing:
            return
        
        current_pos = event.pos()
        self.current_path.append(current_pos)
        
        if self.current_tool in [Tool.PEN, Tool.MARKER]:
            painter = QPainter(self.canvas)
            pen = QPen(self.pen_color, self.pen_size, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap)
            if self.current_tool == Tool.MARKER:
                pen.setAlpha(128)
            painter.setPen(pen)
            painter.drawLine(self.last_pos, current_pos)
            painter.end()
            self.last_pos = current_pos
            self.update()
            
        elif self.current_tool == Tool.ERASER:
            painter = QPainter(self.canvas)
            pen = QPen(Qt.GlobalColor.white, self.pen_size * 5, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap)
            painter.setPen(pen)
            painter.drawLine(self.last_pos, current_pos)
            painter.end()
            self.last_pos = current_pos
            self.update()
    
    def mouseReleaseEvent(self, event):
        """Handle mouse/touch release"""
        if event.button() == Qt.MouseButton.LeftButton and self.drawing:
            self.drawing = False
            
            if self.current_tool == Tool.LINE:
                painter = QPainter(self.canvas)
                pen = QPen(self.pen_color, self.pen_size, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap)
                painter.setPen(pen)
                painter.drawLine(self.shape_start, event.pos())
                painter.end()
                self.update()
                
            elif self.current_tool == Tool.RECTANGLE:
                painter = QPainter(self.canvas)
                pen = QPen(self.pen_color, self.pen_size, Qt.PenStyle.SolidLine)
                painter.setPen(pen)
                rect = QRectF(self.shape_start, event.pos()).normalized()
                painter.drawRect(rect)
                painter.end()
                self.update()
                
            elif self.current_tool == Tool.CIRCLE:
                painter = QPainter(self.canvas)
                pen = QPen(self.pen_color, self.pen_size, Qt.PenStyle.SolidLine)
                painter.setPen(pen)
                rect = QRectF(self.shape_start, event.pos()).normalized()
                painter.drawEllipse(rect)
                painter.end()
                self.update()
    
    def paintEvent(self, event):
        """Paint the canvas"""
        painter = QPainter(self)
        painter.drawPixmap(0, 0, self.canvas)
    
    def undo(self):
        """Undo last action"""
        if self.undo_stack:
            self.redo_stack.append(self.canvas.copy())
            self.canvas = self.undo_stack.pop()
            self._trim_history()
            self.update()
    
    def redo(self):
        """Redo last action"""
        if self.redo_stack:
            self.undo_stack.append(self.canvas.copy())
            self.canvas = self.redo_stack.pop()
            self._trim_history()
            self.update()
    
    def clear_canvas(self):
        """Clear the entire canvas"""
        self._push_undo_snapshot()
        self.canvas.fill(Qt.GlobalColor.white)
        self.update()
    
    def save_canvas(self, filepath):
        """Save canvas to file"""
        self.canvas.save(str(filepath), "PNG")
    
    def load_canvas(self, filepath):
        """Load canvas from file"""
        if Path(filepath).exists():
            self._push_undo_snapshot()
            self.canvas.load(str(filepath))
            self._trim_history()
            self.update()
    
    def can_undo(self):
        """Check if undo is available"""
        return len(self.undo_stack) > 0
    
    def can_redo(self):
        """Check if redo is available"""
        return len(self.redo_stack) > 0


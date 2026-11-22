"""
SmartTouch Screen Recording
Records whiteboard sessions using ffmpeg.
"""

import subprocess
import os
from pathlib import Path
from datetime import datetime


class ScreenRecorder:
    """Screen recording service using ffmpeg"""
    
    def __init__(self, config):
        self.config = config
        self.recording_dir = config.recording_dir
        self.recording_dir.mkdir(parents=True, exist_ok=True)
        self.process = None
        self.recording = False
    
    def start_recording(self, filename=None):
        """Start recording the screen"""
        if self.recording:
            return False
        
        if filename is None:
            timestamp = datetime.now().strftime("%Y%m%d-%H%M%S")
            filename = f"smarttouch-recording-{timestamp}.mp4"
        
        filepath = self.recording_dir / filename
        
        try:
            # Get screen dimensions
            cmd = [
                "ffmpeg",
                "-y",  # Overwrite output
                "-f", "x11grab",  # X11 screen capture
                "-video_size", "1920x1080",
                "-i", ":0.0",  # Display :0.0
                "-c:v", "libx264",
                "-preset", "fast",
                "-crf", "23",
                "-pix_fmt", "yuv420p",
                str(filepath)
            ]
            
            self.process = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE
            )
            self.recording = True
            self.current_file = filepath
            print(f"Recording started: {filepath}")
            return True
            
        except FileNotFoundError:
            print("ffmpeg not found. Install with: sudo apt-get install ffmpeg")
            return False
        except Exception as e:
            print(f"Recording error: {e}")
            return False
    
    def stop_recording(self):
        """Stop recording and save file"""
        if not self.recording or not self.process:
            return None
        
        try:
            self.process.terminate()
            self.process.wait(timeout=5)
            self.recording = False
            self.process = None
            
            filepath = str(self.current_file)
            print(f"Recording saved: {filepath}")
            return filepath
            
        except Exception as e:
            print(f"Error stopping recording: {e}")
            self.recording = False
            return None
    
    def is_recording(self):
        """Check if currently recording"""
        return self.recording
    
    def get_recordings(self):
        """List all recordings"""
        if not self.recording_dir.exists():
            return []
        return sorted(
            [f for f in self.recording_dir.glob("*.mp4")],
            key=lambda x: x.stat().st_mtime,
            reverse=True
        )


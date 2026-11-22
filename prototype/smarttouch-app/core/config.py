"""Application configuration, persisted atomically under the user's home."""

import json
import os
import tempfile
from pathlib import Path


class Config:
    """Load validated user settings and keep runtime defaults in sync."""

    DEFAULTS = {
        "pen_color": "#000000",
        "pen_size": 3,
        "default_tool": "pen",
        "language": "en",
        "ai_enabled": False,
        "fullscreen": True,
    }

    def __init__(self, debug=False):
        self.debug = debug
        self.home_dir = Path.home()
        self.data_dir = self.home_dir / ".smarttouch"
        self.saves_dir = self.data_dir / "saves"
        self.config_file = self.data_dir / "config.json"
        self.calibration_file = self.data_dir / "calibration.json"
        self.recording_dir = self.data_dir / "recordings"
        for directory in (self.data_dir, self.saves_dir, self.recording_dir):
            directory.mkdir(parents=True, exist_ok=True)

        # Defaults must exist before _load_settings reads them.
        self.settings = self._load_settings()
        self.default_pen_color = self.settings["pen_color"]
        self.default_pen_size = self.settings["pen_size"]
        self.default_tool = self.settings["default_tool"]
        self.language = self.settings["language"]
        self.ai_enabled = self.settings["ai_enabled"]
        # API keys are supplied through the environment and are never written to config.json.
        self.ai_api_key = os.environ.get("SMARTTOUCH_AI_API_KEY", "")
        self.ai_model = "gpt-3.5-turbo"
        self.fullscreen = self.settings["fullscreen"]
        self.toolbar_position = "right"
        self.file_server_port = 8080
        self.mirroring_enabled = False
        self.recording_format = "mp4"

    def _load_settings(self):
        settings = dict(self.DEFAULTS)
        if not self.config_file.exists():
            return settings
        try:
            with self.config_file.open("r", encoding="utf-8") as file:
                saved = json.load(file)
            if not isinstance(saved, dict):
                return settings
            for key, default in self.DEFAULTS.items():
                value = saved.get(key, default)
                if type(value) is not type(default):
                    continue
                if key == "pen_size" and (not isinstance(value, int) or isinstance(value, bool) or not 1 <= value <= 64):
                    continue
                if key == "pen_color" and (not isinstance(value, str) or len(value) != 7 or value[0] != "#" or any(ch not in "0123456789abcdefABCDEF" for ch in value[1:])):
                    continue
                settings[key] = value
        except (OSError, json.JSONDecodeError):
            if self.debug:
                print("SmartTouch settings could not be read; using defaults.")
        return settings

    def save_settings(self):
        """Write settings atomically so interruption cannot truncate the file."""
        temporary_path = None
        try:
            with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", dir=self.data_dir,
                prefix="config.", suffix=".tmp", delete=False
            ) as file:
                temporary_path = Path(file.name)
                json.dump(self.settings, file, indent=2)
                file.flush()
                os.fsync(file.fileno())
            if os.name == "posix":
                temporary_path.chmod(0o600)
            os.replace(temporary_path, self.config_file)
            return True
        except OSError as error:
            if self.debug:
                print(f"Error saving settings: {error}")
            return False
        finally:
            if temporary_path and temporary_path.exists():
                temporary_path.unlink(missing_ok=True)

    def get(self, key, default=None):
        return self.settings.get(key, default)

    def set(self, key, value):
        if key not in self.DEFAULTS:
            raise KeyError(f"Unsupported SmartTouch setting: {key}")
        self.settings[key] = value
        attributes = {
            "pen_color": "default_pen_color",
            "pen_size": "default_pen_size",
            "default_tool": "default_tool",
            "language": "language",
            "ai_enabled": "ai_enabled",
            "fullscreen": "fullscreen",
        }
        setattr(self, attributes[key], value)
        if not self.save_settings():
            raise OSError("Could not save SmartTouch settings")

    def is_first_boot(self):
        return not (self.data_dir / ".first_boot_done").exists()

    def mark_first_boot_done(self):
        flag = self.data_dir / ".first_boot_done"
        flag.touch(exist_ok=True)



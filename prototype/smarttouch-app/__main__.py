#!/usr/bin/env python3
"""SmartTouch interactive whiteboard entry point."""

import argparse
import signal
import sys


def signal_handler(signum, frame):
    print("\nSmartTouch shutting down...")
    raise SystemExit(0)


def main():
    parser = argparse.ArgumentParser(description="SmartTouch Interactive Whiteboard")
    parser.add_argument("--kiosk", action="store_true", help="Run in full-screen kiosk mode")
    parser.add_argument("--debug", action="store_true", help="Enable debug mode")
    args = parser.parse_args()

    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    try:
        from core.config import Config
        from ui.main_window import SmartTouchMainWindow
        from PyQt6.QtWidgets import QApplication

        config = Config(args.debug)
        app = QApplication(sys.argv)
        app.setApplicationName("SmartTouch")
        app.setApplicationVersion("1.0.0")
        app.setStyle("Fusion")

        window = SmartTouchMainWindow(config, args.kiosk)
        if args.kiosk:
            window.showFullScreen()
        else:
            window.show()

        # Network file sharing is not started automatically. SmartTransfer needs
        # an explicit paired-device flow before it can be exposed beyond loopback.
        return app.exec()
    except ImportError as error:
        print("SmartTouch v1.0.0")
        print(f"Error: Missing dependency — {error}")
        print("Install with: pip3 install PyQt6")
        return 1
    except Exception as error:
        print("SmartTouch v1.0.0")
        print(f"Error: {error}")
        if args.debug:
            import traceback
            traceback.print_exc()
        return 1


if __name__ == "__main__":
    raise SystemExit(main())


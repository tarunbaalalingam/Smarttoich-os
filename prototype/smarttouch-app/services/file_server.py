"""Authenticated, read-only local file listing for development.

Network sharing remains disabled in the normal app startup. LAN transfer must
use an explicit TLS context and an expiring paired-device token.
"""

import http.server
import secrets
import threading
from pathlib import Path
from urllib.parse import urlsplit


class FileServer:
    """Serve only the selected saves directory; never mutate process CWD."""

    def __init__(self, port=8080, directory=None, host="127.0.0.1", token=None, tls_context=None):
        self.port = port
        self.host = host
        self.directory = Path(directory or Path.home() / ".smarttouch" / "saves").resolve()
        self.directory.mkdir(parents=True, exist_ok=True)
        self.token = token or secrets.token_urlsafe(32)
        self.tls_context = tls_context
        if host not in {"127.0.0.1", "::1", "localhost"} and tls_context is None:
            raise ValueError("Non-local file sharing requires TLS and explicit device pairing")
        self.server = None
        self.thread = None

    def start(self):
        if self.server:
            return
        base = self.directory
        token = self.token

        class AuthenticatedHandler(http.server.SimpleHTTPRequestHandler):
            def __init__(self, *args, **kwargs):
                super().__init__(*args, directory=str(base), **kwargs)

            def authorized(self):
                supplied = self.headers.get("Authorization", "")
                if secrets.compare_digest(supplied, "Bearer " + token):
                    return True
                self.send_response(401)
                self.send_header("WWW-Authenticate", "Bearer")
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                return False

            def do_GET(self):
                if self.authorized():
                    super().do_GET()

            def do_HEAD(self):
                if self.authorized():
                    super().do_HEAD()

            def do_POST(self):
                self.send_error(405, "Read-only endpoint")

            def do_PUT(self):
                self.send_error(405, "Read-only endpoint")

            def translate_path(self, path):
                requested = urlsplit(path).path.lstrip("/")
                candidate = (base / requested).resolve()
                try:
                    candidate.relative_to(base)
                except ValueError:
                    return str(base / "__not_found__")
                return str(candidate)

            def log_message(self, format, *args):
                # Avoid logging request headers, query strings, or access tokens.
                super().log_message("%s", args[0].split("?", 1)[0] if args else "request")

        self.server = http.server.ThreadingHTTPServer((self.host, self.port), AuthenticatedHandler)
        if self.tls_context:
            self.server.socket = self.tls_context.wrap_socket(self.server.socket, server_side=True)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()

    def stop(self):
        if self.server:
            self.server.shutdown()
            self.server.server_close()
            if self.thread:
                self.thread.join(timeout=5)
            self.server = None
            self.thread = None

    def get_url(self):
        scheme = "https" if self.tls_context else "http"
        return f"{scheme}://{self.host}:{self.port}"




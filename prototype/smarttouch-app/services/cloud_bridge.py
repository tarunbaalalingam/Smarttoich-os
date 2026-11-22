"""Small HTTPS client for the provider-neutral SmartTouch cloud relay."""
import json
import re
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit, urlunsplit, urljoin
from urllib.request import HTTPRedirectHandler, Request, build_opener

MAX_RESPONSE_BYTES = 8 * 1024 * 1024


class BridgeError(RuntimeError):
    pass


class RevisionConflict(BridgeError):
    pass


class _NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, fp, code, message, headers, new_url):
        return None


class CloudBridgeClient:
    def __init__(self, base_url, token, timeout=8):
        parsed = urlsplit(base_url.strip())
        if parsed.scheme != "https" or not parsed.hostname or parsed.username or parsed.password:
            raise ValueError("Cloud relay URL must be HTTPS and must not contain credentials.")
        if parsed.query or parsed.fragment:
            raise ValueError("Cloud relay URL cannot contain a query or fragment.")
        if not token or not re.fullmatch(r"[A-Za-z0-9_-]{32,128}", token):
            raise ValueError("A valid URL-safe device token is required.")
        self.base_url = urlunsplit((parsed.scheme, parsed.netloc, parsed.path.rstrip("/") + "/", "", ""))
        self.token = token
        self.timeout = min(max(float(timeout), 2.0), 20.0)
        self.opener = build_opener(_NoRedirect())

    def _request(self, method, endpoint, payload=None):
        url = urljoin(self.base_url, endpoint.lstrip("/"))
        data = None if payload is None else json.dumps(payload, separators=(",", ":")).encode("utf-8")
        if data is not None and len(data) > MAX_RESPONSE_BYTES:
            raise BridgeError("Snapshot exceeds the 8 MiB limit.")
        request = Request(url, data=data, method=method, headers={
            "Authorization": "Bearer " + self.token,
            "Accept": "application/json",
            "Cache-Control": "no-store",
            **({"Content-Type": "application/json"} if data is not None else {})
        })
        try:
            with self.opener.open(request, timeout=self.timeout) as response:
                if response.status != 200:
                    raise BridgeError("Cloud relay returned HTTP " + str(response.status))
                raw = response.read(MAX_RESPONSE_BYTES + 1)
        except HTTPError as error:
            if error.code == 409:
                raise RevisionConflict("Cloud snapshot changed. Fetch it before retrying.")
            raise BridgeError("Cloud relay returned HTTP " + str(error.code)) from None
        except (URLError, TimeoutError, OSError) as error:
            raise BridgeError("Cloud relay is unavailable: " + str(error.reason if isinstance(error, URLError) else error)) from None
        if len(raw) > MAX_RESPONSE_BYTES:
            raise BridgeError("Cloud response exceeds the 8 MiB limit.")
        try:
            result = json.loads(raw)
        except (UnicodeDecodeError, json.JSONDecodeError):
            raise BridgeError("Cloud relay returned invalid JSON.") from None
        if not isinstance(result, dict):
            raise BridgeError("Cloud relay returned an invalid response.")
        return result

    def fetch_snapshot(self):
        result = self._request("GET", "v1/snapshot")
        if not isinstance(result.get("revision"), int) or not isinstance(result.get("snapshot"), dict):
            raise BridgeError("Cloud snapshot has an invalid shape.")
        return result

    def publish_snapshot(self, snapshot, expected_revision):
        result = self._request("PUT", "v1/snapshot", {
            "expectedRevision": int(expected_revision),
            "snapshot": snapshot
        })
        if not isinstance(result.get("revision"), int):
            raise BridgeError("Cloud relay returned an invalid revision.")
        return result

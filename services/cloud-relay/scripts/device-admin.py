#!/usr/bin/env python3
"""Provision or revoke a SmartTouch Cloud Relay device without echoing admin secrets."""
import argparse
import getpass
import json
import os
import sys
from pathlib import Path
from urllib.error import HTTPError, URLError
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
from uuid import UUID

MAX_RESPONSE = 16 * 1024

def base_url(value: str) -> str:
    parsed = urlsplit(value)
    if parsed.scheme != "https" or not parsed.hostname or parsed.username or parsed.password or parsed.query or parsed.fragment:
        raise argparse.ArgumentTypeError("relay URL must be HTTPS and must not include credentials, query, or fragment")
    return value.rstrip("/")

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("relay_url", type=base_url)
    commands = parser.add_subparsers(dest="command", required=True)
    create = commands.add_parser("create", help="create a device and save its one-time token privately")
    create.add_argument("--name", required=True, help="device label (1–80 characters)")
    revoke = commands.add_parser("revoke", help="revoke a device token")
    revoke.add_argument("device_id", help="device UUID printed when it was created")
    args = parser.parse_args()

    admin_token = os.environ.get("ADMIN_TOKEN", "").strip()
    if not admin_token:
        admin_token = getpass.getpass("Relay admin token: ").strip()
    if not admin_token:
        parser.error("admin token cannot be empty")
    if args.command == "create" and not 1 <= len(args.name.strip()) <= 80:
        parser.error("device name must contain 1–80 characters")
    if args.command == "revoke":
        try:
            args.device_id = str(UUID(args.device_id))
        except ValueError:
            parser.error("device ID must be a UUID")

    if args.command == "create":
        url = args.relay_url + "/admin/v1/devices"
        payload = json.dumps({"name": args.name.strip()}).encode("utf-8")
        method = "POST"
    else:
        url = args.relay_url + "/admin/v1/devices/" + args.device_id
        payload = None
        method = "DELETE"

    request = Request(url, data=payload, method=method, headers={
        "Authorization": "Bearer " + admin_token,
        "Accept": "application/json",
        "Content-Type": "application/json",
        "Cache-Control": "no-store",
    })
    del admin_token
    try:
        with urlopen(request, timeout=20) as response:
            raw = response.read(MAX_RESPONSE + 1)
    except HTTPError as error:
        detail = error.read(MAX_RESPONSE).decode("utf-8", "replace")
        print(f"Relay returned HTTP {error.code}: {detail[:500]}", file=sys.stderr)
        return 1
    except URLError as error:
        print(f"Could not reach relay: {error.reason}", file=sys.stderr)
        return 1
    if len(raw) > MAX_RESPONSE:
        print("Relay response exceeded the 16 KiB limit.", file=sys.stderr)
        return 1
    try:
        result = json.loads(raw)
    except json.JSONDecodeError:
        print("Relay returned invalid JSON.", file=sys.stderr)
        return 1

    if args.command == "revoke":
        print("Device token revoked.")
        return 0

    device_id = result.get("deviceId")
    token = result.get("token")
    if not isinstance(device_id, str) or not isinstance(token, str) or not token:
        print("Relay response did not contain a device ID and one-time token.", file=sys.stderr)
        return 1
    try:
        device_id = str(UUID(device_id))
    except ValueError:
        print("Relay returned an invalid device ID.", file=sys.stderr)
        return 1
    token_file = Path.cwd() / f"smarttouch-device-{device_id}.json"
    flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
    if hasattr(os, "O_NOFOLLOW"):
        flags |= os.O_NOFOLLOW
    try:
        descriptor = os.open(token_file, flags, 0o600)
        with os.fdopen(descriptor, "w", encoding="utf-8") as output:
            json.dump({"deviceId": device_id, "name": args.name.strip(), "token": token}, output)
            output.write("\n")
            output.flush()
            os.fsync(output.fileno())
    except FileExistsError:
        print(f"Refusing to overwrite existing token file: {token_file}", file=sys.stderr)
        return 1
    print(f"Device created: {device_id}")
    print(f"One-time device token saved with mode 0600 to: {token_file}")
    print("Enter the token in the Pi Classroom Bridge screen and the phone browser app. Do not copy it into Git or shell arguments.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())

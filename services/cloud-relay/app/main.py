import hashlib
import hmac
import json
import os
import secrets
import sqlite3
from contextlib import asynccontextmanager, closing
from datetime import datetime, timezone
from pathlib import Path
from typing import Literal
from uuid import UUID, uuid4

from fastapi import FastAPI, HTTPException, Request
from fastapi.responses import FileResponse, JSONResponse
from pydantic import BaseModel, ConfigDict, Field, field_validator, model_validator

MAX_BODY = 8 * 1024 * 1024
MAX_STORED_SNAPSHOT = MAX_BODY - 1024
PHONE_DIR = Path(__file__).resolve().parent.parent / "phone"
DB_PATH = Path(os.environ.get("DATABASE_PATH", "/data/classroom-bridge.sqlite3"))


class Note(BaseModel):
    model_config = ConfigDict(extra="forbid")
    id: UUID
    title: str = Field(min_length=1, max_length=100)
    body: str = Field(min_length=1, max_length=2000)
    createdAt: str = Field(max_length=40)

    @field_validator("title", "body")
    @classmethod
    def plain_text(cls, value: str) -> str:
        if any(ord(ch) < 32 and ch not in "\n\t" for ch in value):
            raise ValueError("control characters are not allowed")
        cleaned = value.strip()
        if not cleaned:
            raise ValueError("text cannot be empty")
        return cleaned


class Lesson(BaseModel):
    model_config = ConfigDict(extra="forbid")
    id: UUID
    title: str = Field(min_length=1, max_length=80)
    notes: list[Note] = Field(default_factory=list, max_length=100)


class Point(BaseModel):
    model_config = ConfigDict(extra="forbid")
    x: float = Field(ge=0, le=1)
    y: float = Field(ge=0, le=1)


class Stroke(BaseModel):
    model_config = ConfigDict(extra="forbid")
    color: str = Field(pattern=r"^#[0-9A-Fa-f]{6}$")
    width: float = Field(ge=0.001, le=0.05)
    points: list[Point] = Field(min_length=1, max_length=50000)


class Handoff(BaseModel):
    model_config = ConfigDict(extra="forbid")
    lessonId: UUID
    lessonTitle: str = Field(min_length=1, max_length=80)
    savedAt: str = Field(max_length=40)
    strokes: list[Stroke] = Field(default_factory=list, max_length=2000)

    @model_validator(mode="after")
    def bound_points(self):
        if sum(len(stroke.points) for stroke in self.strokes) > 100000:
            raise ValueError("too many drawing points")
        return self


class Snapshot(BaseModel):
    model_config = ConfigDict(extra="forbid")
    schemaVersion: Literal[1]
    updatedAt: str = Field(max_length=40)
    lessons: list[Lesson] = Field(default_factory=list, max_length=200)
    lastHandoff: Handoff | None = None


    @model_validator(mode="after")
    def references_exist(self):
        lesson_ids = [lesson.id for lesson in self.lessons]
        if len(lesson_ids) != len(set(lesson_ids)):
            raise ValueError("lesson identifiers must be unique")
        note_ids = [note.id for lesson in self.lessons for note in lesson.notes]
        if len(note_ids) != len(set(note_ids)):
            raise ValueError("note identifiers must be unique")
        if self.lastHandoff and self.lastHandoff.lessonId not in lesson_ids:
            raise ValueError("handoff lesson must exist in the snapshot")
        return self


class SnapshotUpdate(BaseModel):
    model_config = ConfigDict(extra="forbid")
    expectedRevision: int = Field(ge=0)
    snapshot: Snapshot


class DeviceCreate(BaseModel):
    model_config = ConfigDict(extra="forbid")
    name: str = Field(min_length=1, max_length=80)


def database():
    DB_PATH.parent.mkdir(parents=True, exist_ok=True)
    connection = sqlite3.connect(DB_PATH, timeout=5)
    connection.row_factory = sqlite3.Row
    connection.execute("PRAGMA busy_timeout = 5000")
    connection.execute("PRAGMA foreign_keys = ON")
    return connection


def token_digest(token: str, pepper: str) -> bytes:
    return hmac.new(pepper.encode(), token.encode(), hashlib.sha256).digest()


def initialize():
    pepper = os.environ.get("TOKEN_PEPPER", "")
    admin = os.environ.get("ADMIN_TOKEN", "")
    if len(pepper) < 32 or len(admin) < 32:
        raise RuntimeError("Set random TOKEN_PEPPER and ADMIN_TOKEN values (at least 32 characters each).")
    with closing(database()) as db:
        db.execute("PRAGMA journal_mode = WAL")
        db.execute("""CREATE TABLE IF NOT EXISTS devices (
            id TEXT PRIMARY KEY, name TEXT NOT NULL, token_hash BLOB NOT NULL UNIQUE,
            created_at TEXT NOT NULL
        )""")
        db.execute("""CREATE TABLE IF NOT EXISTS snapshots (
            device_id TEXT PRIMARY KEY REFERENCES devices(id) ON DELETE CASCADE,
            revision INTEGER NOT NULL, body TEXT NOT NULL, updated_at TEXT NOT NULL
        )""")
        db.commit()
    if os.name == "posix":
        DB_PATH.chmod(0o600)


@asynccontextmanager
async def lifespan(_app):
    initialize()
    yield


app = FastAPI(title="SmartTouch Classroom Bridge", docs_url=None, redoc_url=None,
              openapi_url=None, lifespan=lifespan)


@app.middleware("http")
async def security_headers(request: Request, call_next):
    response = await call_next(request)
    response.headers["Cache-Control"] = "no-store"
    response.headers["X-Content-Type-Options"] = "nosniff"
    response.headers["X-Frame-Options"] = "DENY"
    response.headers["Referrer-Policy"] = "no-referrer"
    response.headers["Permissions-Policy"] = "camera=(), microphone=(), geolocation=()"
    response.headers["Content-Security-Policy"] = (
        "default-src 'self'; frame-ancestors 'none'; object-src 'none'; "
        "base-uri 'none'; form-action 'self'"
    )
    return response


async def read_json_limited(request: Request, limit: int) -> dict:
    length = request.headers.get("content-length")
    if length and (not length.isdigit() or int(length) > limit):
        raise HTTPException(413, "Request too large")
    body = bytearray()
    async for part in request.stream():
        body.extend(part)
        if len(body) > limit:
            raise HTTPException(413, "Request too large")
    try:
        value = json.loads(body)
    except (json.JSONDecodeError, UnicodeDecodeError):
        raise HTTPException(400, "Invalid JSON")
    if not isinstance(value, dict):
        raise HTTPException(400, "A JSON object is required")
    return value


def admin_authorized(request: Request) -> None:
    supplied = request.headers.get("authorization", "")
    expected = "Bearer " + os.environ["ADMIN_TOKEN"]
    if not hmac.compare_digest(supplied.encode("utf-8", errors="replace"), expected.encode("utf-8")):
        raise HTTPException(401, "Unauthorized")


def authenticated_device(request: Request) -> sqlite3.Row:
    supplied = request.headers.get("authorization", "")
    if not supplied.startswith("Bearer ") or len(supplied) > 256:
        raise HTTPException(401, "Unauthorized")
    token = supplied[7:]
    if not token:
        raise HTTPException(401, "Unauthorized")
    digest = token_digest(token, os.environ["TOKEN_PEPPER"])
    with closing(database()) as db:
        rows = db.execute("SELECT id, token_hash FROM devices").fetchall()
    for row in rows:
        if hmac.compare_digest(bytes(row["token_hash"]), digest):
            return row
    raise HTTPException(401, "Unauthorized")


@app.get("/")
def phone_app():
    return FileResponse(PHONE_DIR / "index.html", media_type="text/html")


@app.get("/app.js")
def phone_script():
    return FileResponse(PHONE_DIR / "app.js", media_type="text/javascript")


@app.get("/style.css")
def phone_style():
    return FileResponse(PHONE_DIR / "style.css", media_type="text/css")


@app.get("/healthz")
def health():
    return {"status": "ok"}


@app.post("/admin/v1/devices")
async def create_device(request: Request):
    admin_authorized(request)
    try:
        payload = DeviceCreate.model_validate(await read_json_limited(request, 4096))
    except Exception as error:
        if isinstance(error, HTTPException):
            raise error
        raise HTTPException(422, "Invalid device details")
    device_id = str(uuid4())
    token = secrets.token_urlsafe(32)
    created_at = datetime.now(timezone.utc).isoformat()
    with closing(database()) as db:
        try:
            db.execute("INSERT INTO devices(id, name, token_hash, created_at) VALUES (?, ?, ?, ?)",
                       (device_id, payload.name.strip(), token_digest(token, os.environ["TOKEN_PEPPER"]), created_at))
            db.commit()
        except sqlite3.Error:
            raise HTTPException(503, "Device could not be registered")
    return {"deviceId": device_id, "name": payload.name.strip(), "token": token,
            "createdAt": created_at, "note": "Copy the token now; it cannot be retrieved later."}


@app.delete("/admin/v1/devices/{device_id}")
def revoke_device(device_id: UUID, request: Request):
    admin_authorized(request)
    with closing(database()) as db:
        db.execute("DELETE FROM devices WHERE id = ?", (str(device_id),))
        db.commit()
    return {"revoked": True}


@app.get("/v1/snapshot")
def get_snapshot(request: Request):
    device = authenticated_device(request)
    with closing(database()) as db:
        row = db.execute("SELECT revision, body FROM snapshots WHERE device_id = ?",
                         (device["id"],)).fetchone()
    if row is None:
        snapshot = {"schemaVersion": 1, "updatedAt": datetime.now(timezone.utc).isoformat(),
                    "lessons": [], "lastHandoff": None}
        return {"revision": 0, "snapshot": snapshot}
    result = {"revision": row["revision"], "snapshot": json.loads(row["body"])}
    if len(json.dumps(result, separators=(",", ":")).encode("utf-8")) > MAX_BODY:
        raise HTTPException(503, "Stored snapshot exceeds response limit")
    return result


@app.put("/v1/snapshot")
async def put_snapshot(request: Request):
    device = authenticated_device(request)
    try:
        update = SnapshotUpdate.model_validate(await read_json_limited(request, MAX_BODY))
    except Exception as error:
        if isinstance(error, HTTPException):
            raise error
        raise HTTPException(422, "Snapshot validation failed")
    serialized = update.snapshot.model_dump_json()
    if len(serialized.encode("utf-8")) > MAX_STORED_SNAPSHOT:
        raise HTTPException(413, "Snapshot exceeds the storage limit")
    with closing(database()) as db:
        try:
            db.execute("BEGIN IMMEDIATE")
            row = db.execute("SELECT revision FROM snapshots WHERE device_id = ?",
                             (device["id"],)).fetchone()
            revision = row["revision"] if row else 0
            if revision != update.expectedRevision:
                db.rollback()
                raise HTTPException(409, detail={"message": "Revision conflict", "currentRevision": revision})
            next_revision = revision + 1
            now = datetime.now(timezone.utc).isoformat()
            db.execute("""INSERT INTO snapshots(device_id, revision, body, updated_at)
                VALUES (?, ?, ?, ?) ON CONFLICT(device_id) DO UPDATE SET
                revision=excluded.revision, body=excluded.body, updated_at=excluded.updated_at""",
                (device["id"], next_revision, serialized, now))
            db.commit()
        except HTTPException:
            raise
        except sqlite3.Error:
            db.rollback()
            raise HTTPException(503, "Snapshot could not be saved")
    return {"revision": next_revision, "updatedAt": now}


@app.exception_handler(404)
async def not_found(_request: Request, _error):
    return JSONResponse({"detail": "Not found"}, status_code=404)

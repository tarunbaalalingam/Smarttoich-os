"use strict";
const $ = (id) => document.getElementById(id);
let token = "";
let revision = 0;
let snapshot = null;

function setStatus(message, error = false) {
  $("status").textContent = message;
  $("status").classList.toggle("error", error);
}

async function api(path, options = {}) {
  const response = await fetch(path, {
    ...options,
    headers: {
      "Authorization": "Bearer " + token,
      "Content-Type": "application/json",
      ...(options.headers || {})
    },
    cache: "no-store",
    credentials: "same-origin"
  });
  const body = await response.json().catch(() => ({}));
  if (!response.ok) {
    const conflict = response.status === 409 ? "Cloud data changed. Refresh before saving." : "Request failed (" + response.status + ").";
    throw new Error(body.detail?.message || conflict);
  }
  return body;
}

function render() {
  const picker = $("lesson");
  const selected = picker.value;
  picker.replaceChildren();
  for (const lesson of snapshot.lessons) {
    const option = document.createElement("option");
    option.value = lesson.id;
    option.textContent = lesson.title;
    picker.append(option);
  }
  if (snapshot.lessons.some((item) => item.id === selected)) picker.value = selected;
  const lesson = snapshot.lessons.find((item) => item.id === picker.value);
  const list = $("notes");
  list.replaceChildren();
  if (lesson) {
    for (const note of lesson.notes) {
      const article = document.createElement("article");
      const title = document.createElement("h3");
      const body = document.createElement("p");
      title.textContent = note.title;
      body.textContent = note.body;
      article.append(title, body);
      list.append(article);
    }
  }
  const handoff = snapshot.lastHandoff;
  $("handoff").textContent = handoff
    ? handoff.lessonTitle + " · " + handoff.savedAt
    : "No handoff saved.";
  $("workspace").hidden = false;
}

async function loadSnapshot() {
  const result = await api("/v1/snapshot");
  revision = result.revision;
  snapshot = result.snapshot;
  render();
  setStatus("Connected. Cloud revision " + revision + ".");
}

$("connect").addEventListener("click", async () => {
  token = $("token").value.trim();
  if (!token) return setStatus("Enter a device token.", true);
  try {
    await loadSnapshot();
    localStorage.setItem("smarttouch-device-token", token);
  } catch (error) {
    token = "";
    setStatus(error.message, true);
  }
});

$("forget").addEventListener("click", () => {
  token = "";
  localStorage.removeItem("smarttouch-device-token");
  $("token").value = "";
  $("workspace").hidden = true;
  setStatus("Device token forgotten.");
});

$("refresh").addEventListener("click", async () => {
  try { await loadSnapshot(); } catch (error) { setStatus(error.message, true); }
});

$("save-note").addEventListener("click", async () => {
  const lesson = snapshot?.lessons.find((item) => item.id === $("lesson").value);
  const title = $("note-title").value.trim();
  const body = $("note-body").value.trim();
  if (!lesson || !title || !body) return setStatus("Choose a lesson and enter a title and note.", true);
  if (lesson.notes.length >= 100) return setStatus("This lesson has reached the note limit.", true);
  lesson.notes.push({
    id: crypto.randomUUID(),
    title,
    body,
    createdAt: new Date().toISOString()
  });
  try {
    const saved = await api("/v1/snapshot", {
      method: "PUT",
      body: JSON.stringify({ expectedRevision: revision, snapshot })
    });
    revision = saved.revision;
    $("note-title").value = "";
    $("note-body").value = "";
    render();
    setStatus("Note saved to the classroom cloud.");
  } catch (error) {
    lesson.notes.pop();
    setStatus(error.message, true);
  }
});

const remembered = localStorage.getItem("smarttouch-device-token");
if (remembered) $("token").value = remembered;

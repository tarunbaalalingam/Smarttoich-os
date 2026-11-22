#include "MemoryStore.h"
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr qint64 kMaxFileBytes = 256 * 1024;
constexpr int kMaxNotes = 100;
bool validId(const QString &id) {
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces).compare(id, Qt::CaseInsensitive) == 0;
}
QString safeText(const QString &text, int limit) {
    const QString value = text.trimmed();
    if (value.size() > limit || value.contains(QRegularExpression(QStringLiteral("[\\x00-\\x08\\x0b\\x0c\\x0e-\\x1f\\x7f]"))))
        return {};
    return value;
}
}
MemoryStore::MemoryStore(QObject *parent) : QObject(parent) {}
QString MemoryStore::lastError() const { return m_lastError; }
QString MemoryStore::lessonDirectory(const QString &id) const {
    if (!validId(id)) return {};
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/lessons");
    const QString path = base + QLatin1Char('/') + id;
    const QFileInfo info(path);
    const QString canonicalBase = QFileInfo(base).canonicalFilePath();
    if (info.isSymLink() || !info.isDir() || canonicalBase.isEmpty()
        || !info.canonicalFilePath().startsWith(canonicalBase + QDir::separator()))
        return {};
    const QFileInfo manifest(path + QStringLiteral("/manifest.json"));
    if (manifest.isSymLink() || !manifest.isFile() || manifest.size() > 64 * 1024)
        return {};
    QFile manifestFile(manifest.filePath());
    if (!manifestFile.open(QIODevice::ReadOnly))
        return {};
    const auto manifestDocument = QJsonDocument::fromJson(manifestFile.readAll());
    if (!manifestDocument.isObject()
        || manifestDocument.object().value(QStringLiteral("id")).toString() != id)
        return {};
    return path;
}
void MemoryStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error; emit lastErrorChanged();
}
bool MemoryStore::saveNote(const QString &lessonId, const QString &title, const QString &body) {
    const QString directory = lessonDirectory(lessonId);
    const QString safeTitle = safeText(title, 100);
    const QString safeBody = safeText(body, 2000);
    if (directory.isEmpty() || safeTitle.isEmpty() || safeBody.isEmpty()) {
        setError(tr("Choose a lesson and enter a title and note of up to 2,000 characters."));
        return false;
    }
    const QString path = directory + QStringLiteral("/memories.json");
    QJsonArray notes;
    QFile existing(path);
    if (existing.exists()) {
        if (QFileInfo(path).isSymLink() || existing.size() > kMaxFileBytes || !existing.open(QIODevice::ReadOnly)) {
            setError(tr("Lesson notes are missing or invalid."));
            return false;
        }
        const auto document = QJsonDocument::fromJson(existing.readAll());
        if (!document.isArray()) { setError(tr("Lesson notes are invalid.")); return false; }
        notes = document.array();
        existing.close();
    }
    if (notes.size() >= kMaxNotes) { setError(tr("This lesson has reached the 100-note limit.")); return false; }
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    notes.append(QJsonObject{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
        {QStringLiteral("title"), safeTitle}, {QStringLiteral("body"), safeBody}, {QStringLiteral("createdAt"), now}});
    const QByteArray bytes = QJsonDocument(notes).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxFileBytes) { setError(tr("Lesson notes exceed the storage limit.")); return false; }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) {
        setError(tr("Cannot save lesson note: %1").arg(output.errorString())); return false;
    }
    setError({});
    return true;
}
QVariantList MemoryStore::search(const QString &lessonId, const QString &query) {
    QVariantList results;
    const QString directory = lessonDirectory(lessonId);
    if (directory.isEmpty()) { setError(tr("Choose a valid lesson workspace.")); return results; }
    const QString path = directory + QStringLiteral("/memories.json");
    QFile file(path);
    if (!file.exists()) { setError({}); return results; }
    if (QFileInfo(path).isSymLink() || file.size() > kMaxFileBytes || !file.open(QIODevice::ReadOnly)) {
        setError(tr("Lesson notes are missing or invalid.")); return results;
    }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) { setError(tr("Lesson notes are invalid.")); return results; }
    const QString needle = query.trimmed();
    for (const auto &value : document.array()) {
        if (!value.isObject()) continue;
        const QJsonObject note = value.toObject();
        const QString title = note.value(QStringLiteral("title")).toString();
        const QString body = note.value(QStringLiteral("body")).toString();
        if (!needle.isEmpty() && !title.contains(needle, Qt::CaseInsensitive)
            && !body.contains(needle, Qt::CaseInsensitive)) continue;
        results.append(QVariantMap{{QStringLiteral("id"), note.value(QStringLiteral("id")).toString()},
            {QStringLiteral("title"), title}, {QStringLiteral("body"), body},
            {QStringLiteral("createdAt"), note.value(QStringLiteral("createdAt")).toString()}});
    }
    setError({});
    return results;
}

QVariantList MemoryStore::exportNotes(const QString &lessonId)
{
    const QString directory = lessonDirectory(lessonId);
    if (directory.isEmpty()) {
        setError(tr("Choose a valid lesson workspace."));
        return {};
    }
    const QString path = directory + QStringLiteral("/memories.json");
    QFile file(path);
    if (!file.exists()) { setError({}); return {}; }
    if (QFileInfo(path).isSymLink() || file.size() > kMaxFileBytes || !file.open(QIODevice::ReadOnly)) {
        setError(tr("Lesson notes are missing or invalid."));
        return {};
    }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) { setError(tr("Lesson notes are invalid.")); return {}; }
    setError({});
    return document.array().toVariantList();
}

bool MemoryStore::mergeNotes(const QString &lessonId, const QVariantList &incoming)
{
    const QString directory = lessonDirectory(lessonId);
    if (directory.isEmpty() || incoming.size() > kMaxNotes) {
        setError(tr("Cloud notes do not match a local lesson."));
        return false;
    }
    const QString path = directory + QStringLiteral("/memories.json");
    QMap<QString, QJsonObject> merged;
    QFile existing(path);
    if (existing.exists()) {
        if (QFileInfo(path).isSymLink() || existing.size() > kMaxFileBytes || !existing.open(QIODevice::ReadOnly)) {
            setError(tr("Local lesson notes are missing or invalid."));
            return false;
        }
        const auto document = QJsonDocument::fromJson(existing.readAll());
        existing.close();
        if (!document.isArray()) { setError(tr("Local lesson notes are invalid.")); return false; }
        for (const auto &value : document.array()) {
            if (!value.isObject()) continue;
            const QJsonObject note = value.toObject();
            const QString id = note.value(QStringLiteral("id")).toString();
            if (validId(id)) merged.insert(id, note);
        }
    }
    for (const QVariant &value : incoming) {
        const QVariantMap item = value.toMap();
        const QString id = item.value(QStringLiteral("id")).toString();
        const QString title = safeText(item.value(QStringLiteral("title")).toString(), 100);
        const QString body = safeText(item.value(QStringLiteral("body")).toString(), 2000);
        const QString createdAt = item.value(QStringLiteral("createdAt")).toString();
        if (!validId(id) || title.isEmpty() || body.isEmpty() || createdAt.isEmpty() || createdAt.size() > 40) {
            setError(tr("A cloud note has invalid data."));
            return false;
        }
        if (!merged.contains(id)) {
            merged.insert(id, QJsonObject{{QStringLiteral("id"), id}, {QStringLiteral("title"), title},
                {QStringLiteral("body"), body}, {QStringLiteral("createdAt"), createdAt}});
        }
    }
    if (merged.size() > kMaxNotes) { setError(tr("Merged notes exceed the 100-note limit.")); return false; }
    QJsonArray notes;
    for (const QJsonObject &note : merged) notes.append(note);
    const QByteArray bytes = QJsonDocument(notes).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxFileBytes) { setError(tr("Merged notes exceed the storage limit.")); return false; }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) {
        setError(tr("Cannot merge cloud notes: %1").arg(output.errorString()));
        return false;
    }
    setError({});
    return true;
}

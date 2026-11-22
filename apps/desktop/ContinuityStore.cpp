#include "ContinuityStore.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace { constexpr qint64 kMaximumHandoffBytes = 8 * 1024 * 1024; }
ContinuityStore::ContinuityStore(QObject *parent) : QObject(parent) { refresh(); }
QString ContinuityStore::lastError() const { return m_lastError; }
QString ContinuityStore::lastHandoffTitle() const { return m_title; }
QString ContinuityStore::lastHandoffTime() const { return m_time; }
QString ContinuityStore::filePath() const {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/continuity/last-handoff.json");
}
void ContinuityStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error; emit stateChanged();
}
bool ContinuityStore::validLesson(const QString &id, QString *title) const {
    const QUuid uuid(id);
    if (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != id) return false;
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/lessons");
    const QString dir = base + QLatin1Char('/') + id;
    const QFileInfo info(dir);
    const QString canonicalBase = QFileInfo(base).canonicalFilePath();
    if (info.isSymLink() || !info.isDir() || canonicalBase.isEmpty()
        || !info.canonicalFilePath().startsWith(canonicalBase + QDir::separator())) return false;
    const QFileInfo manifestInfo(dir + QStringLiteral("/manifest.json"));
    if (manifestInfo.isSymLink() || !manifestInfo.isFile() || manifestInfo.size() > 64 * 1024) return false;
    QFile file(manifestInfo.filePath());
    if (!file.open(QIODevice::ReadOnly)) return false;
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() || document.object().value(QStringLiteral("id")).toString() != id) return false;
    *title = document.object().value(QStringLiteral("title")).toString();
    return !title->trimmed().isEmpty();
}
bool ContinuityStore::saveHandoff(const QString &lessonId, const QVariantList &strokes) {
    QString lessonTitle;
    if (!validLesson(lessonId, &lessonTitle) || strokes.size() > 2000) {
        setError(tr("Choose a valid lesson and a supported whiteboard state."));
        return false;
    }
    const QJsonArray strokeArray = QJsonArray::fromVariantList(strokes);
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    const QJsonObject object{{QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("lessonId"), lessonId}, {QStringLiteral("lessonTitle"), lessonTitle},
        {QStringLiteral("savedAt"), now}, {QStringLiteral("strokes"), strokeArray}};
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaximumHandoffBytes) {
        setError(tr("The handoff is too large to save."));
        return false;
    }
    const QFileInfo oldInfo(filePath());
    if (oldInfo.isSymLink()) { setError(tr("The handoff location is not safe.")); return false; }
    if (!QDir().mkpath(QFileInfo(filePath()).absolutePath())) {
        setError(tr("Cannot create the local continuity folder."));
        return false;
    }
    QSaveFile file(filePath());
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        setError(tr("Cannot save handoff: %1").arg(file.errorString()));
        return false;
    }
    setError({});
    refresh();
    return true;
}
QVariantMap ContinuityStore::loadHandoff() {
    QFile file(filePath());
    const QFileInfo info(filePath());
    if (!info.exists()) { setError({}); return {}; }
    if (info.isSymLink() || !info.isFile() || info.size() <= 0 || info.size() > kMaximumHandoffBytes
        || !file.open(QIODevice::ReadOnly)) {
        setError(tr("The saved handoff is missing or invalid."));
        return {};
    }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) { setError(tr("The saved handoff is invalid.")); return {}; }
    const QJsonObject object = document.object();
    const QString id = object.value(QStringLiteral("lessonId")).toString();
    QString title;
    const QJsonValue strokesValue = object.value(QStringLiteral("strokes"));
    if (!validLesson(id, &title) || !strokesValue.isArray()
        || strokesValue.toArray().size() > 2000) {
        setError(tr("The saved handoff refers to missing or invalid lesson data."));
        return {};
    }
    setError({});
    return {{QStringLiteral("lessonId"), id},
        {QStringLiteral("lessonTitle"), title},
        {QStringLiteral("savedAt"), object.value(QStringLiteral("savedAt")).toString()},
        {QStringLiteral("strokes"), strokesValue.toArray().toVariantList()}};
}
void ContinuityStore::refresh() {
    QFile file(filePath());
    const QFileInfo info(filePath());
    if (!info.exists()) { m_title.clear(); m_time.clear(); emit stateChanged(); return; }
    if (info.isSymLink() || !info.isFile() || info.size() > kMaximumHandoffBytes
        || !file.open(QIODevice::ReadOnly)) { m_title.clear(); m_time.clear(); emit stateChanged(); return; }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject()) { m_title.clear(); m_time.clear(); emit stateChanged(); return; }
    const QJsonObject object = document.object();
    QString title;
    if (!validLesson(object.value(QStringLiteral("lessonId")).toString(), &title)) {
        m_title.clear(); m_time.clear(); emit stateChanged(); return;
    }
    m_title = title;
    m_time = object.value(QStringLiteral("savedAt")).toString();
    emit stateChanged();
}

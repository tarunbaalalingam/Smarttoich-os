#include "LessonStore.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr qint64 kMaximumManifestBytes = 64 * 1024;
constexpr qsizetype kMaximumTitleLength = 80;
QString normalizedTitle(const QString &title)
{
    const QString value = title.trimmed();
    if (value.isEmpty() || value.size() > kMaximumTitleLength
        || value.contains(QRegularExpression(QStringLiteral("[\\x00-\\x1f\\x7f]"))))
        return {};
    return value;
}
bool validId(const QString &id)
{
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces).compare(id, Qt::CaseInsensitive) == 0;
}
}

LessonStore::LessonStore(QObject *parent) : QObject(parent) { refresh(); }
QVariantList LessonStore::lessons() const { return m_lessons; }
QString LessonStore::lastError() const { return m_lastError; }
QString LessonStore::rootPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/lessons");
}
QString LessonStore::manifestPath(const QString &id) const
{
    return rootPath() + QLatin1Char('/') + id + QStringLiteral("/manifest.json");
}
bool LessonStore::validateTitle(const QString &title, QString *result)
{
    *result = normalizedTitle(title);
    if (result->isEmpty()) {
        setError(tr("Lesson names must be 1 to 80 characters and cannot contain control characters."));
        return false;
    }
    return true;
}
bool LessonStore::writeManifest(const QJsonObject &manifest, const QString &path)
{
    const QByteArray bytes = QJsonDocument(manifest).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaximumManifestBytes) {
        setError(tr("Lesson metadata is too large."));
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(tr("Cannot save lesson: %1").arg(file.errorString()));
        return false;
    }
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        setError(tr("Cannot finish saving lesson: %1").arg(file.errorString()));
        return false;
    }
    return true;
}
void LessonStore::setError(const QString &error)
{
    if (m_lastError == error) return;
    m_lastError = error;
    emit lastErrorChanged();
}
bool LessonStore::createLesson(const QString &title)
{
    QString safeTitle;
    if (!validateTitle(title, &safeTitle)) return false;
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty() || !QDir().mkpath(base + QStringLiteral("/lessons"))) {
        setError(tr("Cannot create the local lesson folder."));
        return false;
    }
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString directoryPath = rootPath() + QLatin1Char('/') + id;
    if (!QDir().mkpath(directoryPath)) {
        setError(tr("Cannot create the lesson workspace."));
        return false;
    }
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    const QJsonObject manifest{
        {QStringLiteral("schemaVersion"), 1}, {QStringLiteral("id"), id},
        {QStringLiteral("title"), safeTitle}, {QStringLiteral("createdAt"), now},
        {QStringLiteral("updatedAt"), now}
    };
    if (!writeManifest(manifest, manifestPath(id))) {
        QDir(directoryPath).removeRecursively();
        return false;
    }
    setError({});
    refresh();
    return true;
}
bool LessonStore::renameLesson(const QString &id, const QString &title)
{
    QString safeTitle;
    if (!validId(id)) {
        setError(tr("Invalid lesson identifier."));
        return false;
    }
    if (!validateTitle(title, &safeTitle)) return false;
    const QString path = manifestPath(id);
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isFile() || info.size() > kMaximumManifestBytes) {
        setError(tr("Lesson metadata is missing or invalid."));
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(tr("Cannot read lesson metadata: %1").arg(file.errorString()));
        return false;
    }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() || document.object().value(QStringLiteral("id")).toString() != id) {
        setError(tr("Lesson metadata is invalid."));
        return false;
    }
    file.close();
    QJsonObject manifest = document.object();
    manifest.insert(QStringLiteral("title"), safeTitle);
    manifest.insert(QStringLiteral("updatedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    if (!writeManifest(manifest, path)) return false;
    setError({});
    refresh();
    return true;
}
void LessonStore::refresh()
{
    QVariantList entries;
    const QString path = rootPath();
    QDir directory(path);
    if (!directory.exists()) {
        m_lessons = {};
        emit lessonsChanged();
        setError({});
        return;
    }
    const QString rootCanonical = QFileInfo(path).canonicalFilePath();
    const QFileInfoList dirs = directory.entryInfoList(
        QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Name);
    for (const QFileInfo &entry : dirs) {
        const QString id = entry.fileName();
        if (!validId(id) || entry.isSymLink()) continue;
        const QString canonical = entry.canonicalFilePath();
        if (rootCanonical.isEmpty() || !canonical.startsWith(rootCanonical + QDir::separator())) continue;
        const QString filePath = entry.filePath() + QStringLiteral("/manifest.json");
        const QFileInfo info(filePath);
        if (info.isSymLink() || !info.isFile() || info.size() <= 0 || info.size() > kMaximumManifestBytes)
            continue;
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) continue;
        const auto document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject()) continue;
        const QJsonObject object = document.object();
        const QString title = normalizedTitle(object.value(QStringLiteral("title")).toString());
        if (object.value(QStringLiteral("id")).toString() != id || title.isEmpty()) continue;
        entries.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("title"), title},
            {QStringLiteral("updatedAt"), object.value(QStringLiteral("updatedAt")).toString()}});
    }
    m_lessons = entries;
    emit lessonsChanged();
    setError({});
}

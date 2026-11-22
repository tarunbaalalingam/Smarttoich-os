#include "OriginalityStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QUuid>
namespace { constexpr qint64 kMaxBytes = 256 * 1024; constexpr int kMaxEntries = 200; }
OriginalityStore::OriginalityStore(QObject *parent) : QObject(parent) {}
QVariantList OriginalityStore::sources() const { return m_sources; }
QVariantList OriginalityStore::revisions() const { return m_revisions; }
QString OriginalityStore::lastError() const { return m_lastError; }
QString OriginalityStore::recordPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/originality/") + m_lessonId + QStringLiteral(".json");
}
bool OriginalityStore::load(const QString &lessonId)
{
    const QUuid id = QUuid::fromString(lessonId);
    if (id.isNull()) {
        m_lessonId.clear(); m_sources.clear(); m_revisions.clear(); m_lastError.clear();
        emit recordsChanged(); return lessonId.isEmpty();
    }
    m_lessonId = id.toString(QUuid::WithoutBraces);
    QFile file(recordPath());
    if (!file.exists()) {
        m_sources.clear(); m_revisions.clear(); m_lastError.clear(); emit recordsChanged(); return true;
    }
    if (!file.open(QIODevice::ReadOnly) || file.size() > kMaxBytes) {
        m_lastError = tr("Originality records could not be read safely.");
        emit recordsChanged(); return false;
    }
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        m_lastError = tr("Originality record file is invalid.");
        emit recordsChanged(); return false;
    }
    const auto object = document.object();
    const auto sourceArray = object.value(QStringLiteral("sources")).toArray();
    const auto revisionArray = object.value(QStringLiteral("revisions")).toArray();
    if (sourceArray.size() > kMaxEntries || revisionArray.size() > kMaxEntries) {
        m_lastError = tr("Originality record limit exceeded.");
        emit recordsChanged(); return false;
    }
    m_sources.clear(); m_revisions.clear();
    for (const auto &value : sourceArray) if (value.isObject()) m_sources.append(value.toObject().toVariantMap());
    for (const auto &value : revisionArray) if (value.isObject()) m_revisions.append(value.toObject().toVariantMap());
    m_lastError.clear(); emit recordsChanged(); return true;
}
bool OriginalityStore::persist(const QJsonArray &sources, const QJsonArray &revisions)
{
    if (m_lessonId.isEmpty()) { m_lastError = tr("Select a lesson first."); return false; }
    QDir().mkpath(QFileInfo(recordPath()).absolutePath());
    QSaveFile file(recordPath());
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("lessonId"), m_lessonId);
    root.insert(QStringLiteral("sources"), sources);
    root.insert(QStringLiteral("revisions"), revisions);
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxBytes || !file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        m_lastError = tr("Originality records could not be saved.");
        return false;
    }
    return load(m_lessonId);
}
bool OriginalityStore::addSource(const QString &requestedTitle, const QString &requestedCreator, const QString &requestedUrl)
{
    const QString title = requestedTitle.trimmed(), creator = requestedCreator.trimmed(), link = requestedUrl.trimmed();
    const QUrl url(link);
    if (title.isEmpty() || title.size() > 160 || creator.size() > 120 || link.size() > 512
        || (!link.isEmpty() && (!url.isValid() || (url.scheme() != QStringLiteral("https") && url.scheme() != QStringLiteral("http"))
            || url.host().isEmpty() || !url.userName().isEmpty() || !url.password().isEmpty()))
        || m_sources.size() >= kMaxEntries) {
        m_lastError = tr("Enter a title, an optional HTTP(S) link without credentials, and keep within the 200-source limit.");
        emit recordsChanged(); return false;
    }
    QJsonArray sources;
    for (const auto &row : m_sources) sources.append(QJsonObject::fromVariantMap(row.toMap()));
    QJsonArray revisions;
    for (const auto &row : m_revisions) revisions.append(QJsonObject::fromVariantMap(row.toMap()));
    QJsonObject item{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                     {QStringLiteral("title"), title}, {QStringLiteral("creator"), creator},
                     {QStringLiteral("url"), link},
                     {QStringLiteral("date"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}};
    sources.append(item);
    return persist(sources, revisions);
}
bool OriginalityStore::addRevision(const QString &requestedNote)
{
    const QString note = requestedNote.trimmed();
    if (note.isEmpty() || note.size() > 240 || m_revisions.size() >= kMaxEntries) {
        m_lastError = tr("Enter a revision note up to 240 characters and keep within the 200-entry limit.");
        emit recordsChanged(); return false;
    }
    QJsonArray sources;
    for (const auto &row : m_sources) sources.append(QJsonObject::fromVariantMap(row.toMap()));
    QJsonArray revisions;
    for (const auto &row : m_revisions) revisions.append(QJsonObject::fromVariantMap(row.toMap()));
    revisions.append(QJsonObject{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                                 {QStringLiteral("note"), note},
                                 {QStringLiteral("date"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}});
    return persist(sources, revisions);
}

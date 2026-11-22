#include "TransferStore.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr qint64 kMaxBundleBytes = 8 * 1024 * 1024;
constexpr int kMaxNotes = 100;
QString cleanText(const QString &text, int limit, bool multiline) {
    const QString value = text.trimmed();
    if (value.size() > limit) return {};
    for (QChar ch : value) {
        if (ch.category() == QChar::Other_Control && !(multiline && (ch == QLatin1Char('\n') || ch == QLatin1Char('\t'))))
            return {};
    }
    return value;
}
}
TransferStore::TransferStore(QObject *parent) : QObject(parent) {}
QString TransferStore::lastError() const { return m_lastError; }
void TransferStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error;
    emit lastErrorChanged();
}
bool TransferStore::writeBundleFile(const QString &path, const QByteArray &bytes) {
    const QFileInfo info(path);
    if (info.isSymLink() || !QDir().mkpath(info.absolutePath())) {
        setError(tr("Cannot prepare the bundle destination."));
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        setError(tr("Cannot safely export lesson bundle: %1").arg(file.errorString()));
        return false;
    }
    return true;
}
bool TransferStore::exportBundle(const QUrl &destination, const QString &title, const QVariantList &notes) {
    if (!destination.isLocalFile() || destination.toLocalFile().isEmpty()
        || QFileInfo(destination.toLocalFile()).suffix().compare(QStringLiteral("stlesson"), Qt::CaseInsensitive) != 0) {
        setError(tr("Choose a local .stlesson destination."));
        return false;
    }
    const QString safeTitle = cleanText(title, 80, false);
    if (safeTitle.isEmpty() || notes.size() > kMaxNotes) {
        setError(tr("The lesson title or note count is invalid."));
        return false;
    }
    QJsonArray cleanNotes;
    for (const QVariant &value : notes) {
        const QVariantMap note = value.toMap();
        const QString noteTitle = cleanText(note.value(QStringLiteral("title")).toString(), 100, false);
        const QString body = cleanText(note.value(QStringLiteral("body")).toString(), 2000, true);
        if (noteTitle.isEmpty() || body.isEmpty()) {
            setError(tr("A lesson note is invalid."));
            return false;
        }
        cleanNotes.append(QJsonObject{{QStringLiteral("title"), noteTitle},
            {QStringLiteral("body"), body},
            {QStringLiteral("createdAt"), note.value(QStringLiteral("createdAt")).toString()}});
    }
    const QJsonObject bundle{{QStringLiteral("format"), QStringLiteral("smarttouch.lesson")},
        {QStringLiteral("formatVersion"), 1}, {QStringLiteral("exportedAt"),
        QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {QStringLiteral("title"), safeTitle}, {QStringLiteral("notes"), cleanNotes}};
    const QByteArray bytes = QJsonDocument(bundle).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxBundleBytes) {
        setError(tr("Lesson bundle exceeds the 8 MiB limit."));
        return false;
    }
    if (!writeBundleFile(destination.toLocalFile(), bytes)) return false;
    setError({});
    return true;
}
QVariantMap TransferStore::importBundle(const QUrl &source) {
    if (!source.isLocalFile()) {
        setError(tr("Choose a lesson bundle stored on this device."));
        return {};
    }
    const QString path = source.toLocalFile();
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isFile()
        || info.suffix().compare(QStringLiteral("stlesson"), Qt::CaseInsensitive) != 0
        || info.size() <= 0 || info.size() > kMaxBundleBytes) {
        setError(tr("Choose a valid .stlesson bundle no larger than 8 MiB."));
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(tr("Cannot read the lesson bundle."));
        return {};
    }
    const QByteArray raw = file.read(kMaxBundleBytes + 1);
    if (raw.size() > kMaxBundleBytes) { setError(tr("Lesson bundle exceeds the 8 MiB limit.")); return {}; }
    const auto document = QJsonDocument::fromJson(raw);
    if (!document.isObject()) { setError(tr("Lesson bundle is invalid JSON.")); return {}; }
    const QJsonObject bundle = document.object();
    if (bundle.value(QStringLiteral("format")).toString() != QStringLiteral("smarttouch.lesson")
        || bundle.value(QStringLiteral("formatVersion")).toInt() != 1
        || !bundle.value(QStringLiteral("notes")).isArray()) {
        setError(tr("This lesson bundle format is not supported."));
        return {};
    }
    const QString title = cleanText(bundle.value(QStringLiteral("title")).toString(), 80, false);
    const QJsonArray notes = bundle.value(QStringLiteral("notes")).toArray();
    if (title.isEmpty() || notes.size() > kMaxNotes) {
        setError(tr("Lesson bundle title or note count is invalid."));
        return {};
    }
    QJsonArray importedNotes;
    for (const auto &value : notes) {
        if (!value.isObject()) { setError(tr("A bundled note is invalid.")); return {}; }
        const QJsonObject note = value.toObject();
        const QString noteTitle = cleanText(note.value(QStringLiteral("title")).toString(), 100, false);
        const QString body = cleanText(note.value(QStringLiteral("body")).toString(), 2000, true);
        if (noteTitle.isEmpty() || body.isEmpty()) { setError(tr("A bundled note is invalid.")); return {}; }
        importedNotes.append(QJsonObject{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
            {QStringLiteral("title"), noteTitle}, {QStringLiteral("body"), body},
            {QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}});
    }
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString lessonsRoot = appData + QStringLiteral("/lessons");
    if (appData.isEmpty() || !QDir().mkpath(lessonsRoot) || QFileInfo(lessonsRoot).isSymLink()) {
        setError(tr("Cannot prepare local lesson storage."));
        return {};
    }
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString directory = lessonsRoot + QLatin1Char('/') + id;
    if (!QDir().mkdir(directory)) { setError(tr("Cannot create imported lesson workspace.")); return {}; }
    const QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    const QByteArray manifest = QJsonDocument(QJsonObject{{QStringLiteral("schemaVersion"),1},
        {QStringLiteral("id"),id},{QStringLiteral("title"),title},
        {QStringLiteral("createdAt"),now},{QStringLiteral("updatedAt"),now}}).toJson(QJsonDocument::Compact);
    const QByteArray memories = QJsonDocument(importedNotes).toJson(QJsonDocument::Compact);
    QSaveFile manifestFile(directory + QStringLiteral("/manifest.json"));
    QSaveFile memoriesFile(directory + QStringLiteral("/memories.json"));
    const bool savedManifest = manifestFile.open(QIODevice::WriteOnly)
        && manifestFile.write(manifest) == manifest.size() && manifestFile.commit();
    const bool savedNotes = savedManifest && memoriesFile.open(QIODevice::WriteOnly)
        && memoriesFile.write(memories) == memories.size() && memoriesFile.commit();
    if (!savedNotes) {
        manifestFile.cancelWriting();
        memoriesFile.cancelWriting();
        QDir(directory).removeRecursively();
        setError(tr("Cannot safely finish importing this lesson."));
        return {};
    }
    setError({});
    return {{QStringLiteral("id"),id},{QStringLiteral("title"),title}};
}

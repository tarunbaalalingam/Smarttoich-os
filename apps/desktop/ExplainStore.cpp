#include "ExplainStore.h"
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
constexpr qint64 kMaxBytes = 256 * 1024;
constexpr int kMaxSteps = 50;
QString boundedText(const QString &text, int limit) {
    const QString value = text.trimmed();
    if (value.size() > limit
        || value.contains(QRegularExpression(QStringLiteral("[\\x00-\\x08\\x0b\\x0c\\x0e-\\x1f\\x7f]"))))
        return {};
    return value;
}
bool validUuid(const QString &value) {
    const QUuid id(value);
    return !id.isNull() && id.toString(QUuid::WithoutBraces).compare(value, Qt::CaseInsensitive) == 0;
}
}
ExplainStore::ExplainStore(QObject *parent) : QObject(parent) {}
QVariantList ExplainStore::steps() const { return m_steps; }
QString ExplainStore::lastError() const { return m_lastError; }
QString ExplainStore::lessonDirectory(const QString &lessonId) const {
    if (!validUuid(lessonId)) return {};
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/lessons");
    const QString path = base + QLatin1Char('/') + lessonId;
    const QFileInfo info(path);
    const QString canonicalBase = QFileInfo(base).canonicalFilePath();
    if (info.isSymLink() || !info.isDir() || canonicalBase.isEmpty()
        || !info.canonicalFilePath().startsWith(canonicalBase + QDir::separator())) return {};
    const QFileInfo manifest(path + QStringLiteral("/manifest.json"));
    if (manifest.isSymLink() || !manifest.isFile() || manifest.size() > 64 * 1024) return {};
    QFile file(manifest.filePath());
    if (!file.open(QIODevice::ReadOnly)) return {};
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() || document.object().value(QStringLiteral("id")).toString() != lessonId) return {};
    return path;
}
void ExplainStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error;
    emit stateChanged();
}
bool ExplainStore::readSteps(const QString &lessonId, QJsonArray *steps) const {
    const QString directory = lessonDirectory(lessonId);
    if (directory.isEmpty()) return false;
    const QString path = directory + QStringLiteral("/explanations.json");
    QFile file(path);
    if (!file.exists()) { *steps = {}; return true; }
    if (QFileInfo(path).isSymLink() || file.size() > kMaxBytes || !file.open(QIODevice::ReadOnly)) return false;
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray() || document.array().size() > kMaxSteps) return false;
    *steps = document.array();
    return true;
}
bool ExplainStore::loadSteps(const QString &lessonId) {
    QJsonArray records;
    if (!readSteps(lessonId, &records)) {
        m_steps = {};
        setError(tr("Cannot load explanation steps for this lesson."));
        emit stateChanged();
        return false;
    }
    m_steps.clear();
    for (const auto &value : records) {
        if (!value.isObject()) continue;
        const QJsonObject object = value.toObject();
        const QString id = object.value(QStringLiteral("id")).toString();
        const QString title = boundedText(object.value(QStringLiteral("title")).toString(), 100);
        const QString prompt = boundedText(object.value(QStringLiteral("prompt")).toString(), 200);
        const QString body = boundedText(object.value(QStringLiteral("body")).toString(), 2000);
        if (!validUuid(id) || title.isEmpty() || body.isEmpty()) continue;
        m_steps.append(QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("title"), title},
            {QStringLiteral("prompt"), prompt}, {QStringLiteral("body"), body}});
    }
    setError({});
    emit stateChanged();
    return true;
}
bool ExplainStore::addStep(const QString &lessonId, const QString &title,
                           const QString &prompt, const QString &body) {
    const QString directory = lessonDirectory(lessonId);
    const QString safeTitle = boundedText(title, 100);
    const QString safePrompt = boundedText(prompt, 200);
    const QString safeBody = boundedText(body, 2000);
    if (directory.isEmpty() || safeTitle.isEmpty() || safeBody.isEmpty()) {
        setError(tr("Choose a lesson and enter a title and explanation."));
        return false;
    }
    QJsonArray records;
    if (!readSteps(lessonId, &records)) {
        setError(tr("Existing explanation steps are invalid."));
        return false;
    }
    if (records.size() >= kMaxSteps) {
        setError(tr("A lesson can contain at most 50 explanation steps."));
        return false;
    }
    records.append(QJsonObject{{QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
        {QStringLiteral("title"), safeTitle}, {QStringLiteral("prompt"), safePrompt},
        {QStringLiteral("body"), safeBody},
        {QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}});
    const QByteArray bytes = QJsonDocument(records).toJson(QJsonDocument::Compact);
    if (bytes.size() > kMaxBytes) {
        setError(tr("Explanation content exceeds the storage limit."));
        return false;
    }
    QSaveFile file(directory + QStringLiteral("/explanations.json"));
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        setError(tr("Cannot safely save explanation steps: %1").arg(file.errorString()));
        return false;
    }
    setError({});
    return loadSteps(lessonId);
}

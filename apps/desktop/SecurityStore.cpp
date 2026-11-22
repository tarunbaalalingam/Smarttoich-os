#include "SecurityStore.h"
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QUuid>
namespace {
constexpr int kIterations = 180000;
QByteArray randomSalt()
{
    QByteArray salt;
    salt.resize(16);
    auto *generator = QRandomGenerator::system();
    for (int offset = 0; offset < salt.size(); offset += 4) {
        const quint32 value = generator->generate();
        for (int byte = 0; byte < 4; ++byte)
            salt[offset + byte] = static_cast<char>((value >> (byte * 8)) & 0xff);
    }
    return salt;
}
QByteArray digest(const QString &passphrase, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, passphrase.toUtf8(),
                                              salt, kIterations, 32);
}
}
SecurityStore::SecurityStore(QObject *parent) : QObject(parent)
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(directory);
    m_filePath = directory + QStringLiteral("/profiles.json");
    refresh();
}
SecurityStore::~SecurityStore() = default;
QVariantList SecurityStore::profiles() const { return m_profiles; }
QString SecurityStore::lastError() const { return m_lastError; }
bool SecurityStore::load()
{
    QFile file(m_filePath);
    if (!file.exists()) { m_profiles.clear(); return true; }
    if (!file.open(QIODevice::ReadOnly) || file.size() > 32768) {
        m_lastError = tr("Profile data could not be read safely.");
        return false;
    }
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isArray() || document.array().size() > 24) {
        m_lastError = tr("Profile data is invalid or exceeds its size limit.");
        return false;
    }
    QVariantList profiles;
    for (const auto &value : document.array()) {
        if (!value.isObject()) continue;
        const auto object = value.toObject();
        profiles.append(QVariantMap{{QStringLiteral("id"), object.value(QStringLiteral("id")).toString()},
                                    {QStringLiteral("name"), object.value(QStringLiteral("name")).toString()},
                                    {QStringLiteral("role"), object.value(QStringLiteral("role")).toString()}});
    }
    m_profiles = profiles;
    m_lastError.clear();
    return true;
}
bool SecurityStore::save(const QJsonArray &entries)
{
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(entries).toJson(QJsonDocument::Compact)) < 0
        || !file.commit()) {
        m_lastError = tr("Profile changes could not be saved.");
        return false;
    }
    QFile::setPermissions(m_filePath, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return true;
}
void SecurityStore::refresh()
{
    load();
    emit profilesChanged();
}
bool SecurityStore::addProfile(const QString &requestedName, const QString &role, const QString &passphrase)
{
    const QString name = requestedName.trimmed();
    if (name.isEmpty() || name.size() > 64 || (role != QStringLiteral("teacher") && role != QStringLiteral("student"))
        || passphrase.size() < 10 || passphrase.size() > 128) {
        m_lastError = tr("Use a name up to 64 characters, a valid role, and a passphrase between 10 and 128 characters.");
        emit profilesChanged();
        return false;
    }
    QFile file(m_filePath);
    QJsonArray entries;
    if (file.exists()) {
        if (!file.open(QIODevice::ReadOnly) || file.size() > 32768) {
            m_lastError = tr("Profile data could not be read safely.");
            emit profilesChanged();
            return false;
        }
        QJsonParseError error;
        const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isArray() || doc.array().size() >= 24) {
            m_lastError = tr("Profile data is invalid or the 24-profile limit was reached.");
            emit profilesChanged();
            return false;
        }
        entries = doc.array();
    }
    const QByteArray salt = randomSalt();
    QJsonObject item;
    item.insert(QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    item.insert(QStringLiteral("name"), name);
    item.insert(QStringLiteral("role"), role);
    item.insert(QStringLiteral("kdf"), QStringLiteral("pbkdf2-sha256"));
    item.insert(QStringLiteral("iterations"), kIterations);
    item.insert(QStringLiteral("salt"), QString::fromLatin1(salt.toBase64()));
    item.insert(QStringLiteral("digest"), QString::fromLatin1(digest(passphrase, salt).toBase64()));
    entries.append(item);
    if (!save(entries)) { emit profilesChanged(); return false; }
    return load();
}
bool SecurityStore::removeProfile(const QString &id)
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 32768) {
        m_lastError = tr("Profile data could not be read safely.");
        emit profilesChanged();
        return false;
    }
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isArray()) {
        m_lastError = tr("Profile data is invalid.");
        emit profilesChanged();
        return false;
    }
    QJsonArray kept;
    bool removed = false;
    for (const auto &value : doc.array()) {
        if (!value.isObject()) continue;
        if (value.toObject().value(QStringLiteral("id")).toString() == id) removed = true;
        else kept.append(value);
    }
    if (!removed) { m_lastError = tr("Profile was not found."); emit profilesChanged(); return false; }
    if (!save(kept)) { emit profilesChanged(); return false; }
    return load();
}

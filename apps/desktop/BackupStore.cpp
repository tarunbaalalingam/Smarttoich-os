#include "BackupStore.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCryptographicHash>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>
#include <QUuid>
#include <openssl/evp.h>
#include <openssl/rand.h>

namespace {
constexpr int kIterations = 300000;
constexpr qint64 kMaxFile = 32 * 1024 * 1024;
constexpr qint64 kMaxTotal = 256 * 1024 * 1024;
constexpr int kMaxFiles = 1024;
QByteArray derive(const QString &passphrase, const QByteArray &salt, int iterations)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, passphrase.toUtf8(), salt, iterations, 32);
}
bool crypt(const QByteArray &input, const QByteArray &key, bool encrypt, QByteArray *output, const QByteArray &aad = {})
{
    if (encrypt) {
        QByteArray nonce(12, Qt::Uninitialized);
        if (RAND_bytes(reinterpret_cast<unsigned char *>(nonce.data()), static_cast<int>(nonce.size())) != 1) return false;
        EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
        if (!ctx) return false;
        QByteArray ciphertext(input.size() + 16, Qt::Uninitialized);
        int written = 0, finalWritten = 0, aadWritten = 0;
        bool ok = EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1
            && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(nonce.size()), nullptr) == 1
            && EVP_EncryptInit_ex(ctx, nullptr, nullptr,
                reinterpret_cast<const unsigned char *>(key.constData()),
                reinterpret_cast<const unsigned char *>(nonce.constData())) == 1;
        if (ok && !aad.isEmpty())
            ok = EVP_EncryptUpdate(ctx, nullptr, &aadWritten,
                reinterpret_cast<const unsigned char *>(aad.constData()), static_cast<int>(aad.size())) == 1;
        ok = ok && EVP_EncryptUpdate(ctx, reinterpret_cast<unsigned char *>(ciphertext.data()), &written,
                reinterpret_cast<const unsigned char *>(input.constData()), static_cast<int>(input.size())) == 1
            && EVP_EncryptFinal_ex(ctx, reinterpret_cast<unsigned char *>(ciphertext.data()) + written, &finalWritten) == 1;
        QByteArray tag(16, Qt::Uninitialized);
        ok = ok && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, static_cast<int>(tag.size()), tag.data()) == 1;
        EVP_CIPHER_CTX_free(ctx);
        if (!ok) return false;
        ciphertext.resize(written + finalWritten);
        *output = nonce + ciphertext + tag;
        return true;
    }
    if (input.size() < 28) return false;
    const QByteArray nonce = input.left(12), tag = input.right(16), ciphertext = input.mid(12, input.size() - 28);
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return false;
    QByteArray plain(ciphertext.size() + 16, Qt::Uninitialized);
    int written = 0, finalWritten = 0, aadWritten = 0;
    bool ok = EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) == 1
        && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, static_cast<int>(nonce.size()), nullptr) == 1
        && EVP_DecryptInit_ex(ctx, nullptr, nullptr,
            reinterpret_cast<const unsigned char *>(key.constData()),
            reinterpret_cast<const unsigned char *>(nonce.constData())) == 1;
    if (ok && !aad.isEmpty())
        ok = EVP_DecryptUpdate(ctx, nullptr, &aadWritten,
            reinterpret_cast<const unsigned char *>(aad.constData()), static_cast<int>(aad.size())) == 1;
    ok = ok && EVP_DecryptUpdate(ctx, reinterpret_cast<unsigned char *>(plain.data()), &written,
            reinterpret_cast<const unsigned char *>(ciphertext.constData()), static_cast<int>(ciphertext.size())) == 1
        && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, static_cast<int>(tag.size()), const_cast<char *>(tag.constData())) == 1
        && EVP_DecryptFinal_ex(ctx, reinterpret_cast<unsigned char *>(plain.data()) + written, &finalWritten) == 1;
    EVP_CIPHER_CTX_free(ctx);
    if (!ok) return false;
    plain.resize(written + finalWritten);
    *output = plain;
    return true;
}
bool writeAtomic(const QString &path, const QByteArray &bytes)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
bool safeRelativePath(const QString &path)
{
    if (path.isEmpty() || path.startsWith(QLatin1Char('/')) || path.contains(QLatin1Char('\\')) || path.contains(QChar::Null))
        return false;
    const QString clean = QDir::cleanPath(path);
    return clean == path && clean != QStringLiteral(".") && !clean.startsWith(QStringLiteral("../"))
        && !clean.contains(QStringLiteral("/../"));
}
}
BackupStore::BackupStore(QObject *parent) : QObject(parent) {}
QString BackupStore::status() const { return m_status; }
QString BackupStore::lastError() const { return m_lastError; }
void BackupStore::fail(const QString &message) { m_lastError = message; m_status.clear(); emit stateChanged(); }
bool BackupStore::createBackup(const QString &targetFolder, const QString &passphrase)
{
    m_lastError.clear();
    if (passphrase.size() < 12 || passphrase.size() > 128) { fail(tr("Use a backup passphrase between 12 and 128 characters.")); return false; }
    const QString target = QDir(targetFolder).absolutePath();
    if (!QDir(target).exists()) { fail(tr("Choose an existing destination folder.")); return false; }
    const QString source = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString backupPath = target + QStringLiteral("/SmartTouchBackup-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(backupPath + QStringLiteral("/files"))) { fail(tr("Could not create the backup folder.")); return false; }
    QByteArray salt(16, Qt::Uninitialized);
    if (RAND_bytes(reinterpret_cast<unsigned char *>(salt.data()), salt.size()) != 1) { fail(tr("Secure random generation failed.")); return false; }
    const QByteArray key = derive(passphrase, salt, kIterations);
    QJsonObject metadata{{QStringLiteral("version"), 1}, {QStringLiteral("kdf"), QStringLiteral("PBKDF2-SHA256")},
                         {QStringLiteral("iterations"), kIterations}, {QStringLiteral("salt"), QString::fromLatin1(salt.toBase64())}};
    if (!writeAtomic(backupPath + QStringLiteral("/metadata.json"), QJsonDocument(metadata).toJson(QJsonDocument::Compact))) {
        fail(tr("Could not write backup metadata.")); return false;
    }
    QJsonArray manifest;
    qint64 total = 0; int count = 0;
    QDirIterator it(source, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QFileInfo info(path);
        if (info.isSymLink() || !info.isFile() || path.startsWith(backupPath + QLatin1Char('/'))) continue;
        const QString relative = QDir(source).relativeFilePath(path);
        if (!safeRelativePath(relative)) { fail(tr("Unsafe data path found; backup stopped.")); return false; }
        if (info.size() > kMaxFile || total + info.size() > kMaxTotal || count >= kMaxFiles) {
            fail(tr("Backup exceeds its file, count, or total size limit.")); return false;
        }
        QFile input(path);
        if (!input.open(QIODevice::ReadOnly)) { fail(tr("A data file could not be read.")); return false; }
        const QByteArray plain = input.read(kMaxFile + 1);
        if (plain.size() != info.size()) { fail(tr("A data file changed or could not be read completely.")); return false; }
        QByteArray encrypted;
        if (!crypt(plain, key, true, &encrypted, QByteArray("file:") + relative.toUtf8())) { fail(tr("Encryption failed.")); return false; }
        const QString id = QStringLiteral("%1").arg(count, 6, 10, QLatin1Char('0'));
        if (!writeAtomic(backupPath + QStringLiteral("/files/") + id + QStringLiteral(".bin"), encrypted)) {
            fail(tr("Could not write an encrypted backup file.")); return false;
        }
        manifest.append(QJsonObject{{QStringLiteral("id"), id}, {QStringLiteral("path"), relative},
                                    {QStringLiteral("size"), static_cast<double>(plain.size())}});
        total += plain.size(); ++count;
    }
    const QByteArray manifestBytes = QJsonDocument(manifest).toJson(QJsonDocument::Compact);
    QByteArray encryptedManifest;
    if (manifestBytes.size() > 1024 * 1024 || !crypt(manifestBytes, key, true, &encryptedManifest, QByteArray("manifest"))
        || !writeAtomic(backupPath + QStringLiteral("/manifest.bin"), encryptedManifest)) {
        fail(tr("Could not save the encrypted backup manifest.")); return false;
    }
    m_status = tr("Encrypted backup created: %1 files, %2 bytes.").arg(count).arg(total);
    emit stateChanged(); return true;
}
bool BackupStore::restoreBackup(const QString &backupFolder, const QString &targetFolder, const QString &passphrase)
{
    m_lastError.clear();
    if (passphrase.size() < 12 || passphrase.size() > 128) { fail(tr("Use the original backup passphrase.")); return false; }
    const QString backup = QDir(backupFolder).absolutePath();
    const QString target = QDir(targetFolder).absolutePath();
    if (!QDir(backup).exists() || !QDir(target).exists()) { fail(tr("Choose existing backup and destination folders.")); return false; }
    QFile metadataFile(backup + QStringLiteral("/metadata.json"));
    if (!metadataFile.open(QIODevice::ReadOnly) || metadataFile.size() > 4096) { fail(tr("Backup metadata is missing or invalid.")); return false; }
    const auto metadataDoc = QJsonDocument::fromJson(metadataFile.readAll());
    const auto metadata = metadataDoc.object();
    const int iterations = metadata.value(QStringLiteral("iterations")).toInt();
    const QByteArray salt = QByteArray::fromBase64(metadata.value(QStringLiteral("salt")).toString().toLatin1());
    if (metadata.value(QStringLiteral("version")).toInt() != 1 || metadata.value(QStringLiteral("kdf")).toString() != QStringLiteral("PBKDF2-SHA256")
        || iterations < 100000 || iterations > 1000000 || salt.size() != 16) { fail(tr("Unsupported or malformed backup format.")); return false; }
    const QByteArray key = derive(passphrase, salt, iterations);
    QFile manifestFile(backup + QStringLiteral("/manifest.bin"));
    if (!manifestFile.open(QIODevice::ReadOnly) || manifestFile.size() > 2 * 1024 * 1024) { fail(tr("Backup manifest is missing or too large.")); return false; }
    QByteArray manifestPlain;
    if (!crypt(manifestFile.readAll(), key, false, &manifestPlain, QByteArray("manifest"))) { fail(tr("Passphrase is incorrect or the backup manifest is damaged.")); return false; }
    QJsonParseError parseError;
    const auto manifestDoc = QJsonDocument::fromJson(manifestPlain, &parseError);
    if (parseError.error != QJsonParseError::NoError || !manifestDoc.isArray() || manifestDoc.array().size() > kMaxFiles) {
        fail(tr("Backup manifest is invalid or exceeds its limit.")); return false;
    }
    const QString recovery = target + QStringLiteral("/SmartTouchRecovery-") + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!QDir().mkpath(recovery)) { fail(tr("Could not create recovery folder.")); return false; }
    qint64 total = 0; int count = 0;
    for (const auto &value : manifestDoc.array()) {
        if (!value.isObject()) { fail(tr("Backup manifest contains an invalid entry.")); return false; }
        const auto entry = value.toObject();
        const QString relative = entry.value(QStringLiteral("path")).toString();
        const QString id = entry.value(QStringLiteral("id")).toString();
        const qint64 expectedSize = static_cast<qint64>(entry.value(QStringLiteral("size")).toDouble(-1));
        if (!safeRelativePath(relative) || id.size() != 6 || !std::all_of(id.cbegin(), id.cend(), [](QChar c) { return c.isDigit(); }) || expectedSize < 0 || expectedSize > kMaxFile
            || total + expectedSize > kMaxTotal || ++count > kMaxFiles) { fail(tr("Backup manifest entry failed safety checks.")); return false; }
        const QString encryptedPath = backup + QStringLiteral("/files/") + id + QStringLiteral(".bin");
        QFile encryptedFile(encryptedPath);
        if (!encryptedFile.open(QIODevice::ReadOnly) || encryptedFile.size() > kMaxFile + 64) { fail(tr("Encrypted data file is missing or too large.")); return false; }
        QByteArray plain;
        if (!crypt(encryptedFile.readAll(), key, false, &plain, QByteArray("file:") + relative.toUtf8()) || plain.size() != expectedSize) { fail(tr("A backup file failed authentication.")); return false; }
        const QString outputPath = recovery + QLatin1Char('/') + relative;
        QDir().mkpath(QFileInfo(outputPath).absolutePath());
        if (!writeAtomic(outputPath, plain)) { fail(tr("Could not write recovered data.")); return false; }
        total += expectedSize;
    }
    m_status = tr("Recovered %1 files into %2. Active application data was left untouched.").arg(count).arg(recovery);
    emit stateChanged(); return true;
}

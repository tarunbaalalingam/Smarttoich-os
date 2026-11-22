#include "CloudBridgeStore.h"
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <memory>

namespace {
constexpr qsizetype kMaximumReplyBytes = 8 * 1024 * 1024;

bool validRelayUrl(const QString &value)
{
    const QUrl url(value.trimmed(), QUrl::StrictMode);
    return url.isValid() && url.scheme() == QStringLiteral("https")
        && !url.host().isEmpty() && url.userInfo().isEmpty()
        && url.query().isEmpty() && url.fragment().isEmpty();
}

bool validDeviceToken(const QString &value)
{
    static const QRegularExpression tokenPattern(QStringLiteral("^[A-Za-z0-9_-]{32,128}$"));
    return tokenPattern.match(value).hasMatch();
}

QFileDevice::Permissions ownerOnlyFile()
{
    return QFileDevice::ReadOwner | QFileDevice::WriteOwner;
}

QFileDevice::Permissions ownerOnlyDirectory()
{
    return QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner;
}
}

CloudBridgeStore::CloudBridgeStore(QObject *parent) : QObject(parent), m_network(this)
{
    loadConfiguration();
}

bool CloudBridgeStore::configured() const
{
    return !m_relayUrl.isEmpty() && !m_deviceToken.isEmpty();
}

QString CloudBridgeStore::relayUrl() const { return m_relayUrl; }
QString CloudBridgeStore::lastError() const { return m_lastError; }
int CloudBridgeStore::revision() const { return m_revision; }

QString CloudBridgeStore::configurationPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/classroom-bridge.json");
}

void CloudBridgeStore::loadConfiguration()
{
    const QString path = configurationPath();
    const QString directory = QFileInfo(path).absolutePath();
    const bool privateDirectoryReady = QDir().mkpath(directory)
        && QFile::setPermissions(directory, ownerOnlyDirectory());
    if (privateDirectoryReady) {
        QFile file(path);
        if (file.exists() && file.size() <= 4096 && file.open(QIODevice::ReadOnly)) {
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
            if (parseError.error == QJsonParseError::NoError && document.isObject()) {
                const QJsonObject object = document.object();
                const QString relayUrl = object.value(QStringLiteral("relayUrl")).toString().trimmed();
                const QString deviceToken = object.value(QStringLiteral("deviceToken")).toString().trimmed();
                if (validRelayUrl(relayUrl) && validDeviceToken(deviceToken)
                    && QFile::setPermissions(file.fileName(), ownerOnlyFile())) {
                    m_relayUrl = relayUrl;
                    m_deviceToken = deviceToken;
                    return;
                }
            }
        }
    }

    // Keep support for centrally managed deployments that inject secrets at launch.
    const QString environmentUrl = qEnvironmentVariable("SMARTTOUCH_BRIDGE_URL").trimmed();
    const QString environmentToken = qEnvironmentVariable("SMARTTOUCH_BRIDGE_TOKEN").trimmed();
    if (validRelayUrl(environmentUrl) && validDeviceToken(environmentToken)) {
        m_relayUrl = environmentUrl;
        m_deviceToken = environmentToken;
    }
}

bool CloudBridgeStore::saveConfiguration(const QString &relayUrl, const QString &deviceToken)
{
    const QString normalizedUrl = relayUrl.trimmed();
    const QString normalizedToken = deviceToken.trimmed();
    if (!validRelayUrl(normalizedUrl)) {
        setError(tr("Enter a trusted HTTPS relay base URL without credentials, query, or fragment."));
        return false;
    }
    if (!validDeviceToken(normalizedToken)) {
        setError(tr("Enter the device token from your relay administrator (32–128 letters, digits, underscores, or hyphens)."));
        return false;
    }

    const QString path = configurationPath();
    const QString directory = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(directory)
        || !QFile::setPermissions(directory, ownerOnlyDirectory())) {
        setError(tr("Cannot create a private cloud settings directory."));
        return false;
    }

    QSaveFile file(path);
    file.setPermissions(ownerOnlyFile());
    if (!file.open(QIODevice::WriteOnly)) {
        setError(tr("Cannot write cloud settings to this device."));
        return false;
    }
    const QByteArray data = QJsonDocument(QJsonObject{
        {QStringLiteral("relayUrl"), normalizedUrl},
        {QStringLiteral("deviceToken"), normalizedToken}
    }).toJson(QJsonDocument::Compact);
    if (file.write(data) != data.size() || !file.commit()
        || !QFile::setPermissions(path, ownerOnlyFile())) {
        setError(tr("Cloud settings could not be saved with private file permissions."));
        return false;
    }

    m_relayUrl = normalizedUrl;
    m_deviceToken = normalizedToken;
    setError({});
    emit stateChanged();
    return true;
}

void CloudBridgeStore::clearConfiguration()
{
    const QString path = configurationPath();
    if (QFile::exists(path) && !QFile::remove(path)) {
        setError(tr("Cloud settings could not be removed."));
        return;
    }
    m_relayUrl.clear();
    m_deviceToken.clear();
    setError({});
    emit stateChanged();
}

void CloudBridgeStore::setError(const QString &error)
{
    if (m_lastError == error) return;
    m_lastError = error;
    emit stateChanged();
}

QUrl CloudBridgeStore::endpoint(QString *error) const
{
    if (!validRelayUrl(m_relayUrl)) {
        *error = tr("Set a trusted HTTPS relay URL.");
        return {};
    }
    QUrl result(m_relayUrl, QUrl::StrictMode);
    QString path = result.path();
    while (path.endsWith(QLatin1Char('/'))) path.chop(1);
    result.setPath(path + QStringLiteral("/v1/snapshot"));
    return result;
}

void CloudBridgeStore::fetchSnapshot() { send(true, {}, 0); }

void CloudBridgeStore::publishSnapshot(const QVariantMap &snapshot, int expectedRevision)
{
    send(false, snapshot, expectedRevision);
}

void CloudBridgeStore::send(bool fetch, const QVariantMap &payload, int expectedRevision)
{
    if (m_busy) {
        emit operationFinished(false, tr("A cloud request is already running."), m_revision);
        return;
    }
    QString error;
    const QUrl url = endpoint(&error);
    if (!url.isValid() || !validDeviceToken(m_deviceToken)) {
        setError(error.isEmpty() ? tr("Set the device token provided by your relay administrator.") : error);
        emit operationFinished(false, m_lastError, m_revision);
        return;
    }

    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + m_deviceToken.toUtf8());
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("Cache-Control", "no-store");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    QNetworkReply *reply = nullptr;
    if (fetch) {
        reply = m_network.get(request);
    } else {
        const QJsonObject body{{QStringLiteral("expectedRevision"), expectedRevision},
            {QStringLiteral("snapshot"), QJsonObject::fromVariantMap(payload)}};
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        const QByteArray requestBody = QJsonDocument(body).toJson(QJsonDocument::Compact);
        if (requestBody.size() > kMaximumReplyBytes) {
            const QString message = tr("Snapshot exceeds the 8 MiB limit.");
            setError(message);
            emit operationFinished(false, message, m_revision);
            return;
        }
        reply = m_network.sendCustomRequest(request, QByteArrayLiteral("PUT"), requestBody);
    }
    reply->setReadBufferSize(kMaximumReplyBytes + 1);
    m_busy = true;
    auto bytes = std::make_shared<QByteArray>();
    connect(reply, &QNetworkReply::readyRead, reply, [reply, bytes]() {
        if (bytes->size() + reply->bytesAvailable() > kMaximumReplyBytes) {
            reply->abort();
            return;
        }
        bytes->append(reply->readAll());
    });
    auto *timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
    timeout->start(12000);
    connect(reply, &QNetworkReply::finished, this, [this, reply, bytes, fetch]() {
        m_busy = false;
        bytes->append(reply->readAll());
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (bytes->size() > kMaximumReplyBytes || reply->error() != QNetworkReply::NoError
            || status < 200 || status >= 300) {
            QString message = status == 409
                ? tr("Cloud data changed elsewhere. Sync again to merge the latest revision.")
                : tr("Cloud request failed (HTTP %1).").arg(status);
            if (status == 0 && reply->error() != QNetworkReply::NoError)
                message = tr("Cloud relay unavailable: %1").arg(reply->errorString());
            setError(message);
            emit operationFinished(false, message, m_revision);
            reply->deleteLater();
            return;
        }
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(*bytes, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            const QString message = tr("Cloud relay returned invalid JSON.");
            setError(message);
            emit operationFinished(false, message, m_revision);
            reply->deleteLater();
            return;
        }
        const QJsonObject result = document.object();
        if (fetch) {
            const int newRevision = result.value(QStringLiteral("revision")).toInt(-1);
            const QJsonValue snapshot = result.value(QStringLiteral("snapshot"));
            if (newRevision < 0 || !snapshot.isObject()) {
                const QString message = tr("Cloud snapshot has an invalid structure.");
                setError(message);
                emit operationFinished(false, message, m_revision);
                reply->deleteLater();
                return;
            }
            m_revision = newRevision;
            setError({});
            emit stateChanged();
            emit snapshotReady(snapshot.toObject().toVariantMap(), m_revision);
        } else {
            const int newRevision = result.value(QStringLiteral("revision")).toInt(-1);
            if (newRevision < 0) {
                const QString message = tr("Cloud relay returned an invalid revision.");
                setError(message);
                emit operationFinished(false, message, m_revision);
                reply->deleteLater();
                return;
            }
            m_revision = newRevision;
            setError({});
            emit stateChanged();
            emit operationFinished(true, tr("Cloud sync complete."), m_revision);
        }
        reply->deleteLater();
    });
}

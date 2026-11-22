#include "CloudBridgeStore.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>
#include <memory>

namespace { constexpr qsizetype kMaximumReplyBytes = 8 * 1024 * 1024; }
CloudBridgeStore::CloudBridgeStore(QObject *parent) : QObject(parent), m_network(this) {}
bool CloudBridgeStore::configured() const {
    return !qEnvironmentVariable("SMARTTOUCH_BRIDGE_URL").isEmpty()
        && !qEnvironmentVariable("SMARTTOUCH_BRIDGE_TOKEN").isEmpty();
}
QString CloudBridgeStore::lastError() const { return m_lastError; }
int CloudBridgeStore::revision() const { return m_revision; }
void CloudBridgeStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error; emit stateChanged();
}
QUrl CloudBridgeStore::endpoint(QString *error) const {
    const QString configuredUrl = qEnvironmentVariable("SMARTTOUCH_BRIDGE_URL").trimmed();
    const QUrl base(configuredUrl);
    if (base.scheme() != QStringLiteral("https") || base.host().isEmpty()
        || !base.userInfo().isEmpty() || !base.query().isEmpty() || !base.fragment().isEmpty()) {
        *error = tr("Set SMARTTOUCH_BRIDGE_URL to a trusted HTTPS relay URL.");
        return {};
    }
    QUrl result = base;
    QString path = result.path();
    while (path.endsWith(QLatin1Char('/'))) path.chop(1);
    result.setPath(path + QStringLiteral("/v1/snapshot"));
    return result;
}
void CloudBridgeStore::fetchSnapshot() { send(true, {}, 0); }
void CloudBridgeStore::publishSnapshot(const QVariantMap &snapshot, int expectedRevision) {
    send(false, snapshot, expectedRevision);
}
void CloudBridgeStore::send(bool fetch, const QVariantMap &payload, int expectedRevision) {
    if (m_busy) {
        emit operationFinished(false, tr("A cloud request is already running."), m_revision);
        return;
    }
    QString error;
    const QUrl url = endpoint(&error);
    const QString token = qEnvironmentVariable("SMARTTOUCH_BRIDGE_TOKEN");
    static const QRegularExpression tokenPattern(QStringLiteral("^[A-Za-z0-9_-]{32,128}$"));
    if (!url.isValid() || !tokenPattern.match(token).hasMatch()) {
        setError(error.isEmpty() ? tr("Set SMARTTOUCH_BRIDGE_TOKEN in the protected service environment.") : error);
        emit operationFinished(false, m_lastError, m_revision);
        return;
    }
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + token.toUtf8());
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

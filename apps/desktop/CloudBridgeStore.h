#pragma once
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include <QString>
#include <QVariantMap>
class CloudBridgeStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool configured READ configured NOTIFY stateChanged)
    Q_PROPERTY(QString relayUrl READ relayUrl NOTIFY stateChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
    Q_PROPERTY(int revision READ revision NOTIFY stateChanged)
public:
    explicit CloudBridgeStore(QObject *parent = nullptr);
    bool configured() const;
    QString relayUrl() const;
    QString lastError() const;
    int revision() const;
    Q_INVOKABLE bool saveConfiguration(const QString &relayUrl, const QString &deviceToken);
    Q_INVOKABLE void clearConfiguration();
    Q_INVOKABLE void fetchSnapshot();
    Q_INVOKABLE void publishSnapshot(const QVariantMap &snapshot, int expectedRevision);
signals:
    void stateChanged();
    void snapshotReady(const QVariantMap &snapshot, int revision);
    void operationFinished(bool success, const QString &message, int revision);
private:
    QString configurationPath() const;
    void loadConfiguration();
    QUrl endpoint(QString *error) const;
    void send(bool fetch, const QVariantMap &payload, int expectedRevision);
    void setError(const QString &error);
    QNetworkAccessManager m_network;
    QString m_relayUrl;
    QString m_deviceToken;
    QString m_lastError;
    int m_revision = 0;
    bool m_busy = false;
};

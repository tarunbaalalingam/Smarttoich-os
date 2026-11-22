#pragma once
#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>
#include <QString>
#include <QVariantMap>
class CloudBridgeStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool configured READ configured CONSTANT)
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
    Q_PROPERTY(int revision READ revision NOTIFY stateChanged)
public:
    explicit CloudBridgeStore(QObject *parent = nullptr);
    bool configured() const;
    QString lastError() const;
    int revision() const;
    Q_INVOKABLE void fetchSnapshot();
    Q_INVOKABLE void publishSnapshot(const QVariantMap &snapshot, int expectedRevision);
signals:
    void stateChanged();
    void snapshotReady(const QVariantMap &snapshot, int revision);
    void operationFinished(bool success, const QString &message, int revision);
private:
    QUrl endpoint(QString *error) const;
    void send(bool fetch, const QVariantMap &payload, int expectedRevision);
    void setError(const QString &error);
    QNetworkAccessManager m_network;
    QString m_lastError;
    int m_revision = 0;
    bool m_busy = false;
};

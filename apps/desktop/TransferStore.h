#pragma once
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
class TransferStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
public:
    explicit TransferStore(QObject *parent = nullptr);
    QString lastError() const;
    Q_INVOKABLE bool exportBundle(const QUrl &destination, const QString &title,
                                  const QVariantList &notes);
    Q_INVOKABLE QVariantMap importBundle(const QUrl &source);
signals:
    void lastErrorChanged();
private:
    bool writeBundleFile(const QString &path, const QByteArray &bytes);
    void setError(const QString &error);
    QString m_lastError;
};

#pragma once
#include <QObject>
#include <QString>
class BackupStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
public:
    explicit BackupStore(QObject *parent = nullptr);
    QString status() const;
    QString lastError() const;
    Q_INVOKABLE bool createBackup(const QString &targetFolder, const QString &passphrase);
    Q_INVOKABLE bool restoreBackup(const QString &backupFolder, const QString &targetFolder, const QString &passphrase);
signals:
    void stateChanged();
private:
    void fail(const QString &message);
    QString m_status;
    QString m_lastError;
};

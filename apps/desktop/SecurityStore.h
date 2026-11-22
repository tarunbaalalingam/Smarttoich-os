#pragma once
#include <QObject>
#include <QVariantList>
#include <QString>
#include <memory>
class QSettings;
class SecurityStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY profilesChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY profilesChanged)
public:
    explicit SecurityStore(QObject *parent = nullptr);
    ~SecurityStore() override;
    QVariantList profiles() const;
    QString lastError() const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool addProfile(const QString &name, const QString &role, const QString &passphrase);
    Q_INVOKABLE bool removeProfile(const QString &id);
signals:
    void profilesChanged();
private:
    bool load();
    bool save(const QJsonArray &entries);
    QString m_filePath;
    QVariantList m_profiles;
    QString m_lastError;
};

#pragma once
#include <QObject>
#include <QVariantList>
#include <QString>
class OriginalityStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList sources READ sources NOTIFY recordsChanged)
    Q_PROPERTY(QVariantList revisions READ revisions NOTIFY recordsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY recordsChanged)
public:
    explicit OriginalityStore(QObject *parent = nullptr);
    QVariantList sources() const;
    QVariantList revisions() const;
    QString lastError() const;
    Q_INVOKABLE bool load(const QString &lessonId);
    Q_INVOKABLE bool addSource(const QString &title, const QString &creator, const QString &url);
    Q_INVOKABLE bool addRevision(const QString &note);
signals:
    void recordsChanged();
private:
    bool persist(const QJsonArray &sources, const QJsonArray &revisions);
    QString recordPath() const;
    QString m_lessonId;
    QVariantList m_sources;
    QVariantList m_revisions;
    QString m_lastError;
};

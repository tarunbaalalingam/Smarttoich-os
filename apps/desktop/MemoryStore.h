#pragma once
#include <QObject>
#include <QString>
#include <QVariantList>
class MemoryStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
public:
    explicit MemoryStore(QObject *parent = nullptr);
    QString lastError() const;
    Q_INVOKABLE bool saveNote(const QString &lessonId, const QString &title, const QString &body);
    Q_INVOKABLE QVariantList search(const QString &lessonId, const QString &query);
signals:
    void lastErrorChanged();
private:
    QString lessonDirectory(const QString &id) const;
    void setError(const QString &error);
    QString m_lastError;
};

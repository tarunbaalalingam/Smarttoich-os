#pragma once
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
class ContinuityStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
    Q_PROPERTY(QString lastHandoffTitle READ lastHandoffTitle NOTIFY stateChanged)
    Q_PROPERTY(QString lastHandoffTime READ lastHandoffTime NOTIFY stateChanged)
public:
    explicit ContinuityStore(QObject *parent = nullptr);
    QString lastError() const;
    QString lastHandoffTitle() const;
    QString lastHandoffTime() const;
    Q_INVOKABLE bool saveHandoff(const QString &lessonId, const QVariantList &strokes);
    Q_INVOKABLE QVariantMap loadHandoff();
    Q_INVOKABLE void refresh();
signals:
    void stateChanged();
private:
    QString filePath() const;
    bool validLesson(const QString &id, QString *title) const;
    void setError(const QString &error);
    QString m_lastError;
    QString m_title;
    QString m_time;
};

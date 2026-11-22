#pragma once
#include <QObject>
#include <QString>
#include <QVariantList>
class ExplainStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList steps READ steps NOTIFY stateChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY stateChanged)
public:
    explicit ExplainStore(QObject *parent = nullptr);
    QVariantList steps() const;
    QString lastError() const;
    Q_INVOKABLE bool loadSteps(const QString &lessonId);
    Q_INVOKABLE bool addStep(const QString &lessonId, const QString &title,
                             const QString &prompt, const QString &body);
signals:
    void stateChanged();
private:
    QString lessonDirectory(const QString &lessonId) const;
    bool readSteps(const QString &lessonId, QJsonArray *steps) const;
    void setError(const QString &error);
    QVariantList m_steps;
    QString m_lastError;
};

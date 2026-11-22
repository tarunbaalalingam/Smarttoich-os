#pragma once
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantList>

class LessonStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList lessons READ lessons NOTIFY lessonsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
public:
    explicit LessonStore(QObject *parent = nullptr);
    QVariantList lessons() const;
    QString lastError() const;
    Q_INVOKABLE bool createLesson(const QString &title);
    Q_INVOKABLE bool renameLesson(const QString &id, const QString &title);
    Q_INVOKABLE void refresh();
signals:
    void lessonsChanged();
    void lastErrorChanged();
private:
    QString rootPath() const;
    QString manifestPath(const QString &id) const;
    bool validateTitle(const QString &title, QString *result);
    bool writeManifest(const QJsonObject &manifest, const QString &path);
    void setError(const QString &error);
    QVariantList m_lessons;
    QString m_lastError;
};

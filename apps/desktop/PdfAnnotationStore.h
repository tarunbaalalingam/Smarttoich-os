#pragma once
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>
class PdfAnnotationStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
public:
    explicit PdfAnnotationStore(QObject *parent = nullptr);
    QString lastError() const;
    Q_INVOKABLE bool canOpen(const QUrl &source);
    Q_INVOKABLE QVariantList loadAnnotations(const QUrl &source, int page);
    Q_INVOKABLE bool saveAnnotations(const QUrl &source, int page, const QVariantList &strokes);
signals:
    void lastErrorChanged();
private:
    QString sidecarPath(const QString &source) const;
    void setError(const QString &error);
    QString m_lastError;
};

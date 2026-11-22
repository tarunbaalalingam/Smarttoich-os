#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class BoardStore final : public QObject
{
    Q_OBJECT

public:
    explicit BoardStore(QObject *parent = nullptr);

    Q_INVOKABLE QVariantList loadBoard();
    Q_INVOKABLE bool saveBoard(const QVariantList &strokes);
    Q_INVOKABLE QString lastError() const;

private:
    QString boardFilePath() const;

    QString m_lastError;
};

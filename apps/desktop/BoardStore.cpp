#include "BoardStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariantMap>

#include <cmath>

namespace {

constexpr qsizetype kMaximumStrokes = 2000;
constexpr qsizetype kMaximumPoints = 100000;
constexpr qint64 kMaximumFileBytes = 8 * 1024 * 1024;

bool validateStrokes(const QVariantList &strokes, QString *error)
{
    if (strokes.size() > kMaximumStrokes) {
        *error = QStringLiteral("The board has too many strokes to save.");
        return false;
    }

    static const QRegularExpression colorPattern(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    qsizetype totalPoints = 0;

    for (const QVariant &strokeValue : strokes) {
        const QVariantMap stroke = strokeValue.toMap();
        const QString color = stroke.value(QStringLiteral("color")).toString();
        const double width = stroke.value(QStringLiteral("width")).toDouble();
        const QVariantList points = stroke.value(QStringLiteral("points")).toList();

        if (!colorPattern.match(color).hasMatch()
            || !std::isfinite(width) || width < 0.001 || width > 0.05
            || points.isEmpty()) {
            *error = QStringLiteral("A board stroke has invalid data.");
            return false;
        }

        totalPoints += points.size();
        if (totalPoints > kMaximumPoints) {
            *error = QStringLiteral("The board drawing is too large to save.");
            return false;
        }

        for (const QVariant &pointValue : points) {
            const QVariantMap point = pointValue.toMap();
            bool xOk = false;
            bool yOk = false;
            const double x = point.value(QStringLiteral("x")).toDouble(&xOk);
            const double y = point.value(QStringLiteral("y")).toDouble(&yOk);

            if (!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y)
                || x < 0.0 || x > 1.0 || y < 0.0 || y > 1.0) {
                *error = QStringLiteral("A board point is outside the drawing area.");
                return false;
            }
        }
    }

    return true;
}

} // namespace

BoardStore::BoardStore(QObject *parent)
    : QObject(parent)
{
}

QString BoardStore::boardFilePath() const
{
    const QString dataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dataDirectory).filePath(QStringLiteral("boards/default-board.json"));
}

QVariantList BoardStore::loadBoard()
{
    m_lastError.clear();

    QFile file(boardFilePath());
    if (!file.exists()) {
        return {};
    }

    if (file.size() > kMaximumFileBytes || !file.open(QIODevice::ReadOnly)) {
        m_lastError = QStringLiteral("Could not read the saved board.");
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        m_lastError = QStringLiteral("The saved board file is invalid.");
        return {};
    }

    const QVariantList strokes = document.array().toVariantList();
    QString validationError;
    if (!validateStrokes(strokes, &validationError)) {
        m_lastError = validationError;
        return {};
    }

    return strokes;
}

bool BoardStore::saveBoard(const QVariantList &strokes)
{
    m_lastError.clear();

    QString validationError;
    if (!validateStrokes(strokes, &validationError)) {
        m_lastError = validationError;
        return false;
    }

    const QString path = boardFilePath();
    const QFileInfo fileInfo(path);
    if (!QDir().mkpath(fileInfo.absolutePath())) {
        m_lastError = QStringLiteral("Could not prepare local board storage.");
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        m_lastError = QStringLiteral("Could not open local board storage.");
        return false;
    }

    const QByteArray json = QJsonDocument::fromVariant(strokes).toJson(QJsonDocument::Compact);
    if (json.size() > kMaximumFileBytes || file.write(json) != json.size() || !file.commit()) {
        m_lastError = QStringLiteral("Could not safely save the board.");
        return false;
    }

    return true;
}

QString BoardStore::lastError() const
{
    return m_lastError;
}

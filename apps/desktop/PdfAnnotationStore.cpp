#include "PdfAnnotationStore.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariantMap>
#include <cmath>

namespace {
constexpr qint64 kMaximumPdfBytes = 100 * 1024 * 1024;
constexpr qint64 kMaximumSidecarBytes = 2 * 1024 * 1024;
constexpr qsizetype kMaximumStrokes = 200;
constexpr qsizetype kMaximumPoints = 20000;
bool validate(const QVariantList &strokes, QString *error) {
    if (strokes.size() > kMaximumStrokes) { *error = QStringLiteral("Too many annotations on this page."); return false; }
    static const QRegularExpression color(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    qsizetype pointsSeen = 0;
    for (const QVariant &value : strokes) {
        const QVariantMap stroke = value.toMap();
        const QString ink = stroke.value(QStringLiteral("color")).toString();
        const double width = stroke.value(QStringLiteral("width")).toDouble();
        const QVariantList points = stroke.value(QStringLiteral("points")).toList();
        if (!color.match(ink).hasMatch() || !std::isfinite(width) || width < .001 || width > .05 || points.isEmpty()) {
            *error = QStringLiteral("An annotation stroke is invalid."); return false;
        }
        pointsSeen += points.size();
        if (pointsSeen > kMaximumPoints) { *error = QStringLiteral("Page annotations exceed the point limit."); return false; }
        for (const QVariant &pointValue : points) {
            const QVariantMap point = pointValue.toMap();
            bool xOk=false, yOk=false;
            const double x=point.value(QStringLiteral("x")).toDouble(&xOk);
            const double y=point.value(QStringLiteral("y")).toDouble(&yOk);
            if (!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y) || x<0 || x>1 || y<0 || y>1) {
                *error = QStringLiteral("An annotation point is outside the page."); return false;
            }
        }
    }
    return true;
}
}
PdfAnnotationStore::PdfAnnotationStore(QObject *parent) : QObject(parent) {}
QString PdfAnnotationStore::lastError() const { return m_lastError; }
void PdfAnnotationStore::setError(const QString &error) {
    if (m_lastError == error) return;
    m_lastError = error;
    emit lastErrorChanged();
}
bool PdfAnnotationStore::canOpen(const QUrl &source) {
    if (!source.isLocalFile()) { setError(tr("Choose a PDF stored on this device.")); return false; }
    const QString path = source.toLocalFile();
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isFile() || info.suffix().compare(QStringLiteral("pdf"), Qt::CaseInsensitive) != 0
        || info.size() <= 5 || info.size() > kMaximumPdfBytes) {
        setError(tr("Choose a local PDF no larger than 100 MiB."));
        return false;
    }
    QFile file(info.canonicalFilePath());
    if (!file.open(QIODevice::ReadOnly)) { setError(tr("Cannot read this PDF.")); return false; }
    if (file.read(5) != QByteArrayLiteral("%PDF-")) {
        setError(tr("The selected file is not a valid PDF document."));
        return false;
    }
    setError({});
    return true;
}
QString PdfAnnotationStore::sidecarPath(const QString &source) const {
    const QFileInfo info(source);
    if (!info.isFile() || info.isSymLink()) return {};
    const QString identity = info.canonicalFilePath() + QLatin1Char('|')
        + QString::number(info.size()) + QLatin1Char('|')
        + QString::number(info.lastModified().toMSecsSinceEpoch());
    const QByteArray hash = QCryptographicHash::hash(identity.toUtf8(), QCryptographicHash::Sha256).toHex();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/pdf-annotations");
    if (!QDir().mkpath(dir)) return {};
    return dir + QLatin1Char('/') + QString::fromLatin1(hash) + QStringLiteral(".json");
}
QVariantList PdfAnnotationStore::loadAnnotations(const QUrl &source, int page) {
    if (!canOpen(source) || page < 0 || page > 10000) return {};
    const QString path = sidecarPath(source.toLocalFile());
    if (path.isEmpty()) { setError(tr("Cannot prepare local PDF annotations.")); return {}; }
    QFile file(path);
    if (!file.exists()) { setError({}); return {}; }
    if (QFileInfo(path).isSymLink() || file.size() > kMaximumSidecarBytes || !file.open(QIODevice::ReadOnly)) {
        setError(tr("PDF annotations are invalid or too large.")); return {};
    }
    const auto document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() || document.object().value(QStringLiteral("version")).toInt() != 1) {
        setError(tr("PDF annotation sidecar is invalid.")); return {};
    }
    const auto pages = document.object().value(QStringLiteral("pages")).toObject();
    const auto records = pages.value(QString::number(page)).toArray().toVariantList();
    QString error;
    if (!validate(records, &error)) { setError(error); return {}; }
    setError({});
    return records;
}
bool PdfAnnotationStore::saveAnnotations(const QUrl &source, int page, const QVariantList &strokes) {
    if (!canOpen(source) || page < 0 || page > 10000) return false;
    QString error;
    if (!validate(strokes, &error)) { setError(tr("%1").arg(error)); return false; }
    const QString path = sidecarPath(source.toLocalFile());
    if (path.isEmpty()) { setError(tr("Cannot prepare local PDF annotations.")); return false; }
    QJsonObject root{{QStringLiteral("version"),1},{QStringLiteral("pages"),QJsonObject{}}};
    QFile existing(path);
    if (existing.exists()) {
        if (QFileInfo(path).isSymLink() || existing.size() > kMaximumSidecarBytes || !existing.open(QIODevice::ReadOnly)) {
            setError(tr("PDF annotation sidecar is invalid or too large.")); return false;
        }
        const auto document=QJsonDocument::fromJson(existing.readAll());
        existing.close();
        if (!document.isObject() || document.object().value(QStringLiteral("version")).toInt()!=1
            || !document.object().value(QStringLiteral("pages")).isObject()) {
            setError(tr("PDF annotation sidecar is invalid.")); return false;
        }
        root=document.object();
    }
    QJsonObject pages=root.value(QStringLiteral("pages")).toObject();
    pages.insert(QString::number(page),QJsonArray::fromVariantList(strokes));
    root.insert(QStringLiteral("pages"),pages);
    const QByteArray bytes=QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (bytes.size()>kMaximumSidecarBytes) { setError(tr("PDF annotations exceed the storage limit.")); return false; }
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly) || output.write(bytes)!=bytes.size() || !output.commit()) {
        setError(tr("Cannot safely save PDF annotations: %1").arg(output.errorString())); return false;
    }
    setError({});
    return true;
}

#include "BoardStore.h"
#include "LessonStore.h"
#include "MemoryStore.h"
#include "ContinuityStore.h"
#include "CloudBridgeStore.h"
#include "ExplainStore.h"
#include "PdfAnnotationStore.h"
#include "TransferStore.h"
#include "SettingsStore.h"
#include "FirstBootStore.h"
#include "AccessibilityStore.h"
#include "SecurityStore.h"
#include "OriginalityStore.h"
#include "BackupStore.h"

#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QVariantList>

#include <cstdlib>

namespace {

QVariantList loadModuleCatalog()
{
    QFile catalogFile(QStringLiteral(":/smarttouch/modules.json"));
    if (!catalogFile.open(QIODevice::ReadOnly)) {
        qFatal("Unable to open embedded module catalog");
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(catalogFile.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
        qFatal("Invalid embedded module catalog: %s", qPrintable(parseError.errorString()));
    }

    QVariantList modules;
    const auto entries = document.array();
    modules.reserve(entries.size());

    for (const auto &entry : entries) {
        if (!entry.isObject()) {
            continue;
        }

        const auto object = entry.toObject();
        if (object.value(QStringLiteral("id")).toString().isEmpty()
            || object.value(QStringLiteral("name")).toString().isEmpty()) {
            continue;
        }

        modules.append(object.toVariantMap());
    }

    return modules;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("SmartTouch"));
    QCoreApplication::setApplicationName(QStringLiteral("SmartTouch Desktop"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    BoardStore boardStore;
    LessonStore lessonStore;
    MemoryStore memoryStore;
    ContinuityStore continuityStore;
    CloudBridgeStore cloudBridgeStore;
    ExplainStore explainStore;
    PdfAnnotationStore pdfAnnotationStore;
    TransferStore transferStore;
    SettingsStore settingsStore;
    FirstBootStore firstBootStore;
    AccessibilityStore accessibilityStore;
    SecurityStore securityStore;
    OriginalityStore originalityStore;
    BackupStore backupStore;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("moduleCatalog"), loadModuleCatalog());
    engine.rootContext()->setContextProperty(QStringLiteral("boardStore"), &boardStore);
    engine.rootContext()->setContextProperty(QStringLiteral("lessonStore"), &lessonStore);
    engine.rootContext()->setContextProperty(QStringLiteral("memoryStore"), &memoryStore);
    engine.rootContext()->setContextProperty(QStringLiteral("continuityStore"), &continuityStore);
    engine.rootContext()->setContextProperty(QStringLiteral("cloudBridgeStore"), &cloudBridgeStore);
    engine.rootContext()->setContextProperty(QStringLiteral("explainStore"), &explainStore);
    engine.rootContext()->setContextProperty(QStringLiteral("pdfAnnotationStore"), &pdfAnnotationStore);
    engine.rootContext()->setContextProperty(QStringLiteral("transferStore"), &transferStore);
    engine.rootContext()->setContextProperty(QStringLiteral("settingsStore"), &settingsStore);
    engine.rootContext()->setContextProperty(QStringLiteral("firstBootStore"), &firstBootStore);
    engine.rootContext()->setContextProperty(QStringLiteral("accessibilityStore"), &accessibilityStore);
    engine.rootContext()->setContextProperty(QStringLiteral("securityStore"), &securityStore);
    engine.rootContext()->setContextProperty(QStringLiteral("originalityStore"), &originalityStore);
    engine.rootContext()->setContextProperty(QStringLiteral("backupStore"), &backupStore);
    engine.load(QUrl(QStringLiteral("qrc:/smarttouch/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return EXIT_FAILURE;
    }

    return app.exec();
}

#include "FirstBootStore.h"
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
FirstBootStore::FirstBootStore(QObject *parent) : QObject(parent)
{
    const QString configDirectory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDirectory);
    m_settings = std::make_unique<QSettings>(configDirectory + QStringLiteral("/settings.ini"), QSettings::IniFormat);
    m_completed = m_settings->value(QStringLiteral("firstBoot/completed"), false).toBool();
    m_deviceName = m_settings->value(QStringLiteral("device/name"), QStringLiteral("SmartTouch Classroom")).toString();
}
FirstBootStore::~FirstBootStore() = default;
bool FirstBootStore::completed() const { return m_completed; }
QString FirstBootStore::deviceName() const { return m_deviceName; }
bool FirstBootStore::completeSetup(const QString &requestedName)
{
    QString cleaned;
    cleaned.reserve(qMin(requestedName.size(), 48));
    for (const QChar character : requestedName) {
        if (character.isLetterOrNumber() || character.isSpace() || character == QLatin1Char('-')
            || character == QLatin1Char('_') || character == QLatin1Char('.'))
            cleaned.append(character);
        if (cleaned.size() >= 48)
            break;
    }
    cleaned = cleaned.simplified();
    if (cleaned.isEmpty())
        return false;
    m_deviceName = cleaned;
    m_settings->setValue(QStringLiteral("device/name"), m_deviceName);
    m_settings->setValue(QStringLiteral("firstBoot/completed"), true);
    m_settings->sync();
    if (m_settings->status() != QSettings::NoError)
        return false;
    m_completed = true;
    emit stateChanged();
    return true;
}

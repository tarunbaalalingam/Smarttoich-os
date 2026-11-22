#include "SettingsStore.h"
#include <QDir>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <cmath>

SettingsStore::SettingsStore(QObject *parent) : QObject(parent)
{
    const QString configDirectory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDirectory);
    m_settings = std::make_unique<QSettings>(configDirectory + QStringLiteral("/settings.ini"), QSettings::IniFormat);
    m_fullScreen = m_settings->value(QStringLiteral("display/fullScreen"), true).toBool();
    bool ok = false;
    const double savedVolume = m_settings->value(QStringLiteral("sound/volume"), 0.7).toDouble(&ok);
    m_volume = ok && std::isfinite(savedVolume) ? qBound(0.0, savedVolume, 1.0) : 0.7;
    refreshStorage();
}
SettingsStore::~SettingsStore() = default;
bool SettingsStore::fullScreen() const { return m_fullScreen; }
double SettingsStore::volume() const { return m_volume; }
QString SettingsStore::dataPath() const { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
qint64 SettingsStore::availableStorageBytes() const { return m_availableStorageBytes; }
QString SettingsStore::displayResolution() const {
    const QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) return tr("Unavailable");
    const QRect geometry = screen->geometry();
    return QStringLiteral("%1 × %2").arg(geometry.width()).arg(geometry.height());
}
void SettingsStore::save() {
    if (!m_settings) return;
    m_settings->setValue(QStringLiteral("display/fullScreen"), m_fullScreen);
    m_settings->setValue(QStringLiteral("sound/volume"), m_volume);
    m_settings->sync();
    if (m_settings->status() != QSettings::NoError)
        qWarning("SmartTouch preferences could not be saved.");
}
void SettingsStore::setFullScreen(bool enabled) {
    if (m_fullScreen == enabled) return;
    m_fullScreen = enabled;
    save();
    emit settingsChanged();
}
void SettingsStore::setVolume(double volume) {
    if (!std::isfinite(volume)) return;
    const double bounded = qBound(0.0, volume, 1.0);
    if (qAbs(m_volume - bounded) < 0.0001) return;
    m_volume = bounded;
    save();
    emit settingsChanged();
}
void SettingsStore::refreshStorage() {
    const QStorageInfo storage(dataPath());
    const qint64 available = storage.isValid() && storage.isReady() ? storage.bytesAvailable() : 0;
    if (m_availableStorageBytes == available) return;
    m_availableStorageBytes = available;
    emit settingsChanged();
}
void SettingsStore::resetDefaults() {
    m_fullScreen = true;
    m_volume = 0.7;
    save();
    refreshStorage();
    emit settingsChanged();
}

#include "AccessibilityStore.h"
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <cmath>
AccessibilityStore::AccessibilityStore(QObject *parent) : QObject(parent)
{
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(directory);
    m_settings = std::make_unique<QSettings>(directory + QStringLiteral("/settings.ini"), QSettings::IniFormat);
    bool ok = false;
    const double saved = m_settings->value(QStringLiteral("accessibility/textScale"), 1.0).toDouble(&ok);
    m_textScale = ok && std::isfinite(saved) ? qBound(1.0, saved, 1.6) : 1.0;
    m_highContrast = m_settings->value(QStringLiteral("accessibility/highContrast"), false).toBool();
}
AccessibilityStore::~AccessibilityStore() = default;
double AccessibilityStore::textScale() const { return m_textScale; }
bool AccessibilityStore::highContrast() const { return m_highContrast; }
void AccessibilityStore::save()
{
    m_settings->setValue(QStringLiteral("accessibility/textScale"), m_textScale);
    m_settings->setValue(QStringLiteral("accessibility/highContrast"), m_highContrast);
    m_settings->sync();
}
void AccessibilityStore::setTextScale(double scale)
{
    if (!std::isfinite(scale)) return;
    const double bounded = qBound(1.0, scale, 1.6);
    if (qAbs(m_textScale - bounded) < 0.001) return;
    m_textScale = bounded;
    save();
    emit preferencesChanged();
}
void AccessibilityStore::setHighContrast(bool enabled)
{
    if (m_highContrast == enabled) return;
    m_highContrast = enabled;
    save();
    emit preferencesChanged();
}

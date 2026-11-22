#pragma once
#include <QObject>
#include <memory>
class QSettings;
class AccessibilityStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double textScale READ textScale NOTIFY preferencesChanged)
    Q_PROPERTY(bool highContrast READ highContrast NOTIFY preferencesChanged)
public:
    explicit AccessibilityStore(QObject *parent = nullptr);
    ~AccessibilityStore() override;
    double textScale() const;
    bool highContrast() const;
    Q_INVOKABLE void setTextScale(double scale);
    Q_INVOKABLE void setHighContrast(bool enabled);
signals:
    void preferencesChanged();
private:
    void save();
    std::unique_ptr<QSettings> m_settings;
    double m_textScale = 1.0;
    bool m_highContrast = false;
};

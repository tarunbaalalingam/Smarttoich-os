#pragma once
#include <QObject>
#include <QString>
#include <memory>
class QSettings;
class SettingsStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool fullScreen READ fullScreen NOTIFY settingsChanged)
    Q_PROPERTY(double volume READ volume NOTIFY settingsChanged)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
    Q_PROPERTY(qint64 availableStorageBytes READ availableStorageBytes NOTIFY settingsChanged)
    Q_PROPERTY(QString displayResolution READ displayResolution CONSTANT)
public:
    explicit SettingsStore(QObject *parent = nullptr);
    ~SettingsStore() override;
    bool fullScreen() const;
    double volume() const;
    QString dataPath() const;
    qint64 availableStorageBytes() const;
    QString displayResolution() const;
    Q_INVOKABLE void setFullScreen(bool enabled);
    Q_INVOKABLE void setVolume(double volume);
    Q_INVOKABLE void refreshStorage();
    Q_INVOKABLE void resetDefaults();
signals:
    void settingsChanged();
private:
    void save();
    std::unique_ptr<QSettings> m_settings;
    bool m_fullScreen = true;
    double m_volume = 0.7;
    qint64 m_availableStorageBytes = 0;
};

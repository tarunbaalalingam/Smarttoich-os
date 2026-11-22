#pragma once
#include <QObject>
#include <QString>
#include <memory>
class QSettings;
class FirstBootStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool completed READ completed NOTIFY stateChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY stateChanged)
public:
    explicit FirstBootStore(QObject *parent = nullptr);
    ~FirstBootStore() override;
    bool completed() const;
    QString deviceName() const;
    Q_INVOKABLE bool completeSetup(const QString &deviceName);
signals:
    void stateChanged();
private:
    std::unique_ptr<QSettings> m_settings;
    bool m_completed = false;
    QString m_deviceName;
};

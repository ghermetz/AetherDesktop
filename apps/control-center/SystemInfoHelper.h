#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

/**
 * @brief Provides live OS, hardware, display, network, and audio info for aether-settings.
 */
class SystemInfoHelper : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString kernelVersion READ kernelVersion CONSTANT)
    Q_PROPERTY(QString cpuModel READ cpuModel CONSTANT)
    Q_PROPERTY(QString memoryTotal READ memoryTotal CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)
    Q_PROPERTY(QString sessionType READ sessionType CONSTANT)
    Q_PROPERTY(QVariantList displays READ displays NOTIFY displaysChanged)
    Q_PROPERTY(QVariantList networkInterfaces READ networkInterfaces NOTIFY networkInterfacesChanged)

public:
    explicit SystemInfoHelper(QObject *parent = nullptr);

    QString osName() const;
    QString kernelVersion() const;
    QString cpuModel() const;
    QString memoryTotal() const;
    QString qtVersion() const;
    QString sessionType() const;
    QVariantList displays() const;
    QVariantList networkInterfaces() const;

    Q_INVOKABLE void refreshDisplays();
    Q_INVOKABLE void setPrimaryDisplay(const QString &name);
    Q_INVOKABLE void moveDisplay(const QString &name, int delta);
    Q_INVOKABLE void applyDisplayPositions(const QVariantList &positions);
    Q_INVOKABLE void setDisplayScale(const QString &name, double scale);
    Q_INVOKABLE void refreshNetwork();
    Q_INVOKABLE void setAudioVolume(int percent);

Q_SIGNALS:
    void displaysChanged();
    void networkInterfacesChanged();

private:
    static QString readCpuModel();
    static QString readMemoryTotal();

    QString m_cpuModel;
    QString m_memoryTotal;
    QVariantList m_displays;
    QVariantList m_networkInterfaces;
};

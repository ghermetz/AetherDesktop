#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QStringList>

/**
 * @brief Resolves and launches desktop utilities and native Aether binaries.
 */
class AppLauncher : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit AppLauncher(QObject *parent = nullptr);

    Q_INVOKABLE QString resolveExecutable(const QStringList &candidates) const;
    Q_INVOKABLE bool launch(const QStringList &candidates, const QStringList &args = {});
    Q_INVOKABLE bool launchDesktopApp(const QString &appId, const QStringList &fallbackCmds = {});
    Q_INVOKABLE void logoutSession();
    Q_INVOKABLE void lockSession();
    Q_INVOKABLE void suspendSystem();
    Q_INVOKABLE void rebootSystem();
    Q_INVOKABLE void powerOffSystem();
};

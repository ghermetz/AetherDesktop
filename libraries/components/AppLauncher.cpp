#include "AppLauncher.h"
#include "DesktopAppModel.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>

AppLauncher::AppLauncher(QObject *parent)
    : QObject(parent)
{
}

QString AppLauncher::resolveExecutable(const QStringList &candidates) const
{
    const QString binDir = QCoreApplication::applicationDirPath();
    for (const QString &candidate : candidates) {
        if (candidate.isEmpty()) {
            continue;
        }
        const QString localBin = QDir(binDir).filePath(candidate);
        if (QFileInfo::exists(localBin) && QFileInfo(localBin).isExecutable()) {
            return localBin;
        }
        const QString systemBin = QStandardPaths::findExecutable(candidate);
        if (!systemBin.isEmpty()) {
            return systemBin;
        }
    }
    return {};
}

bool AppLauncher::launch(const QStringList &candidates, const QStringList &args)
{
    const QString exe = resolveExecutable(candidates);
    if (exe.isEmpty()) {
        return false;
    }
    return QProcess::startDetached(exe, args);
}

bool AppLauncher::launchDesktopApp(const QString &appId, const QStringList &fallbackCmds)
{
    if (!appId.isEmpty()) {
        QString desktopName = appId;
        if (!desktopName.endsWith(QStringLiteral(".desktop"))) {
            desktopName += QStringLiteral(".desktop");
        }
        QString desktopPath = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, desktopName);
        if (desktopPath.isEmpty()) {
            const QStringList flatpakAppDirs = {
                QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/share/applications"),
                QStringLiteral("/var/lib/flatpak/exports/share/applications")
            };
            for (const QString &dir : flatpakAppDirs) {
                const QString candidate = dir + QLatin1Char('/') + desktopName;
                if (QFileInfo::exists(candidate)) {
                    desktopPath = candidate;
                    break;
                }
            }
        }
        if (!desktopPath.isEmpty()) {
            QFile f(desktopPath);
            if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QTextStream in(&f);
                bool inDesktopEntry = false;
                QString execLine;
                QString workingDir;
                while (!in.atEnd()) {
                    const QString line = in.readLine().trimmed();
                    if (line.startsWith(QLatin1Char('['))) {
                        inDesktopEntry = (line == QStringLiteral("[Desktop Entry]"));
                        continue;
                    }
                    if (!inDesktopEntry) continue;
                    if (line.startsWith(QStringLiteral("Exec=")) && execLine.isEmpty()) {
                        execLine = line.mid(5).trimmed();
                    } else if (line.startsWith(QStringLiteral("Path=")) && workingDir.isEmpty()) {
                        workingDir = line.mid(5).trimmed();
                    }
                }
                if (!execLine.isEmpty()) {
                    QStringList parts = DesktopAppModel::cleanExecArgs(execLine);
                    if (!parts.isEmpty()) {
                        const QString program = parts.takeFirst();
                        if (QProcess::startDetached(program, parts, workingDir)) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return launch(fallbackCmds);
}

void AppLauncher::logoutSession()
{
    const QByteArray sessionId = qgetenv("XDG_SESSION_ID");
    if (qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains(QStringLiteral("KDE"))
        && !qEnvironmentVariable("XDG_CURRENT_DESKTOP").startsWith(QStringLiteral("Aether"))) {
        if (!QStandardPaths::findExecutable(QStringLiteral("qdbus-qt6")).isEmpty()) {
            QProcess::startDetached(QStringLiteral("qdbus-qt6"),
                                    {QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("logout")});
            return;
        }
    }
    if (!sessionId.isEmpty()) {
        QProcess::startDetached(QStringLiteral("loginctl"),
                                {QStringLiteral("terminate-session"), QString::fromLocal8Bit(sessionId)});
    }
}

void AppLauncher::lockSession()
{
    QProcess::startDetached(QStringLiteral("loginctl"), {QStringLiteral("lock-session")});
}

void AppLauncher::suspendSystem()
{
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("suspend")});
}

void AppLauncher::rebootSystem()
{
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
}

void AppLauncher::powerOffSystem()
{
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("poweroff")});
}

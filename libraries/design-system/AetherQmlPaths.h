#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QQmlEngine>

/**
 * @brief Registers the QML import path that serves the Aether modules to this executable.
 *
 * The first directory that actually contains @p moduleName is used, so that:
 *  - an installed binary loads the modules installed next to it (<prefix>/<libdir>/qml),
 *  - a build-tree binary loads <build>/qml,
 *  - and only when neither exists does the compile-time path remain, which keeps the historical
 *    behaviour for binaries installed before the modules were packaged.
 */
inline void addAetherQmlImportPath(QQmlEngine &engine, const QString &moduleName)
{
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QStringList candidates = {
        QDir(appDir.absoluteFilePath(QStringLiteral("../" AETHER_INSTALL_LIBDIR "/qml"))).absolutePath(),
        QDir(appDir.absoluteFilePath(QStringLiteral("qml"))).absolutePath(),
        QDir(QStringLiteral(AETHER_QML_IMPORT_DIR)).absolutePath(),
    };
    for (const QString &dir : candidates) {
        if (QFileInfo::exists(dir + QLatin1Char('/') + moduleName + QStringLiteral("/qmldir"))) {
            engine.addImportPath(dir);
            return;
        }
    }
    engine.addImportPath(QStringLiteral(AETHER_QML_IMPORT_DIR));
}

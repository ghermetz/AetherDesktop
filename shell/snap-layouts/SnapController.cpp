#include "SnapController.h"

#include <QDBusInterface>
#include <QDBusReply>
#include <QFile>
#include <QStandardPaths>
#include <QTextStream>

SnapController::SnapController(QObject *parent)
    : QObject(parent)
{
}

QString SnapController::generateKWinScript(int layoutType)
{
    QString rectsExpr;
    switch (layoutType) {
    case TwoColumns:
        rectsExpr = QStringLiteral(
            "[[0, 0, 0.5, 1.0], [0.5, 0, 0.5, 1.0]]");
        break;
    case MainPlusTwo:
        rectsExpr = QStringLiteral(
            "[[0, 0, 0.55, 1.0], [0.55, 0, 0.45, 0.5], [0.55, 0.5, 0.45, 0.5]]");
        break;
    case ThreeColumns:
        rectsExpr = QStringLiteral(
            "[[0, 0, 0.333, 1.0], [0.333, 0, 0.334, 1.0], [0.667, 0, 0.333, 1.0]]");
        break;
    case FourCorners:
        rectsExpr = QStringLiteral(
            "[[0, 0, 0.5, 0.5], [0.5, 0, 0.5, 0.5], [0, 0.5, 0.5, 0.5], [0.5, 0.5, 0.5, 0.5]]");
        break;
    case CenterFocus:
        rectsExpr = QStringLiteral(
            "[[0.25, 0, 0.5, 1.0], [0, 0, 0.25, 1.0], [0.75, 0, 0.25, 1.0]]");
        break;
    default:
        rectsExpr = QStringLiteral("[[0, 0, 0.5, 1.0], [0.5, 0, 0.5, 1.0]]");
        break;
    }

    return QStringLiteral(
        "(function() {\n"
        "  var rects = %1;\n"
        "  var wins = workspace.windowList().filter(function(w) {\n"
        "    return w.normalWindow && !w.minimized && !w.skipTaskbar\n"
        "      && (w.desktops.length === 0 || w.desktops.indexOf(workspace.currentDesktop) !== -1);\n"
        "  });\n"
        "  if (workspace.activeWindow && wins.indexOf(workspace.activeWindow) > 0) {\n"
        "    var idx = wins.indexOf(workspace.activeWindow);\n"
        "    wins.splice(idx, 1);\n"
        "    wins.unshift(workspace.activeWindow);\n"
        "  }\n"
        "  var count = Math.min(wins.length, rects.length);\n"
        "  var gap = 6;\n"
        "  for (var i = 0; i < count; i++) {\n"
        "    var w = wins[i];\n"
        "    var area = workspace.clientArea(KWin.PlacementArea, w);\n"
        "    var r = rects[i];\n"
        "    if (w.fullScreen) w.fullScreen = false;\n"
        "    w.setMaximize(false, false);\n"
        "    w.frameGeometry = {\n"
        "      x: Math.round(area.x + r[0] * area.width + gap / 2),\n"
        "      y: Math.round(area.y + r[1] * area.height + gap / 2),\n"
        "      width: Math.round(r[2] * area.width - gap),\n"
        "      height: Math.round(r[3] * area.height - gap)\n"
        "    };\n"
        "  }\n"
        "})();\n"
    ).arg(rectsExpr);
}

bool SnapController::applyLayout(int layoutType)
{
    const QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    const QString scriptPath = (runtimeDir.isEmpty() ? QStringLiteral("/tmp") : runtimeDir)
        + QStringLiteral("/aether-snap-layout.js");

    QFile file(scriptPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&file);
    out << generateKWinScript(layoutType);
    file.close();

    QDBusInterface scripting(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/Scripting"),
        QStringLiteral("org.kde.kwin.Scripting"));
    if (!scripting.isValid()) {
        return false;
    }

    const QString pluginName = QStringLiteral("aether-snap");
    scripting.call(QStringLiteral("unloadScript"), pluginName);
    QDBusReply<int> loadReply = scripting.call(QStringLiteral("loadScript"), scriptPath, pluginName);
    if (!loadReply.isValid() || loadReply.value() < 0) {
        return false;
    }
    scripting.call(QStringLiteral("start"));
    return true;
}

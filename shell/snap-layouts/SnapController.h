#pragma once

#include <QObject>
#include <QQmlEngine>

/**
 * @brief Applies multi-window tiling layouts (2, 3, 4 windows) via KWin Scripting D-Bus.
 */
class SnapController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    enum LayoutType {
        TwoColumns = 0,
        MainPlusTwo = 1,
        ThreeColumns = 2,
        FourCorners = 3,
        CenterFocus = 4
    };
    Q_ENUM(LayoutType)

    explicit SnapController(QObject *parent = nullptr);

    Q_INVOKABLE bool applyLayout(int layoutType);
    static QString generateKWinScript(int layoutType);
};

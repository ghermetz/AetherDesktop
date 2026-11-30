#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QWindow>

/**
 * @brief Enables KWin/Wayland compositor background blur behind a QWindow.
 */
class GlassBlur : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QWindow *targetWindow READ targetWindow WRITE setTargetWindow NOTIFY targetWindowChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY cornerRadiusChanged)

public:
    explicit GlassBlur(QObject *parent = nullptr);

    QWindow *targetWindow() const;
    void setTargetWindow(QWindow *window);

    bool enabled() const;
    void setEnabled(bool enabled);

    int cornerRadius() const;
    void setCornerRadius(int radius);

Q_SIGNALS:
    void targetWindowChanged();
    void enabledChanged();
    void cornerRadiusChanged();

private:
    void updateBlur();

    QWindow *m_targetWindow = nullptr;
    bool m_enabled = true;
    int m_cornerRadius = 0;
};

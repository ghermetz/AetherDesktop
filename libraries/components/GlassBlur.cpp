#include "GlassBlur.h"

#include <KWindowEffects>
#include <QPainterPath>
#include <QRegion>

GlassBlur::GlassBlur(QObject *parent)
    : QObject(parent)
{
}

QWindow *GlassBlur::targetWindow() const
{
    return m_targetWindow;
}

void GlassBlur::setTargetWindow(QWindow *window)
{
    if (m_targetWindow == window) {
        return;
    }
    if (m_targetWindow) {
        disconnect(m_targetWindow, nullptr, this, nullptr);
    }
    m_targetWindow = window;
    if (m_targetWindow) {
        connect(m_targetWindow, &QWindow::widthChanged, this, &GlassBlur::updateBlur);
        connect(m_targetWindow, &QWindow::heightChanged, this, &GlassBlur::updateBlur);
        connect(m_targetWindow, &QWindow::visibleChanged, this, &GlassBlur::updateBlur);
    }
    Q_EMIT targetWindowChanged();
    updateBlur();
}

bool GlassBlur::enabled() const
{
    return m_enabled;
}

void GlassBlur::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    Q_EMIT enabledChanged();
    updateBlur();
}

int GlassBlur::cornerRadius() const
{
    return m_cornerRadius;
}

void GlassBlur::setCornerRadius(int radius)
{
    if (m_cornerRadius == radius) {
        return;
    }
    m_cornerRadius = radius;
    Q_EMIT cornerRadiusChanged();
    updateBlur();
}

void GlassBlur::updateBlur()
{
    if (!m_targetWindow) {
        return;
    }

    if (!m_enabled) {
        KWindowEffects::enableBlurBehind(m_targetWindow, false);
        return;
    }

    QRegion region;
    if (m_cornerRadius > 0 && m_targetWindow->width() > 0 && m_targetWindow->height() > 0) {
        QPainterPath path;
        path.addRoundedRect(QRectF(0, 0, m_targetWindow->width(), m_targetWindow->height()),
                            m_cornerRadius, m_cornerRadius);
        region = QRegion(path.toFillPolygon().toPolygon());
    }

    KWindowEffects::enableBlurBehind(m_targetWindow, true, region);
}

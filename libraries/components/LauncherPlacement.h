#pragma once

#include <QtGlobal>
#include <QString>

/**
 * @brief Where the Start menu opens, relative to the dock it was opened from.
 *
 * Full-width bar: the Start button sits at the bar's left end, so the menu opens above (or below, for a
 * top bar) that corner. Floating pill: the button is inside a pill centered on the screen, so the menu
 * is centered on it, just above the pill. The vertical margin clears the dock plus a small gap, measured
 * from the screen edge: the launcher surface uses exclusive zone -1, so the dock's reserved area does not
 * push it away a second time.
 *
 * The dock sizes (edge margin, height) mirror DockController::applyLayerShell.
 */
struct LauncherPlacement
{
    bool atTop = false;          ///< anchored to the top edge (dock at the top of the screen)
    bool centeredHoriz = false;  ///< centered on the screen (pill) instead of anchored to the left edge
    int verticalMargin = 0;      ///< distance from the anchored top or bottom edge
    int leftMargin = 0;          ///< distance from the left edge (full-width bar only)
};

inline LauncherPlacement launcherPlacementFor(bool dockFullWidth, const QString &dockPosition, int dockHeightSetting, int dockSideMargin)
{
    constexpr int edgeMargin = 6;  // dock to screen edge, pill and bar alike
    constexpr int gap = 6;         // dock to menu, as the dock is from the screen edge
    const int barHeight = qBound(40, dockHeightSetting, 84);
    const int dockHeight = dockFullWidth ? barHeight : qMax(56, barHeight + 8);

    LauncherPlacement placement;
    placement.atTop = (dockPosition == QStringLiteral("top"));
    placement.centeredHoriz = !dockFullWidth;
    placement.verticalMargin = edgeMargin + dockHeight + gap;
    placement.leftMargin = dockFullWidth ? qBound(0, dockSideMargin, 240) : 0;
    return placement;
}

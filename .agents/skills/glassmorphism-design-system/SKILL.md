---
name: glassmorphism-design-system
description: >-
  Design translucent glass surfaces for Aether Desktop on KWin Wayland: tint opacity
  per surface role, compositor blur, borders, highlights, shadows, layering and
  theme behaviour. Use when adding or retuning a glass surface, changing blur,
  opacity or border tokens, or reviewing visual depth and readability.
when_to_use: >-
  Use for any change to the Theme.colors glass* tokens, AetherGlassSurface, GlassBlur
  (KWindowEffects blur behind), window transparency, or whenever a surface must stay
  readable over an arbitrary wallpaper.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# Glassmorphism Design System (`glassmorphism-design-system`)

Token engineering rules live in `design-system-engineering`; animation rules in
`qml-animation-design`. This skill covers the visual and GPU behaviour of
translucent surfaces.

## How glass actually works in Aether (verified in code)

- The **compositor** blurs what is behind the window: `GlassBlur` calls
  `KWindowEffects::enableBlurBehind(window, true, region)` with a rounded-rectangle
  `QRegion` that follows the window's width and height
  (`libraries/components/GlassBlur.cpp`).
- The **client** draws only a semi-transparent tint, a 1 px border and a vertical
  highlight (`libraries/components/AetherGlassSurface.qml`). There is no in-QML
  background blur.
- Readability therefore depends on tint alpha, KWin's blur radius and the wallpaper.
  When blur is unavailable (effect disabled, other compositor), the tint alone must
  keep text readable — query `KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind)`
  and raise alpha when it is false.

## Opacity targets (dark theme — starting values, to be validated visually)

| Role | Surfaces | Alpha |
|:---|:---|:---|
| Canvas | Settings and Store windows | 92–100 % (nearly opaque) |
| Main surface | control panel, launcher, dialogs | 70–78 % |
| Cards | inside a surface | 80–88 % of the parent surface |
| Dock / pill | little text, always on screen | 60–68 % |
| Popups, tooltips, menus | transient | 90–94 % |
| Borders | all glass | white at 8–12 % |
| Highlight | top edge only | white at 15–22 % |

Light theme: same structure, 6–10 points higher alpha, borders black at 8–12 %.
High contrast: no transparency at all (the tokens are already opaque).

Rules: **more text → more opacity**; **transient → more opaque** (it overlays busy
content); **never raise transparency globally** to look "more glassy". Current code
defaults are far more transparent (`glassOpacity` 0.26, `bgSurface` 0.52,
`bgElevated` 0.62, border 0.28) — retuning is a deliberate design change with
before/after screenshots, not a drive-by edit.

## Blur cost (GPU)

- KWin's blur re-renders whenever the backdrop underneath changes. Large blurred
  surfaces (a fullscreen launcher) are the expensive case: keep them mostly opaque,
  or blur nothing and dim the background instead (`T.Overlay.modal`).
- The blur region must match the drawn shape: an oversized `QRegion` wastes fill
  rate. Keep corner radius and margins consistent with `AetherGlassSurface`.
- `MultiEffect { blurEnabled: true }` in QML is a client-side offscreen pass per
  frame. Do not use it to fake background blur behind a window.
- Measure before/after with `QSG_RENDER_TIMING=1` and
  `/sys/class/drm/card*/device/gpu_busy_percent`.

## Layering model (back to front)

1. Wallpaper (`aether-wallpaper`, layer background)
2. Compositor blur behind the surface region
3. Tint — `Theme.colors.glassTint`
4. Border — `Theme.colors.glassBorder`; top highlight — `Theme.colors.glassHighlight`
5. Content
6. Transient overlays (popups, tooltips): their own, more opaque glass

Shadows: one soft, diffuse shadow for floating surfaces (dock, launcher, popups).
Shadow tokens do not exist yet — add them to the design system before using any
shadow value twice.

## Motion

Open: `opacity` 0 → 1 and `scale` 0.98 → 1 with `Theme.motion.normal` (220 ms, OutCubic).
Close: `Theme.motion.fast`. Never animate blur radius or tint alpha continuously;
animate the root item's `opacity` and `scale` only.

## Validation

- Screenshots over three wallpapers in a nested `kwin_wayland`: near-black, near-white,
  high-detail photo; in dark, light and high-contrast themes.
- Composite contrast ≥ 4.5:1 for body text over the near-white and near-black
  wallpapers (alpha-composite the tint, then apply the WCAG ratio).
- Idle frame time unchanged (`QSG_RENDER_TIMING=1`: no continuous frames).
- Blur disabled in KWin (`blurEnabled=false`): text still readable.

## Anti-patterns

- Stacking several translucent rectangles to simulate blur (banding, extra overdraw).
- `opacity:` on a complex subtree to fade a surface (forces an offscreen buffer):
  animate the root item only.
- Fullscreen blurred launchers.
- Borders stronger than ~14 % white on dark glass.

## Security

Destroy a surface when it closes (the launcher and the control panel call `Qt.quit()`
on deactivation) so previews and thumbnails cannot linger on screen.

## References

- KWindowEffects (blur behind) — `kwindoweffects.h`: https://invent.kde.org/frameworks/kwindowsystem/-/blob/master/src/kwindoweffects.h
- Wayland background-effect protocol (staging): https://gitlab.freedesktop.org/wayland/wayland-protocols/-/tree/main/staging/ext-background-effect
- Qt Quick `MultiEffect`: https://doc.qt.io/qt-6/qml-qtquick-effects-multieffect.html
- Qt Quick performance (layers, opacity): https://doc.qt.io/qt-6/qtquick-performance.html
- Upstream `qt-qml` skill, "Performance and rendering" (installed).

---
name: wayland-development
description: >-
  Implement Wayland client integration, layer-shell surfaces, and protocol handling
  for Aether Desktop on Fedora 45. Use when positioning the dock, panel, launcher,
  or notifications, or when testing under Weston/KWin Wayland.
---

# Wayland Development (`wayland-development`)

## Scope
Covers Wayland architecture, `zwlr_layer_shell_v1` via `layer-shell-qt`, `xdg-shell`, `wp_fractional_scale_manager_v1`, and `wayland-protocols` integration for Aether Desktop.

## Version Compatibility
- **Target:** Wayland `1.26.0`, `wayland-protocols` `1.50`, `layer-shell-qt` `6.8.3`, `qt6-qtwayland` `6.11.2`.
- **Compositor verified on host:** KWin `6.8.3` exposes `wl_compositor` (v6), `xdg_wm_base` (v6), `zwlr_layer_shell_v1` (v5), `wp_fractional_scale_manager_v1` (v1), `ext_background_effect_manager_v1` (v1).

## Technical Knowledge
- **Layer Shell (`LayerShellQt::Window`):**
  - Use `LayerShellQt::Window::get(window)` on a `QWindow` / `QQuickWindow` before `show()`.
  - Configure `setLayer(LayerTop)` for dock/panel, `LayerOverlay` for launcher/notifications, `LayerBackground` for wallpaper/desktop.
  - Configure `setAnchors(...)`, `setExclusiveZone(...)` (for panels reserving screen space), and `setKeyboardInteractivity(...)`.
- **Multi-monitor:** Bind surfaces explicitly to `QScreen` (`window->setScreen(screen)`) and react to `QGuiApplication::screenAdded` / `screenRemoved`.

## Development Workflow
1. Verify compositor protocol support with `wayland-info`.
2. Create `QQuickWindow` / `QQmlApplicationEngine` surface.
3. Attach `LayerShellQt::Window` properties before calling `show()`.
4. Test both inside active KWin Wayland session (as an independent app) and inside nested `weston`.

## Recommended Commands
```bash
wayland-info | grep "interface:"
WAYLAND_DEBUG=1 ./build/bin/aether-dock 2>&1 | grep -E "zwlr_layer_shell|xdg_surface"
weston --width=1280 --height=720 &
WAYLAND_DISPLAY=wayland-1 ./build/bin/aether-dock
```

## Best Practices
- Never assume X11 global coordinates (`QWindow::setPosition` is a no-op on Wayland top-levels; use `layer-shell` anchors/margins or `xdg-popup`).
- Use `fractional-scale-v1` / Qt DPR (`devicePixelRatio`) instead of integer scaling hacks.

## Testing & Validation Procedures
- Verify exclusive zone reservation and multi-monitor placement on `HDMI-A-1` and `HDMI-A-2`.
- Run with `WAYLAND_DEBUG=1` to confirm zero protocol errors (`wl_display::error`).

## Common Errors & Troubleshooting
- **Window appears as normal floating window instead of dock/panel:** `LayerShellQt::Window::get()` was called *after* `show()`, or `QT_QPA_PLATFORM` is not `wayland`.
- **Popup clipped or misplaced:** Ensure parent `transientParent` is set for `Popup` / `Menu` windows.

## Security Considerations
- Wayland isolates client input and buffers by design; do not bypass this isolation or rely on XWayland (`xhost +`, `X11` keylogging).
- Use sanctioned portals (`xdg-desktop-portal`) for screenshots or screen sharing.

## References
- Wayland Book & Docs: https://wayland.freedesktop.org/docs/html/
- LayerShellQt: https://invent.kde.org/plasma/layer-shell-qt
- Wayland Protocols: https://gitlab.freedesktop.org/wayland/wayland-protocols

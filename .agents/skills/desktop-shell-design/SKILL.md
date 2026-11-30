---
name: desktop-shell-design
description: >-
  Architect and implement Aether Desktop's shell components: dock, top/bottom panel,
  application launcher, notifications, and workspace dashboard.
  Use when designing shell layout, multi-process vs single-process shell architecture, or shell IPC.
---

# Desktop Shell Design (`desktop-shell-design`)

## Scope
Covers the architecture of `shell/` (`dock/`, `panel/`, `notifications/`, `dashboard/`, `workspace/`) inspired by Deepin, UKUI, KDE Plasma 6, and GNOME without copying proprietary assets.

## Version Compatibility
- **Target:** Qt `6.11.2` + `layer-shell-qt` `6.8.3` + `zwlr_layer_shell_v1` (v5).

## Technical Knowledge
- **Modular Shell Architecture:**
  - `aether-panel`: Top status bar (workspace indicator, active app/title, clock/calendar, system tray / quick status).
  - `aether-dock`: Bottom animated application dock (pinned apps, running indicators, window previews, trash/separator).
  - `aether-launcher`: Fullscreen or centered modal application launcher (search, categories, keyboard-first navigation).
  - `aether-notifications`: Freedesktop `org.freedesktop.Notifications` D-Bus daemon + OSD overlay (volume, brightness).
- **Resilience:** Isolate crash-prone or heavy applets; support systemd user service restart (`Restart=on-failure`) in M8.

## Development Workflow
1. Build each shell component as an independent executable or modular plugin testable standalone on the current desktop.
2. Connect shell components to `services/` via D-Bus (`libraries/dbus/`), never via direct coupling.
3. Use `Aether.DesignSystem` tokens for spacing, radius, blur, and animations.

## Recommended Commands
```bash
# Run shell component standalone for testing
QT_QPA_PLATFORM=wayland ./build/bin/aether-dock
```

## Best Practices
- Support multi-monitor (`HDMI-A-1`, `HDMI-A-2`) cleanly: panel/dock placement configurable per primary or all outputs.
- Ensure keyboard accessibility (`Tab`, `Escape` to close launcher/popups).

## Testing & Validation Procedures
- Verify exclusive zones do not overlap maximized application windows.
- Verify launcher opens/closes smoothly at 60+ FPS with zero frame drops.

## Common Errors & Troubleshooting
- **Dock overlaps maximized windows:** Missing `setExclusiveZone(dockHeight + margin)` on `LayerShellQt::Window`.

## Security Considerations
- Sanitize notification body markup (`org.freedesktop.Notifications` allows limited HTML subset; escape or strip unsafe tags).

## Aether Reality Check (2026-11-30)

- `aether-notifications` and `shell/notifications` do not exist: the **dock owns
  `org.freedesktop.Notifications`**, the system tray and `org.aether.Shell`
  (`toggleLauncher()`, `toggleControlPanel()`) in a single process (PSS ≈ 184 MB).
  This contradicts ADR-001's isolation rationale: a defect in any of these takes down
  the taskbar.
- `aether-panel` is built and installed but started by nothing. The session runs
  `aether-wallpaper` plus `aether-dock --exclusive` under a supervision loop in
  `aether-session-init` (restart on crash every 0.5 s, without backoff).
- Launcher, control panel and snap layouts are short-lived `LayerOverlay` surfaces that
  call `Qt.quit()` when they lose activation.
- `apps/files` and `apps/system-monitor` are empty placeholders.
- Architecture decisions belong in `ARCHITECTURE.md`; keep it aligned with the code.

## References
- Freedesktop Desktop Entry & Notifications Spec: https://specifications.freedesktop.org/
- LayerShellQt: https://invent.kde.org/plasma/layer-shell-qt

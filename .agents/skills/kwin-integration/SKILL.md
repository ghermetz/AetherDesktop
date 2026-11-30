---
name: kwin-integration
description: >-
  Integrate Aether Desktop with KWin 6.8+ Wayland compositor for window management,
  taskbar/dock window tracking, virtual desktops, and compositor effects.
  Use when building window list models, KWin scripts, or session compositor integration.
---

# KWin Integration (`kwin-integration`)

## Scope
Covers KWin `6.8.3` integration on Fedora 45: window tracking (`org_kde_plasma_window_management`), virtual desktops (`org_kde_plasma_virtual_desktop_management`), KWin scripting/effects, and running Aether alongside or atop KWin.

## Version Compatibility
- **Target:** KWin `6.8.3` (`kwin-devel`, `kwayland-devel`, `layer-shell-qt-devel`), `kf6-kwindowsystem-devel` `6.32.0`.
- **Verified Protocols:** `org_kde_plasma_window_management` (v21), `org_kde_plasma_virtual_desktop_management` (v4), `ext_background_effect_manager_v1` (v1), `org_kde_kwin_blur_manager` / shadow / slide managers.

## Technical Knowledge
- **Window Tracking for Dock/Panel:** Use `org_kde_plasma_window_management` (via `KWayland` / custom Wayland client wrapper) to list open windows, track active state, minimize/restore, and read app IDs.
- **Background Blur & Effects:** Use `ext_background_effect_manager_v1` or `KWindowEffects::enableBlurBehind()` where supported by KWin.
- **KWin Scripts & Rules:** Store development KWin scripts locally in `~/.local/share/kwin/scripts/` or project `shell/` without modifying `/usr/share/kwin/`.

## Development Workflow
1. Prototype window management features against the live KWin 6.8.3 session using `qdbus-qt6 org.kde.KWin /KWin`.
2. Implement C++ Wayland client bindings for `plasma-window-management` in `libraries/` so the dock and switcher have real-time window state.
3. For M8 (dedicated session), configure `kwin_wayland` launch arguments and session environment in `packaging/session/`.

## Recommended Commands
```bash
kwin_wayland --version
qdbus-qt6 org.kde.KWin /KWin org.kde.KWin.supportInformation | head -n 40
journalctl --user -u plasma-kwin_wayland -n 50 --no-pager
```

## Best Practices
- Never restart or replace the user's active `kwin_wayland` session during normal development.
- Test custom KWin scripts or nested compositor configs in a nested `kwin_wayland --wayland-display aether-test` instance.

## Testing & Validation Procedures
- Verify dock window list updates when opening, minimizing, and closing apps.
- Verify no KWin compositor crashes or freezes in `journalctl --user -u plasma-kwin_wayland`.

## Common Errors & Troubleshooting
- **Missing `org_kde_plasma_window_management`:** Ensure running under KWin (Weston does not expose KDE-specific protocols; guard gracefully when testing in Weston).

## Security Considerations
- Restrict privileged Wayland protocols (like `plasma-window-management`) to trusted shell binaries in M8 session packaging.

## References
- KWin Developer Documentation: https://develop.kde.org/docs/plasma/kwin/
- KWin Repository: https://invent.kde.org/plasma/kwin

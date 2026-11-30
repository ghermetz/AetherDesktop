---
name: kde-frameworks
description: >-
  Integrate KDE Frameworks 6 (Kirigami, KConfig, KIO, KWindowSystem, KNotifications,
  KDBusAddons, KGlobalAccel) into Aether Desktop C++/QML modules on Fedora 45.
  Use when implementing settings persistence, file operations, global shortcuts, or notifications.
---

# KDE Frameworks 6 (`kde-frameworks`)

## Scope
Covers selective, modular usage of KDE Frameworks 6 (`KF6`) in Aether Desktop without turning Aether into a Plasma theme or Plasma widget collection.

## Version Compatibility
- **Target:** KDE Frameworks `6.32.0` on Fedora 45 (`kf6-*-devel`, `extra-cmake-modules 6.32.0`).
- **Packages:** `kf6-kirigami-devel`, `kf6-kconfig-devel`, `kf6-kio-devel`, `kf6-kwindowsystem-devel`, `kf6-knotifications-devel`, `kf6-kdbusaddons-devel`, `kf6-kglobalaccel-devel`, `kf6-kiconthemes-devel`.

## Technical Knowledge
- **KConfig:** Use `KConfigXT` (`.kcfg` + `.kcfgc`) for type-safe settings backed by `~/.config/aether/`.
- **KIO:** Use `KIO::ListJob`, `KIO::CopyJob`, and `KFileItem` for asynchronous, non-blocking file management in `apps/files/`.
- **KWindowSystem:** Use `KX11Extras` / `KWaylandExtras` / `KWindowSystem::isPlatformWayland()` for platform-aware window hints.
- **Kirigami:** Use `Kirigami.Page`, `Kirigami.ScrollablePage`, or `Kirigami.Units` selectively in native apps, styled to match `Aether.DesignSystem`.

## Development Workflow
1. Find required KF6 components in `CMakeLists.txt` via `find_package(KF6 REQUIRED COMPONENTS Config I18n ...)`.
2. Link targets against `KF6::ConfigCore`, `KF6::KIOFileWidgets`, etc.
3. Keep KF6 dependencies isolated behind Aether abstractions where possible so Aether's core shell remains clean.

## Recommended Commands
```bash
rpm -qa | grep "^kf6-.*-devel" | sort
cmake --find-package -DNAME=KF6Config -DCOMPILER_ID=GNU -DLANGUAGE=CXX -DMODE=EXIST
```

## Best Practices
- Always handle `KJob::result` signals asynchronously; never call `job->exec()` on the GUI thread.
- Store Aether configuration under `aetherrc` or `aether/` XDG config directories, never overwriting Plasma's `plasmarc`.

## Testing & Validation Procedures
- Verify `find_package(KF6 ...)` resolves cleanly with `CMAKE_PREFIX_PATH` standard on Fedora (`/usr/lib64/cmake`).
- Run unit tests using `QStandardPaths::setTestModeEnabled(true)` so `KConfig` tests never touch user config.

## Common Errors & Troubleshooting
- **Missing `KF6::...` target:** Verify the corresponding `kf6-*-devel` RPM is installed.
- **Blocking UI during KIO operations:** Replace synchronous `exec()` calls with `connect(job, &KJob::result, ...)`.

## Security Considerations
- Sanitize `QUrl` inputs passed to `KIO` jobs; restrict `file://` vs remote schemes where inappropriate.
- Never run `KIO` or GUI components as `root`.

## References
- KDE Frameworks 6 API: https://api.kde.org/frameworks/
- KDE Developer Docs: https://develop.kde.org/docs/

---
name: software-refactoring-expert
description: >-
  Refactor Aether Desktop safely: find and remove duplication, dead code, unused
  properties and oversized QML/C++ modules while preserving every public contract
  (QML API, D-Bus names, config keys, CLI flags). Use when a change is labeled
  refactor, dedupe, split, cleanup, or simplify.
when_to_use: >-
  Use when the task is to reduce duplication or complexity without changing behavior:
  splitting a large QML file, extracting a shared component or helper, deleting unused
  code, or consolidating repeated logic.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# Software Refactoring (`software-refactoring-expert`)

## Principle

The goal is less **duplication, complexity and maintenance cost** — not fewer lines.
Never compress readable code into dense one-liners, never replace explicit code with
metaprogramming, never drop a feature to simplify code.

## Public contracts that must not break (the compatibility fence)

| Contract | Where | Consumers |
|:---|:---|:---|
| QML module URIs (`Aether.DesignSystem`, `Aether.Components`, `Aether.Dock`, `Aether.Launcher`, `Aether.ControlPanel`, `Aether.Panel`, `Aether.SnapLayouts`, `Aether.Wallpaper`, `Aether.SettingsApp`, `Aether.Store`) | `qt_add_qml_module(… URI …)` | `loadFromModule()` in every `main.cpp` |
| Property, signal and method names of every `QML_ELEMENT` type | `libraries/`, `shell/`, `apps/` | QML files in other modules |
| D-Bus `org.aether.Shell` at `/AetherShell` (`toggleLauncher()`, `toggleControlPanel()`); `org.freedesktop.Notifications` (owned by the dock) | `shell/dock` | `kwinrc` `[ModifierOnlyShortcuts]`, `kglobalshortcutsrc`, every application |
| Keys of `aetherrc` (`Appearance/*`, `Dock/*`) | `AetherSettings` | user data — rename only with a migration |
| CLI flags `--exclusive`, `--pill`, `--distro-logo`, `--page=<n>` | `main.cpp` | `aether-session-init`, shortcuts |
| Image provider ids `image://theme/`, `image://winthumb/` | `main.cpp` | QML |
| Layer-shell scopes (`aether-dock`, `aether-launcher`, …) | `main.cpp` | KWin rules |
| Desktop-file names (`aether-launcher.desktop`, `aether-control-panel.desktop`, `aether-snap-layouts.desktop`) | `packaging/session` | `kglobalshortcutsrc` |
| Binary names (`aether-dock`, `aether-launcher`, `aether-control-panel`, `aether-snap-layouts`, `aether-wallpaper`, `aether-settings`, `aether-store`, `aether-panel`) | CMake targets | session script, install and uninstall scripts |

## Known duplication and dead code (2026-11 audit)

Verified by reading the code:

- **Layer-shell setup lambda** repeated in six `shell/*/main.cpp` files, and the
  per-screen window loop in `dock/main.cpp` and `workspace/main.cpp` → extract a
  small helper (configure layer, anchors, margins, keyboard interactivity, scope;
  create one window per `QScreen`) in a shared library.
- **`AetherSettings`** defaults appear three times (header initializers,
  `ensureConfigExists()`, `reload()`) and bounds twice (`reload()` and setters) →
  one table of key / default / bounds.
- **`Theme.qml`** syncs four properties with `AetherSettings` through three
  mechanisms (declarative binding, `onXChanged`, `Connections`) → one-way bindings
  plus setter functions.
- **Unused** (`aether-panel` is started by nothing; `AetherDialog` is used only by
  the gallery; `libraries/dbus`, `shell/notifications`, `shell/dashboard`,
  `apps/files`, `apps/system-monitor` contain only `.gitkeep`). Removing any of
  them requires explicit user confirmation.

The confirmed list of duplicated logic between modules is maintained in
`docs/audit/CODE_QUALITY_AUDIT.md`; verify line numbers with `git grep` before acting.

## Method

1. **Baseline first**: build, `ctest`, `ninja all_qmllint`, upstream linters,
   screenshots of the affected surfaces in a nested `kwin_wayland`, source line count.
2. **Locate duplication precisely** (`git grep -n`, line ranges). Duplicated *logic*
   (the same subprocess call built twice) matters more than duplicated *layout*.
3. **Rank** by (copies × change frequency × defect risk); fix the risky copies first.
4. **Small reversible steps, one concern per commit**:
   *extract* (new owner) → *delegate* (call sites use it) → *remove* (old copy) → *verify*.
5. **Split oversized files along existing seams**: `SettingsWindow.qml` (1 570 lines)
   → one file per page plus a shared page scaffold, the root file keeping navigation
   only (upstream `qt-qml` rule: extract around 150–200 lines or 3 nesting levels).
6. **Verify parity**: same tests green, lint count equal or lower, same screenshots,
   same D-Bus introspection output, same CLI behaviour.
7. **Record** in `docs/audit/REFACTORING_REPORT.md`: before/after line counts, what
   moved where, evidence.

## Measuring

```bash
git ls-files -- '*.qml' '*.cpp' '*.h' | xargs wc -l | tail -1                 # source lines
ninja -C build-audit-<name> all_qmllint | grep -c 'Warning:'                   # QML warnings
python3 .agents/skills/qt-qml-review/references/lint-scripts/qt_qml_lint.py --summary <files>
python3 .agents/skills/qt-cpp-review/references/lint-scripts/qt_review_lint.py --summary <files>
git diff --stat <baseline>..HEAD
```

## Rules of thumb

- If two copies have drifted (one has a fix the other lacks), that difference is the
  defect the refactor removes — record it.
- Do not introduce a new dependency, a new process or a plugin system to remove
  duplication.
- Never change behavior inside a refactor commit: file a separate fix with its own test.
- A rename is a separate, deliberate change.

## Validation

- `ctest` 3/3 plus any new tests; 0 compiler warnings; qmllint count not higher.
- D-Bus API unchanged: `busctl --user introspect org.aether.Shell /AetherShell`
  (compare inside the nested session before and after).
- Screenshots of each touched surface, before and after, in `docs/design/img/refactor/`.
- `aether-session-init` still finds every binary name it starts.

## Security

A refactor moves code; it must not widen privileges: a subprocess stays
unprivileged, a D-Bus method keeps its caller set, a path stays inside XDG directories.

## References

- Refactoring catalog (Martin Fowler): https://refactoring.com/catalog/
- Upstream `qt-qml` skill, "File organization" (installed).
- QML imports and modules: https://doc.qt.io/qt-6/qtqml-syntax-imports.html, https://doc.qt.io/qt-6/qtqml-modules-qmldir.html
- C++ Core Guidelines: https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines

---
name: design-system-engineering
description: >-
  Build and evolve Aether Desktop's design system (libraries/design-system,
  libraries/components): tokens, shared QML controls, typography, spacing, icon
  sizes, Qt Quick Controls style, theme switching and token lint. Use when adding a
  token, a reusable component, a theme or a control style.
when_to_use: >-
  Use when a color, size or duration appears in a third place, when a QML item tree is
  duplicated, when a Qt Quick Controls type is used unstyled, or when the theme or
  typography changes.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# Design System Engineering (`design-system-engineering`)

Visual behaviour of translucent surfaces is covered by `glassmorphism-design-system`;
general QML rules by the upstream `qt-qml` skill.

## Current state (verified 2026-11-30)

| Layer | Where | Content |
|:---|:---|:---|
| Semantic colors | `ThemeColors.qml` (object instantiated as `Theme.colors`) | ≈ 20 roles × 3 modes (Dark, Light, HighContrast); alpha through `Qt.rgba` |
| Typography | `ThemeTypography.qml` | `Inter`, `JetBrains Mono`; sizes 28 / 20 / 16 / 13 / 11 px. **Neither font is installed by default on Fedora.** |
| Spacing | `ThemeSpacing.qml` | xs 4, sm 8, md 12, lg 18 — plus `pill 9999`, which is a radius and sits in the wrong file |
| Radius | `ThemeRadius.qml` | xs 4, sm 8, md 12, lg 16, xl 24, xxl 32 |
| Motion | `ThemeMotion.qml` | fast 120, normal 220, slow 340 ms; all 0 when `reducedMotion` |
| Shadows, elevation, icon sizes, easing | — | **do not exist** |
| Components | `libraries/components/Aether*.qml` | Button (4 variants), Card, Dialog, GlassSurface, Switch, TextField |

QML access: `Theme.colors.textPrimary`, `Theme.spacing.md`, `Theme.radius.lg`,
`Theme.motion.normal`, `Theme.typography.bodySize`.

## Rules

1. **Three layers only**: primitive (numeric scales) → semantic (role per theme mode)
   → component (only when ≥ 2 components need the same value). No primitive is used
   directly outside `libraries/design-system`.
2. **A literal used three times becomes a token; used once, it stays local.**
3. **No hex color, raw pixel font size or raw duration outside the design system.**
   Known exceptions: `StoreWindow.qml` (27 literals), `DockWindow.qml` (6),
   `WallpaperWindow.qml` (4), `LauncherWindow.qml` (2), `tests/tst_design_system.qml` (3).
   Remove them; never add one. Check with
   `git grep -nE '"#[0-9A-Fa-f]{6,8}"' -- '*.qml' ':!libraries/design-system'`.
4. **Naming**: `Theme.colors.<role>`, `Theme.spacing.<step>`, `Theme.radius.<step>`,
   `Theme.motion.<step>`, `Theme.typography.<role>`; steps `xs sm md lg xl`.
5. **One mechanism for settings sync.** Token objects read from `AetherSettings` and
   are written back through setter functions. Never assign to a bound property from a
   `Connections` handler: the assignment silently destroys the binding.
6. **Controls are templates over `QtQuick.Templates`** (`import QtQuick.Templates as T`),
   set `Accessible.role` and `Accessible.name`, show a 2 px accent focus ring and
   animate with `Theme.motion.fast`. A new control ships with a gallery entry in
   `tests/gallery/Main.qml` and a case in `tests/tst_design_system.qml`.
7. **One Qt Quick Controls style.** The project configures none, so `Controls.Slider`,
   `Popup`, `Menu`, `MenuItem`, `ToolTip`, `ScrollView` and `CheckBox` render in the
   generic Basic style. Either provide an Aether style folder (templates selected at
   run time with `QQuickStyle::setStyle` / `QT_QUICK_CONTROLS_STYLE`) or wrap the types
   in `Aether*` components. Never place a raw Basic control next to an Aether control.
8. **Typography must exist on the target.** Either declare the Fedora packages
   (`rsms-inter-fonts`, `jetbrains-mono-fonts` — available in the Fedora 45
   repositories, not installed here) as dependencies and give each family a fallback
   list, or move the tokens to fonts that ship with Fedora. A family that fontconfig
   cannot resolve silently falls back to the default sans (`fc-match Inter` → Noto Sans).

## Adding a token (workflow)

1. Name the role ("elevated surface border"), not the value ("white 10 %").
2. Add it to the right token object for **all three modes**, with contrast verified.
3. Replace every occurrence; run the literal check above.
4. Extend `tests/tst_design_system.qml` with the expected value per mode.
5. Update `docs/design/DESIGN_SYSTEM.md` — the only code-accurate reference.

## Theme switching

`Theme.mode` (0 Dark, 1 Light, 2 HighContrast) persists as `Appearance/themeMode` in
`$XDG_CONFIG_HOME/aether/aetherrc` and propagates to every Aether process through the
`QFileSystemWatcher` in `AetherSettings`. Persisted keys are user data: never rename a
key without a migration.

## Validation

- `ninja -C build-audit-<name> all_qmllint` — baseline 1 734 warnings; never higher.
- `ctest -R tst_design_system` passes.
- `aether-gallery` (from the build tree, in a nested compositor) renders in Dark,
  Light and HighContrast; `fc-match` resolves each token family to the intended font.
- Scripted WCAG contrast check for every text/background token pair.
- Gallery screenshots at 100 % and 150 %.

## References

- Upstream `qt-qml` skill (installed): file organization, style-specific imports.
- Qt Quick Controls — customization: https://doc.qt.io/qt-6/qtquickcontrols2-customize.html
- Qt Quick Controls — styles: https://doc.qt.io/qt-6/qtquickcontrols2-styles.html
- QML module `qmldir` files and singletons: https://doc.qt.io/qt-6/qtqml-modules-qmldir.html
- Design Tokens Community Group: https://www.designtokens.org/
- KDE Human Interface Guidelines: https://develop.kde.org/hig/

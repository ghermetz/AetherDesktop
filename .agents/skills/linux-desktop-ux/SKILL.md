---
name: linux-desktop-ux
description: >-
  Apply UX, accessibility (a11y), usability, HiDPI, and interaction design standards
  for Aether Desktop. Use when designing or reviewing UI layouts, keyboard navigation,
  contrast, focus rings, or component ergonomics.
---

# Linux Desktop UX & Accessibility (`linux-desktop-ux`)

## Scope
Covers visual ergonomics, keyboard navigation, screen reader / AT-SPI2 accessibility, HiDPI scaling, and consistent interaction patterns across `shell/` and `apps/`.

## Version Compatibility
- **Target:** Qt `6.11.2` (`Accessible` attached property), `wp_fractional_scale_manager_v1`, WCAG 2.1 AA contrast standards.

## Technical Knowledge
- **Accessibility (`Accessible`):** Every interactive QML control (`Button`, `IconButton`, dock item, launcher tile) must set `Accessible.role`, `Accessible.name`, and `Accessible.description`.
- **Keyboard Navigation:** Full `Tab` / `Shift+Tab` focus chain, `activeFocusOnTab: true`, visible focus ring (`2px` accent outline), `Escape` to dismiss popups/menus.
- **HiDPI & Multi-resolution:** Use logical density-independent units from `Aether.DesignSystem` (4px/8px grid); never hardcode raw physical pixels for fonts or icons.
- **Contrast:** Minimum `4.5:1` for normal text, `3:1` for large text and UI icons in Dark, Light, and High-Contrast themes.

## Development Workflow
1. Consult `docs/DESIGN_SYSTEM.md` before designing any new view.
2. Verify keyboard-only navigation (mouse unplugged test).
3. Test at 100% (1x) and 150%/200% scaling.

## Recommended Commands
```bash
# Inspect accessibility tree on Linux
QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1 ./build/bin/aether-launcher
```

## Best Practices
- Support `prefers-reduced-motion` / Aether animation-disable toggle for accessibility.
- Provide clear hover, pressed, focused, and disabled states for every interactive element.

## Testing & Validation Procedures
- Tab through every screen and confirm focus never gets trapped or lost.
- Verify contrast ratios for both Dark and Light palettes.

## Common Errors & Troubleshooting
- **Focus lost when opening popup:** Explicitly call `forceActiveFocus()` on the popup's primary input (e.g., launcher search bar).

## Security Considerations
- Ensure password/PIN fields use `TextInput.Password` and disable predictive input/logging.

## Aether Accessibility Additions (2026-11-30)

Verified state: outside `libraries/components`, `Accessible.*` appears only in
`shell/dock/DockWindow.qml` (4×); the launcher has 5 bare `MouseArea`s with none; the
dock and the panel use `KeyboardInteractivityNone`, so they can never take keyboard focus.

- **A custom clickable item needs three things**: `Accessible.role` +
  `Accessible.name`, `activeFocusOnTab: true` (or explicit focus handling), and
  `Keys.onPressed` for Enter/Space/Escape. A `MouseArea` alone is invisible to
  keyboards and screen readers.
- **List items act like buttons** for assistive technology: `Accessible.role:
  Accessible.ListItem`, `Accessible.name` = visible label, activation on Enter.
- **Keyboard interactivity**: a surface the user must operate with a keyboard uses
  `LayerShellQt::Window::KeyboardInteractivityOnDemand`.
- **Screen reader on this host**: `orca` is installed; run the binary with
  `QT_LINUX_ACCESSIBILITY_ALWAYS_ON=1` in a nested compositor and check that names are
  announced. `accerciser` is not installed.
- **Never hard-code a locale**: no `Qt.locale("fr_FR")` (present in
  `shell/panel/PanelWindow.qml`), no `LANG` forced by session scripts.
- **Contrast is computed, not guessed** (WCAG relative luminance). Measured on the
  current tokens: white on dark `accentPrimary #3B82F6` = **3.68:1**, on
  `accentHover #60A5FA` = **2.54:1** (the hovered Primary button), on
  `statusSuccess #22C55E` = 2.28:1, `statusWarning #F59E0B` = 2.15:1 — all below
  4.5:1 for 13 px text. Body text is fine (17.1:1 / 8.0:1 dark, 16.4:1 / 6.3:1 light).
  Use dark text on light accents, or a darker accent under white text.
- **Scale test**: `QT_SCALE_FACTOR=1.5` and `2` in a nested `kwin_wayland`.

## References
- Qt Accessibility Docs: https://doc.qt.io/qt-6/accessible.html
- WCAG 2.1 Guidelines: https://www.w3.org/WAI/WCAG21/quickref/
- Freedesktop Icon Naming Spec: https://specifications.freedesktop.org/icon-naming-spec/latest/

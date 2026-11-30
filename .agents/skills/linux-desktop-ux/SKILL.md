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

## References
- Qt Accessibility Docs: https://doc.qt.io/qt-6/accessible.html
- WCAG 2.1 Guidelines: https://www.w3.org/WAI/WCAG21/quickref/
- Freedesktop Icon Naming Spec: https://specifications.freedesktop.org/icon-naming-spec/latest/

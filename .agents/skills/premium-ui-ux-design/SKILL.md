---
name: premium-ui-ux-design
description: >-
  Design and audit Aether Desktop's user experience (dock, launcher, control
  panel, settings, store, shell surfaces): visual hierarchy, navigation,
  interaction feedback, consistency and keyboard workflows. Use when adding or
  changing a view, a flow, a dialog or a shell surface, or when reviewing UX.
when_to_use: >-
  Use whenever a change alters what the user sees or how they reach a function
  (layout, ordering, labelling, focus, confirmation, empty or error states), and for
  any UI review of shell/ or apps/.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# Premium UI/UX Design for Aether (`premium-ui-ux-design`)

General UI-design and WCAG 2.2 rules are owned by the upstream `qt-ui-design`
skill; accessibility mechanics by `linux-desktop-ux`; tokens and translucent
surfaces by `design-system-engineering` and `glassmorphism-design-system`.
This skill defines Aether's own product rules.

## Identity — what Aether is

Elegant, calm, GPU-light: Deepin's poise, a macOS-like dock, GNOME-clear settings,
KDE's system depth — but recognisably Aether (dark translucent surfaces, one accent
blue, disciplined spacing). Never copy another desktop's assets or layout one-to-one,
and never add gradients, glows or shadow stacks to look "premium".

## Product rules (every view)

1. **One primary action per screen** — the only filled (`AetherButton.Variant.Primary`) button.
2. **Show real state.** Every toggle, slider and list reflects the actual system state
   (D-Bus or subprocess result), not an optimistic guess. On failure, restore the
   previous state and show a non-blocking message.
3. **Feedback within 100 ms** for every click, hover and key press: press state,
   focus ring, `Theme.motion.fast`.
4. **Destructive or privileged actions confirm** (unpin all, reset, remove an app,
   power actions) with an `AetherDialog` naming the target and the consequence.
5. **Every asynchronous list has four designed states**: loading, populated, empty, error.
6. **Progressive disclosure**: quick actions in the control panel, full configuration
   in Settings. The same topic must not offer different capabilities in both without
   a reason.
7. **Labels**: names the system already uses (« Wi-Fi », « Bluetooth », « Son »),
   sentence case, no all-caps except acronyms; every user-visible string in `qsTr()`.

## Shell-surface rules (layer-shell windows)

- Opening a surface puts focus where the user will act: the search field (launcher),
  the first control (control panel).
- `Escape` always closes. A surface never traps focus; closing on loss of activation
  after a short grace period is the project convention (`closeOnDeactivateTimer`, 60 ms).
- After closing, focus must return to the previously active window — verify in a
  nested `kwin_wayland`, do not assume.
- A surface that accepts keyboard input uses
  `LayerShellQt::Window::KeyboardInteractivityOnDemand`. The dock and the panel use
  `None` today: change that only together with a complete keyboard model
  (arrow keys, Enter, Escape, visible focus ring).
- Never rely on absolute screen coordinates: anchors and margins only.

## Review protocol (apply to every UX change)

1. **Keyboard-only walk**: Tab / Shift+Tab, arrows, Enter, Escape. Every action
   reachable, focus always visible, never trapped.
2. **Contrast — computed, not eyeballed**: text ≥ 4.5:1 on its real background. For
   glass, composite the tint over a worst-case wallpaper before computing.
3. **Scale**: 100 %, 150 %, 200 % (`QT_SCALE_FACTOR=1.5`) in a nested `kwin_wayland`:
   nothing clipped, no raw pixel sizes for text or icons.
4. **Motion**: every animation uses `Theme.motion.*` (0 ms when
   `AetherSettings.reducedMotion` is set).
5. **Themes**: one screenshot per theme (dark, light, high-contrast), same size,
   stored under `docs/design/img/`.
6. **Consistency**: spacing on the 4/8 grid, radii from `Theme.radius`, one type
   scale, icons at 16/20 px (symbolic) or 32/48 px (applications).

## Anti-patterns already present (2026-11 audit) — do not add more

- Bare `MouseArea` items without `Accessible.role/name`, `activeFocusOnTab` or key
  handling (launcher, dock).
- Raw `Controls.Slider`, `Popup`, `Menu`, `ToolTip` in the generic Basic style next to
  custom Aether controls.
- Hard-coded `Qt.locale("fr_FR")` and a session script that forces `LANG=fr_FR.UTF-8`.
- Single QML files of 1 000–1 500 lines holding a dozen screens.

## Workflow

1. State the user's task in one sentence; list the steps it takes today.
2. Remove steps before polishing the remaining ones.
3. Prototype new components in `tests/gallery/Main.qml` first.
4. Validate with the review protocol; attach before/after screenshots.

## Validation checklist

- [ ] Keyboard-only path complete; focus visible at every step
- [ ] Contrast ≥ 4.5:1 (text) and ≥ 3:1 (large text, UI icons) in all three themes
- [ ] Loading / empty / error states designed for every asynchronous list
- [ ] Destructive actions confirmed
- [ ] No new hard-coded color, size or duration
- [ ] Screenshots at 100 % and 150 %, dark and light, attached

## Security and privacy

- Never render remote or system-provided text as rich text/HTML.
- Never show a secret on screen or in a tooltip; password fields use echo mode.

## References

- Upstream `qt-ui-design` skill (installed): design principles, WCAG 2.2, audit instructions.
- KDE Human Interface Guidelines: https://develop.kde.org/hig/
- GNOME Human Interface Guidelines: https://developer.gnome.org/hig/
- W3C WAI — WCAG: https://www.w3.org/WAI/standards-guidelines/wcag/
- Freedesktop notification specification (markup subset): https://specifications.freedesktop.org/notification-spec/latest/

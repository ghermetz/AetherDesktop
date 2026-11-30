---
name: qml-animation-design
description: >-
  Design GPU-accelerated Qt Quick animations, transitions, and blur/translucency
  effects for Aether Desktop. Use when implementing dock magnification, launcher
  transitions, panel popups, or RHI/shader effects on AMD Radeon GPUs.
---

# QML Animation & Shader Design (`qml-animation-design`)

## Scope
Covers Qt Quick `NumberAnimation`, `SpringAnimation`, `Behavior`, `Transition`, `MultiEffect`, and Qt Shader Tools (`qsb`) optimized for AMD RADV/Mesa OpenGL & Vulkan RHI.

## Version Compatibility
- **Target:** Qt `6.11.2` (`qt6-qtshadertools-devel`, `QtQuick.Effects.MultiEffect`), Mesa `26.2.7` (AMD Radeon RX 7600 XT / Navi 33).

## Technical Knowledge
- **GPU-Friendly Properties:** Animate `opacity`, `scale`, `x`/`y` (`transform`), and `rotation` — avoid animating `width`/`height` or `Layout.*` properties in hot loops as they trigger layout/texture reallocations.
- **Qt 6 `MultiEffect`:** Prefer `MultiEffect` (backed by precompiled RHI shaders) over legacy `Qt5Compat.GraphicalEffects`.
- **Motion Curves:** Use `Aether.DesignSystem` standard durations (`120ms` micro, `220ms` standard, `340ms` modal) and `Easing.OutCubic` / `Easing.InOutCubic`.
- **Reduced Motion:** Bind animation durations to `Theme.animationsEnabled ? duration : 0`.

## Development Workflow
1. Prototype motion with `Behavior on` or `Transition` using `Theme.motion` tokens.
2. Profile frame times with `QSG_RENDER_TIMING=1` or Qt Quick Scene Graph visualizers.

## Recommended Commands
```bash
QSG_INFO=1 QSG_RENDER_TIMING=1 ./build/bin/aether-dock
```

## Best Practices
- Set `layer.enabled: true` only when applying a shader/opacity group to a complex subtree, and disable it when idle to save VRAM.
- Precompile custom `.frag` shaders at build time via `qt_add_shaders()`.

## Testing & Validation Procedures
- Verify 60 FPS steady frame pacing on `HDMI-A-1` (`1920x1080@60Hz`) with zero scene-graph warnings.

## Common Errors & Troubleshooting
- **Janky dock resize:** Caused by animating `width`/`height` of delegates instead of `scale` + `transformOrigin: Item.Bottom`.

## Security Considerations
- Keep custom GLSL/Vulkan shaders bounded and free of infinite loops to prevent GPU hang/reset (`amdgpu` ring timeout).

## References
- Qt Quick Animations: https://doc.qt.io/qt-6/qtquick-statesanimations-animations.html
- Qt Quick `MultiEffect`: https://doc.qt.io/qt-6/qml-qtquick-effects-multieffect.html
- Qt Shader Tools: https://doc.qt.io/qt-6/qtshadertools-index.html

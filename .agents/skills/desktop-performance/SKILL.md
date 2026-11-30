---
name: desktop-performance
description: >-
  Profile and optimize CPU, RAM, VRAM, and GPU rendering performance for Aether
  Desktop on Fedora 45 (AMD Ryzen + Radeon RX 7600 XT).
  Use when diagnosing frame drops, memory leaks, high CPU/GPU usage, or startup latency.
---

# Desktop Performance & Profiling (`desktop-performance`)

## Scope
Covers CPU, RAM, GPU/RHI rendering, startup time, and memory leak profiling for Qt 6/QML C++ and Rust services.

## Version Compatibility
- **Target:** Qt `6.11.2`, Mesa `26.2.7` (AMD `radeonsi`), `valgrind 3.28.0`, `gdb 18.1`, `mangohud 0.8.3`.

## Technical Knowledge
- **Qt Scene Graph:** Use `QSG_INFO=1` to verify hardware RHI backend (OpenGL/Vulkan) and `QSG_RENDER_TIMING=1` to inspect sync/render/swap times.
- **Memory Profiling:** Use `valgrind --tool=massif` / `memcheck` for C++ leaks; `cargo bench` / `heaptrack` for Rust.
- **AMD GPU Monitoring:** Inspect GPU/VRAM utilization via `/sys/class/drm/card*/device/gpu_busy_percent` or `radeontop` / `LACT`.
- **Targets:** Shell idle RAM < 150 MB, launcher open latency < 50 ms, steady 60 FPS on `1920x1080@60Hz`.

## Development Workflow
1. Measure baseline before optimizing (`QSG_RENDER_TIMING=1`, `/usr/bin/time -v`).
2. Identify bottleneck (CPU binding eval, texture upload, D-Bus roundtrip).
3. Fix and re-measure.

## Recommended Commands
```bash
QSG_INFO=1 QSG_RENDER_TIMING=1 ./build/bin/aether-dock
valgrind --leak-check=full --show-leak-kinds=all ./build/bin/aether-test
```

## Best Practices
- Avoid synchronous D-Bus or filesystem I/O on the QML main thread.
- Use `Image.asynchronous: true` and `sourceSize` matching display size for wallpapers/thumbnails.

## Testing & Validation Procedures
- Run automated benchmarks in `tests/` and verify zero memory growth over repeated open/close cycles of launcher/menus.

## Common Errors & Troubleshooting
- **Software rendering fallback (`llvmpipe`):** Check `QSG_INFO=1` output; verify Mesa `radeonsi` and `libwayland-egl` are active.

## Security Considerations
- Strip debug/profiling environment variables (`QSG_RENDER_TIMING`, `WAYLAND_DEBUG`) in production session units.

## References
- Qt Performance Considerations: https://doc.qt.io/qt-6/qtquick-performance.html
- Valgrind Manual: https://valgrind.org/docs/manual/manual.html

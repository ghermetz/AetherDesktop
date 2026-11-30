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

## Aether Measurement Protocol (2026-11-30, verified on this host)

Tools present: `perf`, `sysprof`, `valgrind`, `strace`, `gdb`, `qmlprofiler-qt6`,
`mangohud`, `orca`. Absent (install only with user approval): `heaptrack`,
`clang-tidy`, `cargo-flamegraph`, `radeontop`, `renderdoc`.

| Dimension | Command | What to read |
|:---|:---|:---|
| Idle CPU | `top -b -n 4 -d 3 -p <pid>` (drop sample 1: lifetime average) | instantaneous %CPU of samples 2–4 |
| RAM | `awk '/^Pss:/{print $2}' /proc/<pid>/smaps_rollup` | PSS in KiB; RSS overstates (dock: RSS 301 MB vs PSS 184 MB) |
| CPU hotspots | `perf record -g -p <pid> -- sleep 20 && perf report --no-children` | top symbols |
| Heap growth | `valgrind --tool=massif <binary>` (slow — short scenarios) | allocation sites |
| QML | upstream `qt-qml-profiler` skill (`qmlprofiler-qt6`) | binding and JS hotspots |
| Frames | `QSG_INFO=1 QSG_RENDER_TIMING=1 <binary>` | RHI backend; sync/render/swap ms; idle = no output |
| Broken bindings | `QT_LOGGING_RULES="qt.qml.binding.removal.info=true" <binary>` | every imperative assignment that destroyed a binding |
| Startup | `strace -c -f -o /tmp/aether.strace <binary>` | syscalls and file reads before first paint |
| GPU | `cat /sys/class/drm/card*/device/gpu_busy_percent` | % busy, idle vs animating |

Run shell binaries only in a nested `kwin_wayland` (`software-quality-testing`).

### Baseline (commit `3db8288`, live session)

- `aether-dock --exclusive`: PSS 184 MB, RSS 301 MB, 63 threads, idle CPU 0.0–0.3 %.
- `aether-wallpaper`: PSS 44 MB, RSS 135 MB, 26 threads, idle CPU 0.0 %.
- `kwin_wayland`: 6.6–8.6 % CPU while idle.
- The dock process owns notifications, the tray, `org.aether.Shell` and the taskbar.

### Known hotspots (verified in code)

- Dock: `Timer` 5000 ms → `trayBackend.refreshNetwork()` spawns a subprocess every
  5 s per screen instead of subscribing to NetworkManager `PropertiesChanged`.
- Dock, panel, control panel: 1000 ms clock timers for an `HH:mm` string.
- `ThemeIconProvider` is a **pixmap** provider: `QIcon::fromTheme` and
  `QFileInfo::exists` run on the GUI thread for every icon request.
- Five `Image`s without `sourceSize`, including the wallpaper
  (`shell/workspace/WallpaperWindow.qml:64`).
- One full `DockWindow` (models, D-Bus, subprocesses) is instantiated per `QScreen`.
- `AetherSettings::saveValue()` rewrites `aetherrc` on every setter call.

Record before/after numbers for every optimization in `docs/performance/`.

## References
- Qt Performance Considerations: https://doc.qt.io/qt-6/qtquick-performance.html
- Valgrind Manual: https://valgrind.org/docs/manual/manual.html

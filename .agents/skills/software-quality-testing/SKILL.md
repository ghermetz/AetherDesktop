---
name: software-quality-testing
description: >-
  Test Aether Desktop safely and repeatably: QTest and Qt Quick Test unit tests,
  static checks, offscreen and nested-KWin integration tests, D-Bus tests on a
  private bus, regression runs — without touching the user's live session. Use when
  writing or running tests, adding a CTest entry, or validating a change.
when_to_use: >-
  Use whenever you add or change code under tests/, add a test to CMake, need to
  validate a fix, or must run an Aether binary for verification.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# Software Quality & Testing (`software-quality-testing`)

Qt Quick Test case generation and runner mechanics are owned by the upstream
`qt-qml-test` and `qt-qml-test-run` skills (installed). This skill defines Aether's
test strategy and its safety envelope.

## Safety envelope (absolute)

The development machine usually runs a **live Aether session** from
`/usr/local/bin/aether-*`, whose binaries load QML from the developer's `build/qml`
directory. Therefore:

- Never execute `/usr/local/bin/aether-*` or `build/bin/aether-*`, never run
  `cmake --install`, never build inside `build/`. Build and run only from
  `build-audit-<name>/bin/`.
- Never run a shell binary against the user's Wayland display. Unit tests use
  `-platform offscreen`; UI verification uses a nested `kwin_wayland` (below).
- Never disable a failing test, lower a warning level or skip a lint to obtain a
  green report. Report failures verbatim.
- Tests never touch the user's configuration: call
  `QStandardPaths::setTestModeEnabled(true)` before any `AetherSettings` is created
  (see `tests/tst_design_system.cpp` and `tests/tst_shell_controllers.cpp`).

## Baseline (2026-11-30, commit `3db8288`)

| Check | Result |
|:---|:---|
| Clean build (Release, no ccache) | 28.6 s wall, 262 steps, **0 warnings** (strict ECM warning set) |
| `ctest` | 3/3 pass in 0.28 s: `appstreamtest` (trivial), `tst_design_system` (5 QML cases), `tst_shell_controllers` (6 C++ cases) |
| `ninja all_qmllint` | 1 734 warnings (1 386 unqualified, 218 import, 120 required-properties) — not part of the default build |
| Upstream QML linter | 523 findings / 31 rules |
| Upstream C++ linter | 36 findings / 8 rules |
| Untested code | `SystemTrayBackend` (711 lines), `WindowTrackerModel`, `SystemInfoHelper`, all UI |

## Test pyramid for Aether

1. **Static** — compiler warnings (stay at 0), `ninja -C build-audit-<name> all_qmllint`,
   upstream linters.
2. **Unit (QTest)** — pure logic: parsers, script generators, clamping, `.desktop`
   `Exec` parsing. Keep logic in `static` functions so no process or D-Bus is needed.
3. **Component (Qt Quick Test)** — `tests/tst_design_system.qml`: instantiate each
   `Aether*` control (`createTemporaryObject`), assert tokens, simulate
   `mouseClick` / `keyClick`.
4. **Integration, offscreen** — start each binary with `QT_QPA_PLATFORM=offscreen`,
   assert the exit code and an empty stderr (no QML warnings, no `TypeError`).
5. **Integration, compositor** — nested KWin (below): screenshots and
   `QSG_RENDER_TIMING=1`.
6. **D-Bus** — `dbus-run-session -- <test>` so tests never see the real session bus.

## Nested compositor (isolated from the live session)

```bash
dbus-run-session -- kwin_wayland --virtual --no-lockscreen --socket wayland-aether-test \
    --width 1920 --height 1080 --xwayland &
sleep 2
WAYLAND_DISPLAY=wayland-aether-test QT_QPA_PLATFORM=wayland \
    ./build-audit-<name>/bin/aether-launcher
```

Flags verified with `kwin_wayland --help` on KWin 6.8.3. The nested instance owns its
own D-Bus session and Wayland socket, so `org.aether.Shell`,
`org.freedesktop.Notifications` and KWin scripting inside it cannot reach the live
session. Screenshots: `spectacle -b -n -f -o shot.png -i` inside the same
`dbus-run-session` and `WAYLAND_DISPLAY` — confirm the capture procedure in
`docs/testing/TEST_STRATEGY.md` before relying on it. Stop the nested KWin when done.

## Commands

```bash
cmake -S . -B build-audit-<name> -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-audit-<name> -j
ctest --test-dir build-audit-<name> --output-on-failure
ctest --test-dir build-audit-<name> --repeat until-fail:20 -R tst_      # flakiness
ninja -C build-audit-<name> all_qmllint
valgrind --leak-check=full --show-leak-kinds=all build-audit-<name>/tests/tst_shell_controllers -platform offscreen
qmltestrunner-qt6 -input tests -import build-audit-<name>/qml            # one QML test file
```

On Fedora the Qt tools carry a `-qt6` suffix (`qmllint-qt6`, `qmltestrunner-qt6`,
`qmlprofiler-qt6`); the bare names do not exist.

## Adding a test (workflow)

1. Name it `tst_<subject>`: C++ → `QTEST_MAIN`, QML → `TestCase`.
2. Link the production sources **through a CMake target**, never by re-listing `.cpp`
   files. (`tests/CMakeLists.txt` currently recompiles six sources for
   `tst_shell_controllers`; when you touch it, build them as an OBJECT or STATIC
   library shared with the binaries.)
3. `add_test(NAME tst_<subject> COMMAND tst_<subject> -platform offscreen)`.
4. Run locally and with `--repeat until-fail:20`; record the result in
   `docs/testing/TEST_RESULTS.md`.

## What to test first (gaps ranked by risk)

1. `.desktop` `Exec` parsing and launching (`AppLauncher`) — an injection surface.
2. Subprocess argument builders (`SystemTrayBackend`) — inject a fake runner.
3. Parsers beyond their single sample line (`StoreBackend::parse*`): empty output,
   localized headers, CRLF.
4. `AetherSettings` cross-process reload and invalid values.
5. Every defect fixed during an audit gets a failing test first, then the fix.

## Failure diagnosis

Read the first failure only, fix, rerun. A test that modified the real
`~/.config/aether/aetherrc` has a bug: `setTestModeEnabled(true)` is missing or
called too late.

## Security

Tests run unprivileged, in XDG test directories, on a private D-Bus session. Never
embed real SSIDs, passwords or device addresses in fixtures.

## References

- Upstream `qt-qml-test` and `qt-qml-test-run` skills (installed).
- Qt Test: https://doc.qt.io/qt-6/qtest-overview.html
- Qt Quick Test: https://doc.qt.io/qt-6/qtquicktest-index.html
- CTest: https://cmake.org/cmake/help/latest/manual/ctest.1.html
- `kwin_wayland --help` (nested and virtual session options).

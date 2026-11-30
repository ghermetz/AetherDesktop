---
name: cpp-modernization
description: >-
  Modernize Aether Desktop's C++20/Qt 6 code (libraries/, shell/, apps/) without
  changing behavior: QObject ownership, RAII, signal/slot hygiene, threading,
  subprocess handling and API design. Use when editing .cpp/.h files, replacing
  raw new/delete, removing blocking calls, or adding QML_ELEMENT types.
when_to_use: >-
  Use when touching any C++ source under libraries/, shell/, apps/ or tests/, when a
  compiler warning appears, when a QProcess or D-Bus call is added, or when reviewing
  ownership or lifetime of QObjects.
metadata:
  author: Aether Desktop
  version: "1.0"
---

# C++ Modernization (`cpp-modernization`)

General Qt C++ review rules are owned by the upstream `qt-cpp-review` skill
(deterministic linter, then ownership / threading / model-contract analysis).
This skill only adds what is specific to Aether.

## Scope

All C++20 under `libraries/`, `shell/`, `apps/`, `tests/`.

## Non-negotiable compile-time constraints (ECM 6.32 `KDECompilerSettings`)

These are active in every target; code that ignores them does not compile.

- `-fno-exceptions`: no `try`/`catch`/`throw`. Propagate errors through return
  values (`bool`, `std::optional`) or asynchronous signals (`QDBusPendingCallWatcher`,
  `QProcess::errorOccurred`).
- `QT_NO_KEYWORDS`: write `Q_SIGNALS`, `Q_SLOTS`, `Q_EMIT` — never `signals`, `slots`, `emit`.
- `QT_NO_CAST_FROM_ASCII` / `QT_NO_CAST_TO_ASCII` / `QT_NO_CAST_FROM_BYTEARRAY`:
  no implicit `const char *` → `QString`; use `QStringLiteral("…")` or `u"…"_s`.
- `QT_NO_FOREACH`, `QT_STRICT_ITERATORS`: range-`for` only.
- `QT_USE_QSTRINGBUILDER`: `a + b` yields a lazy `QStringBuilder`; store it in a
  `QString`, never in `auto`.
- `-Wzero-as-null-pointer-constant`: `nullptr`, never `0` or `NULL` for pointers.
- `-Wnon-virtual-dtor -Woverloaded-virtual -Wsuggest-override`: `override` on every
  virtual override; a polymorphic base class gets a virtual destructor.
- Warning set: `-Wall -Wextra -pedantic -Wcast-align -Wformat-security …
  -Werror=return-type -Werror=init-self -Werror=undef`. The baseline build is
  warning-free; any new warning is a regression.

## Ownership idiom (project convention)

- `QML_ELEMENT` / `QML_SINGLETON` objects are created and owned by the QML engine
  (or their parent item). Never `delete` them.
- Helpers created for an owner (`QProcess`, `QTimer`, `QFileSystemWatcher`) are
  parented (`new QProcess(this)`) or held as members. Never manage a QObject with a
  bare `delete` on a path a pending callback can still reach.
- A queued callback (D-Bus reply, `finished`, `errorOccurred`) captures a `QPointer`
  of every QObject it touches and null-checks it. Connect with the receiver as
  context (`connect(sender, &X::signal, this, …)`) so the connection dies with it.
- Non-QObject resources: `std::unique_ptr` / RAII. No shared ownership unless two
  real owners exist.

## Subprocesses (`QProcess`)

- Always pass an argument list; never build a command string. Never go through a
  shell (`sh -c`, `bash -c`) unless every token is a compile-time constant.
- Never put a secret (passphrase, PIN) in `argv`: it is world-readable in
  `/proc/<pid>/cmdline`.
- Never call `waitForFinished` / `waitForStarted` / `waitForReadyRead` on the GUI
  thread. Use `finished(int, QProcess::ExitStatus)`, `errorOccurred`, and a
  `QTimer::singleShot` kill for the timeout.
- Check `exitStatus`, `exitCode` and stderr; log failures through a
  `QLoggingCategory` (the test strategy promises `aether.<module>` categories;
  none exist yet — add one when you touch error handling).
- Keep parsing/formatting in `static` functions so `tests/tst_shell_controllers.cpp`
  can test it without spawning a process (`StoreBackend::parseDnfUpdates` is the
  pattern to follow).

## Blocking work

No synchronous D-Bus call (`QDBusInterface::call(...)` that waits), no file I/O of
unknown size, no subprocess wait on the GUI thread. Use `QDBusPendingCallWatcher`
and `QIODevice` signals.

## Settings

`AetherSettings::saveValue()` rewrites `aetherrc` on every setter call. Never bind a
slider's `onValueChanged` directly to a setter: debounce, or write on release.

## API design

- Expose to QML with `Q_PROPERTY(… READ … WRITE … NOTIFY …)`; emit `NOTIFY` only on
  a real change (the `if (m_x == x) return;` idiom of `AetherSettings`).
- Prefer `QAbstractListModel` roles over `QVariantList` for anything a view renders.
- Methods called from QML are `Q_INVOKABLE` (or property writers); a non-invokable
  C++ setter called from QML fails at run time with a `TypeError`
  (`SettingsWindow.qml:1468` called `setSearchQuery()`, which does not exist).

## Workflow

1. Read the whole function/class you change, plus its callers (`git grep`).
2. Make the smallest change that removes the smell; keep names and behavior.
3. Build in a `build-audit-*` tree and compare warnings with the baseline (zero).
4. `ctest --test-dir build-audit-<name> --output-on-failure`.
5. For ownership or threading changes, run the relevant test binary under
   `valgrind --leak-check=full --show-leak-kinds=all`.

## Validation

- Zero new compiler warnings (baseline: 0).
- `ctest`: 3/3 pass (baseline).
- No new finding from the upstream linter
  (`python3 .agents/skills/qt-cpp-review/references/lint-scripts/qt_review_lint.py --summary <files>`;
  baseline: 36 findings, all minor).
- No "definitely lost" bytes reported by valgrind after the change.

## Common errors

- `'signals' does not name a type` → `QT_NO_KEYWORDS`: use `Q_SIGNALS`.
- `no matching function for call to 'QString::QString(const char [N])'` → `QStringLiteral`.
- `invalid conversion from 'int' to 'QObject*'` → you wrote `0` instead of `nullptr`.
- Crash at exit in a lambda → it ran after its receiver died: capture `QPointer`.
- `TypeError: Property 'x' of object Y is not a function` in QML → the C++ method is
  not `Q_INVOKABLE` (or has a different name).

## Security

- Treat every string read from `.desktop` files, D-Bus, subprocess output and window
  properties as untrusted: validate before it reaches `QProcess::start`,
  `QDesktopServices::openUrl` or a KWin script.
- Never log secret arguments.

## References

- Upstream `qt-cpp-review` skill (installed in `.agents/skills/`).
- KDECompilerSettings: https://api.kde.org/ecm/kde-module/KDECompilerSettings.html
- Qt object trees and ownership: https://doc.qt.io/qt-6/objecttrees.html
- QProcess: https://doc.qt.io/qt-6/qprocess.html
- C++ Core Guidelines: https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines

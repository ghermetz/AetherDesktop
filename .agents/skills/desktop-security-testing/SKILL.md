---
name: desktop-security-testing
description: >-
  Enforce Linux desktop security, SELinux compatibility, sandboxing, Polkit
  authorization, and automated testing for Aether Desktop on Fedora 45.
  Use when writing tests, reviewing permissions, D-Bus policies, or session isolation.
---

# Desktop Security & Testing (`desktop-security-testing`)

## Scope
Covers SELinux (`Enforcing`), Polkit, D-Bus security, safe testing in isolated Wayland/VM environments, and CI/test automation (`ctest`, `cargo test`, `qmllint-qt6`).

## Version Compatibility
- **Target:** Fedora 45 (`SELinux Enforcing`), `weston 15.0.1`, `pytest` / `ctest` / `cargo test`.

## Technical Knowledge
- **SELinux Compliance:** Never disable SELinux. Ensure binaries and session scripts installed in M8/M9 use standard Fedora FHS paths (`%{_bindir}`, `%{_libexecdir}`) so default SELinux contexts (`bin_t`, `xdg_data_t`) apply automatically.
- **Safe Testing Isolation:**
  - Always test Aether components as an unprivileged user in the current session or inside `weston` / VM.
  - Never overwrite `/usr/lib`, `/usr/share`, `/etc`, or `~/.config/plasma*`.
- **D-Bus & Polkit:** Privileged actions (network, power, disk mount) must go through existing hardened system daemons (`NetworkManager`, `UPower`, `UDisks2`, `systemd-logind`) protected by Polkit.

## Development Workflow
1. Run static checks: `qmllint-qt6`, `cargo clippy`, compiler warnings (`-Wall -Wextra`).
2. Run unit tests: `ctest` and `cargo test` with `QStandardPaths::setTestModeEnabled(true)`.
3. Run integration tests inside `weston` or a dedicated Fedora VM.

## Recommended Commands
```bash
getenforce
ctest --test-dir build --output-on-failure
cargo test --manifest-path services/Cargo.toml
ausearch -m avc -ts recent 2>/dev/null || true
```

## Best Practices
- Principle of least privilege: shell UI processes must never run as `root`.
- Sanitize all external metadata (`.desktop` files, D-Bus notifications, filenames) before rendering in QML.

## Testing & Validation Procedures
- Verify `getenforce` remains `Enforcing`.
- Verify zero AVC denials when testing session binaries.

## Common Errors & Troubleshooting
- **Unit test pollutes user config:** Missing `QStandardPaths::setTestModeEnabled(true)` in `QTest` `initTestCase()`.

## Security Considerations
- Never store secrets, tokens, or passwords in plain-text config files or logs.
- Never use `sudo` in automated build or test scripts.

## Process-Spawn Security Rules (2026-11-30)

Aether shells out to system tools (`SystemTrayBackend`, `SystemInfoHelper`,
`StoreBackend`, `AppLauncher`, `DockController`). These rules are mandatory:

- Argument lists only (`QProcess::start(program, QStringList)`); never a shell
  (`sh -c`, `bash -c`). Check:
  `git grep -nE '"(sh|bash|dash) -c"' -- '*.cpp' '*.qml'`.
- A value that comes from a `.desktop` file, D-Bus, window properties, Wi-Fi or
  Bluetooth data, or the network is attacker-influenced: validate it (allowed
  characters, length) before it becomes an argument; it never becomes the program name.
- Secrets never travel in `argv` (world-readable in `/proc/<pid>/cmdline`): no
  `nmcli … password …`, no `bluetoothctl … <PIN>`, no `echo <pass> | sudo -S`.
- Every child gets a timeout (`QTimer::singleShot` + `kill`); its exit code, exit
  status and stderr are checked and logged through a `QLoggingCategory`.
- `startDetached` only launches applications resolved from validated `.desktop`
  entries; `Exec` field codes (`%f %F %u %U %i %c %k`) are handled explicitly.
- Privileged operations (install, remove, mount, power) go through PackageKit,
  polkit-protected D-Bus APIs or portals — never through a command string assembled
  at run time.
- Rich text from external sources is never rendered (`textFormat: Text.PlainText`).
- D-Bus services Aether owns (`org.aether.Shell`, `org.freedesktop.Notifications`)
  expose only toggles and notify calls; any new method needs a caller/abuse review.

Review checklist: `git grep -nE 'QProcess|startDetached|waitForFinished' -- '*.cpp'`
and read every hit against these rules.

## References
- Fedora SELinux User's Guide: https://docs.fedoraproject.org/en-US/quick-docs/selinux-getting-started/
- Polkit Reference: https://www.freedesktop.org/software/polkit/docs/latest/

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

## References
- Fedora SELinux User's Guide: https://docs.fedoraproject.org/en-US/quick-docs/selinux-getting-started/
- Polkit Reference: https://www.freedesktop.org/software/polkit/docs/latest/

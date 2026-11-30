---
name: fedora-packaging
description: >-
  Package Aether Desktop components as clean Fedora RPM packages following Fedora
  Packaging Guidelines, SPEC conventions, and Wayland session registration.
  Use when creating .spec files, running rpmlint, mock builds, or session desktop files.
---

# Fedora RPM Packaging (`fedora-packaging`)

## Scope
Covers RPM `.spec` authoring in `packaging/rpm/`, Wayland session files in `packaging/session/`, `rpmlint`, and `mock` chroot builds for Fedora 45+.

## Version Compatibility
- **Target:** Fedora `45`, `rpm-build 6.1.0`, `rpmdevtools`, `rpmlint`, `mock`.

## Technical Knowledge
- **RPM Directory Layout:** Maintain `.spec` files in `packaging/rpm/` using standard `%cmake`, `%cmake_build`, `%cmake_install`, and `%cargo_*` / Rust macros.
- **Session File:** Install `/usr/share/wayland-sessions/aether.desktop` (only via RPM in M8/M9, never manually during early dev) compatible with `plasmalogin.service` / SDDM / GDM.
- **Fedora Macros:** Use `%{_bindir}`, `%{_libdir}`, `%{_datadir}`, `%{_userunitdir}` — never hardcode `/usr/lib64` or `/usr/share`.

## Development Workflow
1. Create `.spec` template with `rpmdev-newspec` or follow Fedora CMake/Rust guidelines.
2. Validate `.spec` and built `.rpm` with `rpmlint`.
3. Test clean build in `mock -r fedora-45-x86_64`.

## Recommended Commands
```bash
rpmlint packaging/rpm/*.spec
rpmbuild -ba packaging/rpm/aether-desktop.spec
mock -r fedora-45-x86_64 --rebuild path/to/aether-desktop-*.src.rpm
```

## Best Practices
- Split packages cleanly (`aether-shell`, `aether-libs`, `aether-libs-devel`, `aether-session`, `aether-apps`).
- Never bundle prebuilt binaries or vendor crates in RPMs without proper Fedora Rust packaging metadata.

## Testing & Validation Procedures
- `rpmlint` must pass with 0 errors.
- Test RPM installation inside a Fedora VM or container before host installation.

## Common Errors & Troubleshooting
- **Unpackaged files error:** List all installed files in `%files` or exclude dev-only files cleanly.

## Security Considerations
- Never run `rpmbuild` as `root`; always build as an unprivileged user in `~/rpmbuild`.
- Verify `%files` permissions (no world-writable files or unnecessary SUID binaries).

## Aether Packaging Facts (2026-11-30)

- **Nothing is packaged yet**: `packaging/rpm/` is empty. The session is deployed by
  `scripts/install-aether-session.sh` with `cmake --install --prefix /usr/local`,
  outside RPM's control (no upgrade, no dependency tracking, manual uninstall).
- **Installed binaries cannot run without the build tree**: every `main.cpp` prepends
  the build-time path `AETHER_QML_IMPORT_DIR`, and only `Aether.Components` and
  `Aether.DesignSystem` are installed under `/usr/local/lib64/qml`. An RPM build would
  bake the buildroot path into the binaries. Fix before writing a `.spec`: resolve the
  import path relative to the executable, or embed QML through `qt_add_qml_module`
  resources (upstream `qt-cmake-project`, `references/qml-integration.md`).
- **File set a package must own**: 8 binaries in `%{_bindir}`; `libaether_design_system.so`
  and `libaether_components.so` in `%{_libdir}`; QML modules in `%{_libdir}/qml/Aether`;
  `aether.desktop` in `%{_datadir}/wayland-sessions`; `aether-session.target` in
  `%{_userunitdir}`; three `.desktop` files in `%{_datadir}/applications`; default
  config in `%{_datadir}/aether/xdg`; five cursor themes in `%{_datadir}/icons`.
- **Session desktop file**: `DesktopNames=Aether;KDE`, `Exec=` through
  `/usr/libexec/plasma-dbus-run-session-if-needed`, with `TryExec`. Add `Icon=`.
- **Install/uninstall parity**: the uninstall script does not remove
  `aether-session.target`, the cursor themes or the `aether_*plugin.so` copies. Drive
  the `/usr/local` uninstall from `install_manifest.txt`; in RPM, `%files` owns this.
- **The install script writes one file under `/usr/share`** (the Wayland session entry)
  and runs `restorecon -R` over all of `/usr/local/bin` and `/usr/local/lib64`;
  prefer `restorecon` on the installed files only.
- `mock` is not installed on this host; `rpmbuild` and `rpmlint` are. Never run
  `rpmbuild` as root.

## References
- Fedora Packaging Guidelines: https://docs.fedoraproject.org/en-US/packaging-guidelines/
- Fedora CMake Guidelines: https://docs.fedoraproject.org/en-US/packaging-guidelines/CMake/

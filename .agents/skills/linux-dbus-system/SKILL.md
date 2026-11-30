---
name: linux-dbus-system
description: >-
  Integrate Linux system services via D-Bus (NetworkManager, PipeWire/WirePlumber,
  UDisks2, UPower, systemd/logind, Freedesktop portals) for Aether Desktop.
  Use when building IPC interfaces, C++ (QtDBus/sdbus-cpp) or Rust (zbus) D-Bus clients/servers.
---

# Linux D-Bus & System Integration (`linux-dbus-system`)

## Scope
Covers D-Bus session and system buses, `QtDBus`, `sdbus-cpp`, Rust `zbus`, and standard Freedesktop / Linux system interfaces.

## Version Compatibility
- **Target:** `dbus-broker` 37, `sdbus-cpp` `2.3.1`, `NetworkManager` `1.58.1`, `UPower` `1.91.5`, `UDisks2` `2.11.2`, `PipeWire` `1.6.12`.

## Technical Knowledge
- **Aether D-Bus Namespace:** `org.aetherdesktop.*` (e.g., `org.aetherdesktop.Settings`, `org.aetherdesktop.SystemInfo`, `org.aetherdesktop.DeviceManager`).
- **Standard System Interfaces:**
  - `org.freedesktop.NetworkManager` (System bus) — Wi-Fi, Ethernet, VPN state.
  - `org.freedesktop.UPower` (System bus) — Battery, AC power, power profiles.
  - `org.freedesktop.UDisks2` (System bus) — Block devices, mounting/unmounting.
  - `org.freedesktop.login1` (System bus) — Suspend, reboot, poweroff, session lock.
  - `org.freedesktop.Notifications` (Session bus) — Desktop notifications.
  - `org.freedesktop.portal.Desktop` (Session bus) — Sandboxed file chooser, screenshot, settings.

## Development Workflow
1. Inspect live D-Bus interfaces with `busctl` or `qdbus-qt6` before writing bindings.
2. Define XML introspection files in `libraries/dbus/interfaces/`.
3. Generate or implement typed async clients in C++ (`qdbusxml2cpp` / `sdbus-cpp`) or Rust (`zbus::proxy`).

## Recommended Commands
```bash
busctl list | grep -E "aether|NetworkManager|UPower|UDisks2|login1"
busctl introspect org.freedesktop.UPower /org/freedesktop/UPower
dbus-monitor --session "interface='org.freedesktop.Notifications'"
```

## Best Practices
- Always use asynchronous D-Bus calls; never block the UI thread waiting for a system bus reply.
- Subscribe to `PropertiesChanged` signals rather than polling D-Bus properties on a timer.

## Testing & Validation Procedures
- Test D-Bus services with `busctl call` and unit tests using a private `dbus-daemon --session` or mocked interfaces.

## Common Errors & Troubleshooting
- **AccessDenied on System Bus:** Missing Polkit rule or D-Bus policy XML in `/usr/share/dbus-1/system.d/` (only packaged in M8/M9; during dev, use read-only queries or user-session services).

## Security Considerations
- Never expose privileged operations (reboot, mount, system config) on D-Bus without Polkit authorization (`org.freedesktop.PolicyKit1`).
- Validate all D-Bus arguments; treat session bus callers as untrusted if running a privileged helper.

## References
- D-Bus Specification: https://dbus.freedesktop.org/doc/dbus-specification.html
- `zbus` Documentation: https://docs.rs/zbus/latest/zbus/ (repository: https://github.com/dbus2/zbus)
- `sdbus-cpp`: https://github.com/Kistler-Group/sdbus-cpp

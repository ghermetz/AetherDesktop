---
name: rust-system-services
description: >-
  Build asynchronous Linux system daemons and background services in Rust for
  Aether Desktop (settings, system-info, network, device-manager).
  Use when writing Rust services, Cargo workspaces, Tokio async tasks, or zbus D-Bus servers.
---

# Rust System Services (`rust-system-services`)

## Scope
Covers Rust (`1.99.1` / Cargo `1.99.1`) backend services in `services/` (`settings`, `system-info`, `network`, `device-manager`) communicating with the Qt/QML shell over D-Bus.

## Version Compatibility
- **Target:** Rust `1.99.1`, Cargo `1.99.1`, `rust-analyzer`, `cargo-clippy` (installed in `~/.cargo/bin`).
- **Key Crates:** `tokio` (async runtime), `zbus` (pure-Rust D-Bus), `serde` / `toml` (config), `tracing` (structured logging), `thiserror` / `anyhow` (error handling).

## Technical Knowledge
- **Workspace Layout:** Organize `services/` as a Cargo workspace (`services/Cargo.toml`) sharing common D-Bus types and error definitions.
- **Systemd Integration:** Support `sd_notify` readiness and clean `SIGTERM`/`SIGINT` shutdown via `tokio::signal`.
- **Memory & Safety:** Zero `unsafe` unless interfacing with C libraries (e.g., `libpipewire` bindings) with documented safety invariants.

## Development Workflow
1. Add or update crate in `services/<service-name>/`.
2. Define D-Bus interface with `#[zbus::interface(name = "org.aetherdesktop.<Name>")]`.
3. Run `cargo clippy --all-targets -- -D warnings` and `cargo test`.
4. Integrate into CMake build optionally via `Corrosion` or standalone Cargo build step.

## Recommended Commands
```bash
cargo check --workspace
cargo clippy --workspace --all-targets -- -D warnings
cargo test --workspace
cargo fmt --check
```

## Best Practices
- Never use `.unwrap()` or `.expect()` in daemon event loops; propagate errors cleanly and log with `tracing::error!`.
- Keep service memory footprint minimal (single-threaded `tokio` `current_thread` runtime when I/O bound).

## Testing & Validation Procedures
- Unit test state machines without requiring live hardware.
- Integration test D-Bus endpoints against a private session bus.

## Common Errors & Troubleshooting
- **Blocking async executor:** Offload synchronous `/proc` or `sysfs` heavy reads to `tokio::task::spawn_blocking`.

## Security Considerations
- Run services unprivileged in the user systemd session (`systemd --user`).
- Validate all paths and D-Bus inputs; avoid shell command spawning (`std::process::Command`) when native crates or `sysfs`/`netlink`/`zbus` APIs exist.

## References
- Rust Reference: https://doc.rust-lang.org/
- `zbus` Documentation: https://dbus2.github.io/zbus/
- Tokio Async Runtime: https://tokio.rs/

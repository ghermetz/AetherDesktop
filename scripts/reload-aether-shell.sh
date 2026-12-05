#!/usr/bin/env bash
# ==============================================================================
# Aether Desktop — Rechargement à chaud du shell dans la session active
# ==============================================================================
set -euo pipefail

RELOAD_FLAG="${XDG_RUNTIME_DIR:-/tmp}/aether-reload-${UID}"
touch "${RELOAD_FLAG}"

pkill -f "/usr/local/bin/aether-launcher" 2>/dev/null || true
pkill -f "/usr/local/bin/aether-control-panel" 2>/dev/null || true
pkill -f "/usr/local/bin/aether-snap-layouts" 2>/dev/null || true
pkill -f "/usr/local/bin/aether-dock" 2>/dev/null || true
# Qt's D-Bus tool is called qdbus-qt6 on Fedora and qdbus6 on most other distributions.
for qdbus_tool in qdbus-qt6 qdbus6 qdbus; do
    if command -v "${qdbus_tool}" >/dev/null 2>&1; then
        "${qdbus_tool}" org.kde.KWin /KWin reconfigure 2>/dev/null || true
        break
    fi
done
dbus-send --session --type=signal /KGlobalSettings org.kde.KGlobalSettings.notifyChange int32:5 int32:0 2>/dev/null || true

echo "Shell Aether rechargé à chaud."

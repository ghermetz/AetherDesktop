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
qdbus-qt6 org.kde.KWin /KWin reconfigure 2>/dev/null || true
dbus-send --session --type=signal /KGlobalSettings org.kde.KGlobalSettings.notifyChange int32:5 int32:0 2>/dev/null || true

echo "Shell Aether rechargé à chaud."

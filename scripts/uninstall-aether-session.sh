#!/usr/bin/env bash
# ==============================================================================
# Aether Desktop — Désinstallation / Rollback complet de la session Wayland
# ==============================================================================
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
    echo "Ce script doit être exécuté avec sudo : sudo $0" >&2
    exit 1
fi

echo "=== Suppression de la session Aether Desktop ==="
rm -f /usr/share/wayland-sessions/aether.desktop
rm -f /usr/local/bin/startaether-wayland
rm -f /usr/local/bin/aether-session-init
rm -f /usr/local/bin/aether-dock
rm -f /usr/local/bin/aether-launcher
rm -f /usr/local/bin/aether-control-panel
rm -f /usr/local/bin/aether-panel
rm -f /usr/local/bin/aether-snap-layouts
rm -f /usr/local/bin/aether-wallpaper
rm -f /usr/local/bin/aether-store
rm -f /usr/local/bin/aether-settings
rm -f /usr/local/share/applications/aether-snap-layouts.desktop
rm -f /usr/local/share/applications/aether-launcher.desktop
rm -f /usr/local/share/applications/aether-control-panel.desktop
rm -f /usr/local/lib64/libaether_design_system.so*
rm -f /usr/local/lib64/libaether_components.so*
rm -rf /usr/local/lib64/qml/Aether
rm -rf /usr/local/share/aether

echo "Rollback terminé. Seule la session KDE Plasma reste présente."

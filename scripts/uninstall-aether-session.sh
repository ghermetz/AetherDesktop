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
rm -f /usr/local/bin/aether-store
rm -f /usr/local/share/applications/aether-snap-layouts.desktop
rm -f /usr/local/share/applications/aether-launcher.desktop
rm -f /usr/local/share/applications/aether-control-panel.desktop
rm -f /usr/local/share/applications/aether-settings.desktop
rm -f /usr/local/share/applications/aether-store.desktop
rm -f /usr/local/share/applications/aether-dock.desktop
rm -f /usr/local/share/applications/aether-wallpaper.desktop
# The library directory follows the distribution: lib64 (Fedora, openSUSE), lib (Arch Linux, Debian,
# Ubuntu). The lib/<architecture> pattern also covers a build configured for /usr. Only Aether's own
# files are removed from each.
for libdir in /usr/local/lib64 /usr/local/lib /usr/local/lib/*/; do
    [[ -d "${libdir}" ]] || continue
    rm -f "${libdir}"/libaether_design_system.so* "${libdir}"/libaether_components.so*
    rm -f "${libdir}"/aether_design_systemplugin.so "${libdir}"/aether_componentsplugin.so
    rm -rf "${libdir}/qml/Aether"
done
rm -rf /usr/local/share/aether
rm -f /usr/local/lib/systemd/user/aether-session.target
rm -rf /usr/local/share/icons/Aether-Glass /usr/local/share/icons/Aether-Aurora /usr/local/share/icons/Aether-Minimal /usr/local/share/icons/Aether-Crystal /usr/local/share/icons/Aether-DarkGlass
rm -f /usr/local/share/icons/hicolor/scalable/apps/aether-store.svg /usr/local/share/icons/hicolor/scalable/apps/aether-settings.svg

# Let systemd forget the removed unit and refresh the icon caches.
systemctl daemon-reload 2>/dev/null || true
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f /usr/local/share/icons >/dev/null 2>&1 || true
fi

echo "Rollback terminé. Seule la session KDE Plasma reste présente."

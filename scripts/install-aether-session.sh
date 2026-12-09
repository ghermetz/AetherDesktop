#!/usr/bin/env bash
# ==============================================================================
# Aether Desktop — Installation de la session Wayland sélectionnable (Aperçu)
# ==============================================================================
# Installe uniquement dans /usr/local/ et ajoute /usr/share/wayland-sessions/aether.desktop
# sans modifier KDE Plasma, plasmalogin.service ni SELinux.
# ==============================================================================
set -euo pipefail

if [[ "${EUID}" -ne 0 ]]; then
    echo "Ce script doit être exécuté avec sudo : sudo $0" >&2
    exit 1
fi

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${AETHER_BUILD_DIR:-${PROJECT_ROOT}/build}"   # another build directory: sudo AETHER_BUILD_DIR=/path $0

if [[ ! -d "${BUILD_DIR}" ]]; then
    echo "Erreur : répertoire build introuvable (${BUILD_DIR}). Compilez d'abord." >&2
    exit 1
fi

echo "=== Installation d'Aether Desktop dans /usr/local ==="
cmake --install "${BUILD_DIR}" --prefix /usr/local

install -d /usr/local/bin /usr/share/wayland-sessions /usr/local/share/applications
install -m 0755 "${PROJECT_ROOT}/packaging/session/startaether-wayland" /usr/local/bin/startaether-wayland
install -m 0755 "${PROJECT_ROOT}/packaging/session/aether-session-init" /usr/local/bin/aether-session-init
install -d /usr/local/lib/systemd/user
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-session.target" /usr/local/lib/systemd/user/aether-session.target
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether.desktop" /usr/share/wayland-sessions/aether.desktop
install -d /usr/local/share/aether/xdg/foot
install -m 0644 "${PROJECT_ROOT}/packaging/session/xdg/kwinrc" /usr/local/share/aether/xdg/kwinrc
install -m 0644 "${PROJECT_ROOT}/packaging/session/xdg/kcminputrc" /usr/local/share/aether/xdg/kcminputrc
install -m 0644 "${PROJECT_ROOT}/packaging/session/xdg/kxkbrc" /usr/local/share/aether/xdg/kxkbrc
install -m 0644 "${PROJECT_ROOT}/packaging/session/xdg/kglobalshortcutsrc" /usr/local/share/aether/xdg/kglobalshortcutsrc
install -m 0644 "${PROJECT_ROOT}/packaging/session/xdg/foot/foot.ini" /usr/local/share/aether/xdg/foot/foot.ini
install -d /usr/local/share/icons/hicolor/scalable/apps
install -m 0644 "${PROJECT_ROOT}/assets/icons/aether-store.svg" /usr/local/share/icons/hicolor/scalable/apps/aether-store.svg
install -m 0644 "${PROJECT_ROOT}/assets/icons/aether-settings.svg" /usr/local/share/icons/hicolor/scalable/apps/aether-settings.svg
for ctheme in Aether-Glass Aether-Aurora Aether-Minimal Aether-Crystal Aether-DarkGlass; do
    rm -rf "/usr/local/share/icons/${ctheme}"
    cp -a "${PROJECT_ROOT}/assets/cursors/${ctheme}" "/usr/local/share/icons/${ctheme}"
done
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-snap-layouts.desktop" /usr/local/share/applications/aether-snap-layouts.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-launcher.desktop" /usr/local/share/applications/aether-launcher.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-control-panel.desktop" /usr/local/share/applications/aether-control-panel.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-settings.desktop" /usr/local/share/applications/aether-settings.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-store.desktop" /usr/local/share/applications/aether-store.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-dock.desktop" /usr/local/share/applications/aether-dock.desktop
install -m 0644 "${PROJECT_ROOT}/packaging/session/aether-wallpaper.desktop" /usr/local/share/applications/aether-wallpaper.desktop

# Relabel only the files this project installs (cp -a from the home directory leaves user_home_t on the cursors).
if command -v restorecon >/dev/null 2>&1; then
    aether_lib_files=()
    for libdir in /usr/local/lib64 /usr/local/lib /usr/local/lib/*/; do
        [[ -d "${libdir}/qml/Aether" ]] || continue
        aether_lib_files+=("${libdir}"/libaether_*.so* "${libdir}"/aether_*plugin.so "${libdir}/qml/Aether")
    done
    restorecon -Rv /usr/local/bin/aether-* /usr/local/bin/startaether-wayland "${aether_lib_files[@]}" \
        /usr/local/lib/systemd/user/aether-session.target /usr/local/share/aether \
        /usr/local/share/applications/aether-*.desktop /usr/local/share/icons/Aether-* \
        /usr/local/share/icons/hicolor/scalable/apps/aether-*.svg \
        /usr/share/wayland-sessions/aether.desktop >/dev/null || true
fi
if command -v gtk-update-icon-cache >/dev/null 2>&1; then
    gtk-update-icon-cache -f /usr/local/share/icons/hicolor >/dev/null 2>&1 || true
fi

echo ""
echo "Installation terminée !"
echo "Vous pouvez maintenant vous déconnecter et choisir « Aether Desktop (Wayland) »"
echo "dans l'écran de connexion (Plasma reste intact par défaut)."
echo "Pour désinstaller complètement : sudo ${PROJECT_ROOT}/scripts/uninstall-aether-session.sh"

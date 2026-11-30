#!/usr/bin/env bash
# ==============================================================================
# Aether Desktop — Installation des dépendances de développement (Fedora 45+)
# ==============================================================================
# Règles de sécurité :
# - Vérifie la compatibilité Fedora avant toute action.
# - Vérifie les paquets déjà installés (aucune réinstallation inutile).
# - N'utilise aucune suppression de paquets, ne modifie pas SELinux,
#   ne remplace pas l'environnement de bureau actif et ne lance pas dnf upgrade.
# - Supporte --dry-run pour inspecter le plan sans modifier le système.
# ==============================================================================

set -euo pipefail

DRY_RUN=false
INSTALL_OPTIONAL=false

for arg in "$@"; do
    case "$arg" in
        --dry-run)
            DRY_RUN=true
            ;;
        --with-optional)
            INSTALL_OPTIONAL=true
            ;;
        -h|--help)
            echo "Usage: $0 [--dry-run] [--with-optional]"
            echo "  --dry-run        Affiche les paquets manquants sans rien installer."
            echo "  --with-optional  Inclut les outils optionnels (Inkscape, GIMP, Clang, Mock)."
            exit 0
            ;;
        *)
            echo "Option inconnue : $arg" >&2
            exit 1
            ;;
    esac
done

# 1. Vérification Fedora
if [[ ! -f /etc/os-release ]]; then
    echo "Erreur : /etc/os-release introuvable." >&2
    exit 1
fi
# shellcheck source=/dev/null
source /etc/os-release

if [[ "${ID:-}" != "fedora" ]]; then
    echo "Erreur : Ce script est conçu pour Fedora Linux (détecté : ${ID:-inconnu})." >&2
    exit 1
fi

echo "=== Aether Desktop : Vérification des dépendances (Fedora ${VERSION_ID:-?}) ==="

# 2. Listes explicites de paquets (vérifiés sur Fedora 45)
REQUIRED_PACKAGES=(
    # Outils de compilation
    "cmake"
    "ninja-build"
    "gcc-c++"
    # Qt6 / QML
    "qt6-qtbase-devel"
    "qt6-qtdeclarative-devel"
    "qt6-qtshadertools-devel"
    "qt6-qtsvg-devel"
    "qt6-qtwayland"
    "qt6-qtwayland-devel"
    "qt6-qttools"
    # KDE Frameworks 6
    "extra-cmake-modules"
    "kf6-kirigami-devel"
    "kf6-kconfig-devel"
    "kf6-kio-devel"
    "kf6-kwindowsystem-devel"
    "kf6-knotifications-devel"
    "kf6-kdbusaddons-devel"
    "kf6-kglobalaccel-devel"
    "kf6-kiconthemes-devel"
    # Wayland, KWin & Portails (session autonome sans autre bureau)
    "wayland-devel"
    "wayland-protocols-devel"
    "wayland-utils"
    "layer-shell-qt"
    "layer-shell-qt-devel"
    "kwin"
    "kwin-devel"
    "kwayland-devel"
    "xorg-x11-server-Xwayland"
    "xdg-desktop-portal"
    "xdg-desktop-portal-kde"
    "polkit-kde"
    # Services système & IPC
    "dbus-daemon"
    "dbus-tools"
    "dbus-devel"
    "sdbus-cpp-devel"
    "pipewire-devel"
    "wireplumber"
    "NetworkManager"
    "NetworkManager-libnm-devel"
    "bluez"
    "libkscreen"
    # Thèmes, icônes & utilitaires par défaut
    "breeze-icon-theme"
    "breeze-cursor-theme"
    "konsole"
    "pcmanfm-qt"
    "kwrite"
    "spectacle"
    "flatpak"
    # Packaging & Tests
    "rpm-build"
    "rpmdevtools"
    "rpmlint"
    "weston"
)

OPTIONAL_PACKAGES=(
    "git-lfs"
    "kf6-ksvg-devel"
    "inkscape"
    "gimp"
    "clang"
    "lld"
    "lldb"
    "mock"
)

TARGET_PACKAGES=("${REQUIRED_PACKAGES[@]}")
if [[ "$INSTALL_OPTIONAL" == true ]]; then
    TARGET_PACKAGES+=("${OPTIONAL_PACKAGES[@]}")
fi

MISSING_PACKAGES=()
INSTALLED_COUNT=0

for pkg in "${TARGET_PACKAGES[@]}"; do
    if rpm -q "$pkg" >/dev/null 2>&1; then
        ((INSTALLED_COUNT+=1))
    else
        MISSING_PACKAGES+=("$pkg")
    fi
done

echo "Paquets déjà installés : $INSTALLED_COUNT / ${#TARGET_PACKAGES[@]}"

if [[ ${#MISSING_PACKAGES[@]} -eq 0 ]]; then
    echo "Toutes les dépendances ciblées sont déjà installées."
    exit 0
fi

echo ""
echo "Paquets manquants à installer (${#MISSING_PACKAGES[@]}) :"
for pkg in "${MISSING_PACKAGES[@]}"; do
    echo "  - $pkg"
done
echo ""

if [[ "$DRY_RUN" == true ]]; then
    echo "[DRY-RUN] Commande qui serait exécutée :"
    echo "sudo dnf install ${MISSING_PACKAGES[*]}"
    exit 0
fi

read -r -p "Confirmer l'installation via 'sudo dnf install' ? [o/N] " response
case "$response" in
    [oOyY]|[oO][uU][iI])
        sudo dnf install "${MISSING_PACKAGES[@]}"
        ;;
    *)
        echo "Installation annulée par l'utilisateur."
        exit 0
        ;;
esac

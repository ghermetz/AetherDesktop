# Audit Système Fedora — Aether Desktop

**Date de l'audit :** 2026-11-29  
**Hôte :** `fedora` (`x86_64`)  
**Objectif :** Établir un état des lieux complet du système avant toute installation ou configuration pour le développement d'Aether Desktop.

---

## 1. Système d'Exploitation

| Paramètre | Valeur observée |
| :--- | :--- |
| **Distribution** | Fedora Linux 45 (KDE Plasma Desktop Edition) |
| **Noyau Linux** | `7.3.6-300.fc45.x86_64` (`#1 SMP PREEMPT_DYNAMIC`) |
| **Architecture** | `x86_64` |
| **Environnement de bureau actif** | KDE Plasma 6.8.3 (`XDG_CURRENT_DESKTOP=KDE`) |
| **Session active** | Wayland (`XDG_SESSION_TYPE=wayland`, `/usr/share/wayland-sessions/plasma.desktop`) |
| **Gestionnaire d'affichage** | `plasmalogin.service` (Plasma Login Manager, actif) |
| **Espace disque (`/`, `/home`)** | 929 Go total — 328 Go utilisés (36 %), **598 Go disponibles** (`/dev/sdb3`) |
| **SELinux** | `Enforcing` |
| **Fin de support Fedora 45** | 2027-12-08 |

### Dépôts DNF actifs
- **Officiels Fedora :** `fedora`, `updates`, `fedora-cisco-openh264`
- **RPM Fusion :** `rpmfusion-free`, `rpmfusion-free-tainted`, `rpmfusion-free-updates`, `rpmfusion-nonfree`, `rpmfusion-nonfree-source`, `rpmfusion-nonfree-steam`, `rpmfusion-nonfree-steam-source`, `rpmfusion-nonfree-tainted`, `rpmfusion-nonfree-updates`
- **Copr :** `ilyaz/LACT`, `scujas/plasma-applet-appgrid`, `sdegler/hyprland`
- **Tiers :** `code` (VS Code), `docker-ce-stable`, `microsoft-edge`, `openai-chatgpt`, `teamviewer`

---

## 2. Matériel et Accélération Graphique

| Composant | Détails observés |
| :--- | :--- |
| **Processeur (CPU)** | AMD Ryzen 7 3800X 8-Core Processor (8 cœurs / 16 threads, `x86_64`) |
| **Mémoire vive (RAM)** | 31 GiB (~32 Go) + Swap 8,0 GiB |
| **Carte graphique (GPU)** | AMD Radeon RX 7600 XT (Navi 33, PCI ID `1002:7480`, rev `c0`) |
| **Mémoire vidéo (VRAM)** | 16 384 Mo dédiés (15 033 Mo disponibles au moment de l'audit) |
| **Pilote noyau / Mesa** | `radeonsi` (ACO, DRM 3.64), **Mesa 26.2.7** |
| **OpenGL** | Core Profile 4.6 / Compatibility 4.6 / OpenGL ES 3.2 (Direct Rendering: Yes) |
| **Vulkan** | Vulkan Instance Version **1.4.350** (RADV / Mesa) |
| **Écrans connectés** | Double écran : `HDMI-A-1` (`1920x1080@60.00Hz`, Scale 1) et `HDMI-A-2` (`1920x1080@60.00Hz`, Scale 1) |

> [!NOTE]
> Le matériel est particulièrement adapté au développement d'un environnement de bureau Wayland accéléré par GPU (RX 7600 XT Navi 33 + Mesa 26.2.7 + Vulkan 1.4.350 + 16 cœurs CPU).

---

## 3. Pile Graphique et Services Système

### Qt 6, KDE Frameworks 6, Plasma et KWin
- **Qt :** `6.11.2` (`qt6-qtbase-6.11.2-3.fc45`, `qt6-qtdeclarative-6.11.2-3.fc45`, `qt6-qtwayland-6.11.2-1.fc45`, `qt6-qtshadertools-6.11.2-1.fc45`, etc.)
- **KDE Frameworks 6 :** `6.32.0` (`kf6-kirigami`, `kf6-kconfig`, `kf6-kio`, `kf6-kwindowsystem`, `kf6-kdbusaddons`, etc.)
- **KDE Plasma & KWin :** `6.8.3` (`plasmashell 6.8.3`, `kwin 6.8.3`, `layer-shell-qt-6.8.3-1.fc45`, `kwayland-6.8.3-1.fc45`)
- **Total paquets `qt6-*`, `kf6-*`, `kwin*`, `plasma-*` installés :** 202 paquets.

### Protocoles Wayland exposés par le compositeur actif (KWin 6.8.3)
Vérifiés via `wayland-info` :
- `wl_compositor` (v6), `wl_seat` (v11), `wl_output` (v4), `wl_shm` (v2)
- `xdg_wm_base` (v6), `xdg_activation_v1` (v1), `xdg_session_manager_v1` (v1)
- `zwlr_layer_shell_v1` (v5) — **essentiel pour le dock, les panneaux et les notifications**
- `org_kde_plasma_window_management` (v21), `org_kde_plasma_shell` (v8)
- `ext_background_effect_manager_v1` (v1), `ext_idle_notifier_v1` (v2)
- `wp_fractional_scale_manager_v1` (v1), `wp_color_manager_v1` (v3)

### Services et briques système existants
- `NetworkManager-1.58.1-3.fc45`
- `pipewire-1.6.12-1.fc45` + `wireplumber-0.5.19-1.fc45`
- `udisks2-2.11.2-1.fc45`
- `upower-1.91.5-1.fc45`
- `dbus-broker-37-9.fc45` + `dbus-1.16.4-2.fc45` + `sdbus-cpp-2.3.1-3.fc45`
- **Gaming & Android :** `gamemode-1.8.2-5.fc45`, `mangohud-0.8.3~rc1-4.fc45`, `waydroid 1.6.3`

---

## 4. Environnement de Développement

### Outils déjà installés
| Catégorie | Outil | Version observée |
| :--- | :--- | :--- |
| **Compilateurs C/C++** | `gcc` / `g++` | GCC 16.2.1 (`16.2.1-3`) |
| **Build Systems** | `cmake` / `ninja` / `extra-cmake-modules` | CMake 4.3.0 / Ninja 1.13.2 / ECM 6.32.0 |
| **Rust** | `rustc` / `cargo` / `rust-analyzer` / `cargo-clippy` | Rust 1.99.1 / Cargo 1.99.1 |
| **Scripting & Web** | `python3` / `node` / `npm` | Python 3.15.2 / Node v24.22.3 / npm 11.19.1 |
| **VCS & IDE** | `git` / `code` (VS Code) | Git 2.56.1 / VS Code 1.148.0 |
| **Débogage & Tests** | `gdb` / `valgrind` / `weston` | GDB 18.1 / Valgrind 3.28.0 / Weston 15.0.1 |
| **Packaging & Conteneurs** | `rpm-build` / `flatpak` / `podman` / `docker` | rpm-build 6.1.0 / Flatpak 1.18.4 / Podman 6.2.1 / Docker 29.10.1 |
| **En-têtes `-devel` présents** | `qt6-qtbase-devel`, `qt6-qtdeclarative-devel`, `qt6-qtshadertools-devel`, `qt6-qtwayland-devel`, `qt6-qttools-devel`, `kf6-kirigami-devel`, `kf6-kconfig-devel`, `kf6-kio-devel`, `kf6-kwindowsystem-devel`, `wayland-devel`, `dbus-devel` | Qt 6.11.2 / KF6 6.32.0 / Wayland 1.26.0 |

### Outils et en-têtes `-devel` manquants (à évaluer en Phase 1)
- **Wayland / KWin :** `wayland-protocols-devel`, `layer-shell-qt-devel`, `kwin-devel`, `kwayland-devel`
- **Qt / KF6 :** `qt6-qtsvg-devel`, `kf6-knotifications-devel`, `kf6-kdbusaddons-devel`, `kf6-kglobalaccel-devel`, `kf6-kiconthemes-devel`, `kf6-ksvg-devel`
- **Services système (C++ / Rust) :** `sdbus-cpp-devel`, `pipewire-devel`, `NetworkManager-libnm-devel`
- **Outils & Packaging :** `git-lfs`, `rpmdevtools`, `rpmlint`, `mock`, `clang`, `lld`, `lldb`
- **Design UI/UX (optionnels) :** `inkscape`, `gimp`

---

## 5. Problèmes de Compatibilité & Recommandations

1. **Gestionnaire de connexion `plasmalogin.service` :** Fedora 45 utilise `plasmalogin.service` (Plasma Login Manager) et non SDDM par défaut. Les futurs fichiers de session Wayland devront être compatibles avec les entrées standards `/usr/share/wayland-sessions/*.desktop` sans modifier la configuration du gestionnaire actif.
2. **Version très récente de la pile (Qt 6.11.2, GCC 16.2.1, CMake 4.3.0, KF 6.32.0, KWin 6.8.3) :**
   - Certains anciens tutoriels Qt 6 / KF6 utilisent des API dépréciées (`Qt5Compat` ou anciens modules `Plasma::Theme`). Le projet doit cibler strictement **Qt 6.11+**, **CMake 3.28+ / 4.x** et **KF 6.32+**.
   - L'utilisation de `layer-shell-qt` (6.8.3) et du protocole `zwlr_layer_shell_v1` est directement supportée par KWin 6.8.3.
3. **Dépôts tiers présents :** La présence de dépôts Copr (`sdegler/hyprland`, etc.) ne pose pas de conflit direct, mais les paquets Aether devront uniquement dépendre des dépôts officiels Fedora 45.
4. **Configuration recommandée :**
   - Conserver l'environnement KDE Plasma 6.8.3 intact.
   - Développer Aether Shell comme application Wayland indépendante (`layer-shell-qt` + QML) testable dans la session actuelle et sous `weston` 15.0.1 avant de créer la session dédiée (M8).

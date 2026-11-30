# Matrice des Dépendances — Aether Desktop (Fedora 45)

Toutes les versions et noms de paquets ci-dessous ont été vérifiés directement sur le système (`rpm -q`) et dans les dépôts Fedora 45 (`dnf repoquery`).

---

## A. Outils de Développement Obligatoires

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **GCC / G++** | Compilateur C/C++ principal | `16.2.1-3.fc45` | `>= 14.0` | `gcc`, `gcc-c++` | Installé | Requis | Fedora 45 | https://gcc.gnu.org/ |
| **CMake** | Système de build C++/Qt/QML | `4.3.0` | `>= 3.28` | `cmake` | Installé | Requis | Qt 6.11 / KF 6.32 | https://cmake.org/documentation/ |
| **Ninja** | Générateur de build rapide | `1.13.2` | `>= 1.11` | `ninja-build` | Installé | Requis | CMake 4.3 | https://ninja-build.org/ |
| **Extra CMake Modules** | Modules CMake pour KDE/Qt | `6.32.0-1.fc45` | `6.32.0` | `extra-cmake-modules` | Installé | Requis | KF 6.32 | https://api.kde.org/ecm/ |
| **Git** | Gestion de versions | `2.56.1` | `>= 2.40` | `git` | Installé | Requis | Standard | https://git-scm.com/doc |
| **Git LFS** | Gestion des assets binaires (thèmes, icônes) | *Non installé* | `3.7.1-6.fc45` | `git-lfs` | Manquant | Optionnel (recommandé) | Fedora 45 | https://git-lfs.com/ |
| **Python 3** | Tooling, automatisation, scripts | `3.15.2` | `>= 3.12` | `python3` | Installé | Requis | Fedora 45 | https://docs.python.org/3/ |

---

## B. Dépendances Qt 6 / QML

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Qt 6 Base (devel)** | Cœur Qt6, GUI, D-Bus, Core | `6.11.2-3.fc45` | `6.11.2` | `qt6-qtbase-devel` | Installé | Requis | Fedora 45 | https://doc.qt.io/qt-6/ |
| **Qt 6 Declarative (devel)** | QML, Qt Quick, `qmllint-qt6`, `qmlformat-qt6` | `6.11.2-3.fc45` | `6.11.2` | `qt6-qtdeclarative-devel` | Installé | Requis | Fedora 45 | https://doc.qt.io/qt-6/qtquick-index.html |
| **Qt 6 Shader Tools (devel)** | Compilation de shaders GPU (QSB/RHI) | `6.11.2-1.fc45` | `6.11.2` | `qt6-qtshadertools-devel` | Installé | Requis | Qt Quick Effects | https://doc.qt.io/qt-6/qtshadertools-index.html |
| **Qt 6 SVG (devel)** | Rendu vectoriel d'icônes et composants | *Non installé* (runtime installé) | `6.11.2-1.fc45` | `qt6-qtsvg-devel` | Manquant | Requis | Qt 6.11.2 | https://doc.qt.io/qt-6/qtsvg-index.html |
| **Qt 6 Tools (devel)** | Outils de traduction (`linguist`), aide | `6.11.2-2.fc45` | `6.11.2` | `qt6-qttools-devel` | Installé | Optionnel | Qt 6.11.2 | https://doc.qt.io/qt-6/qttools-index.html |
| **Qt 6 Multimedia** | Audio/Vidéo dans le shell et apps | `6.11.2-2.fc45` | `6.11.2` | `qt6-qtmultimedia` | Installé | Optionnel | PipeWire | https://doc.qt.io/qt-6/qtmultimedia-index.html |

---

## C. Dépendances KDE Frameworks 6

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Kirigami** | Composants UI adaptatifs Qt Quick | `6.32.0-1.fc45` | `6.32.0` | `kf6-kirigami-devel` | Installé | Requis (Apps) | Qt 6.11.2 | https://api.kde.org/frameworks/kirigami/html/ |
| **KConfig** | Configuration persistante typée | `6.32.0-1.fc45` | `6.32.0` | `kf6-kconfig-devel` | Installé | Requis | KF 6.32 | https://api.kde.org/frameworks/kconfig/html/ |
| **KIO** | Accès fichiers asynchrone (Files app) | `6.32.0-1.fc45` | `6.32.0` | `kf6-kio-devel` | Installé | Requis (M6) | KF 6.32 | https://api.kde.org/frameworks/kio/html/ |
| **KWindowSystem** | Abstraction fenêtres Wayland/X11 | `6.32.0-1.fc45` | `6.32.0` | `kf6-kwindowsystem-devel` | Installé | Requis | KF 6.32 | https://api.kde.org/frameworks/kwindowsystem/html/ |
| **KNotifications** | Notifications bureau Freedesktop | *Non installé* | `6.32.0-1.fc45` | `kf6-knotifications-devel` | Manquant | Requis (M2) | KF 6.32 | https://api.kde.org/frameworks/knotifications/html/ |
| **KDBusAddons** | Intégration D-Bus et services uniques | *Non installé* | `6.32.0-1.fc45` | `kf6-kdbusaddons-devel` | Manquant | Requis (M2) | KF 6.32 | https://api.kde.org/frameworks/kdbusaddons/html/ |
| **KGlobalAccel** | Raccourcis clavier globaux | *Non installé* | `6.32.0-1.fc45` | `kf6-kglobalaccel-devel` | Manquant | Requis (M3) | KF 6.32 | https://api.kde.org/frameworks/kglobalaccel/html/ |
| **KIconThemes** | Chargement et coloration d'icônes | *Non installé* | `6.32.0-1.fc45` | `kf6-kiconthemes-devel` | Manquant | Requis (M1) | KF 6.32 | https://api.kde.org/frameworks/kiconthemes/html/ |
| **KSVG** | Rendu SVG optimisé avec cache | *Non installé* | `6.32.0-1.fc45` | `kf6-ksvg-devel` | Manquant | Optionnel | KF 6.32 | https://api.kde.org/frameworks/ksvg/html/ |

---

## D. Dépendances Wayland et KWin

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Qt 6 Wayland (devel)** | Intégration client/compositor Wayland | `6.11.2-1.fc45` | `6.11.2` | `qt6-qtwayland-devel` | Installé | Requis | Qt 6.11.2 | https://doc.qt.io/qt-6/qtwaylandcompositor-index.html |
| **Wayland (devel)** | En-têtes `libwayland-client` / `server` | `1.26.0-3.fc45` | `1.26.0` | `wayland-devel` | Installé | Requis | Wayland 1.26 | https://wayland.freedesktop.org/docs/html/ |
| **Wayland Protocols (devel)** | Protocoles XML (`xdg-shell`, `wlr-layer-shell`, etc.) | *Non installé* | `1.50-2.fc45` | `wayland-protocols-devel` | Manquant | Requis | Wayland 1.26 | https://gitlab.freedesktop.org/wayland/wayland-protocols |
| **Layer Shell Qt (devel)** | Ancrage Dock, Panel, Notifications sous Wayland | *Non installé* (runtime `6.8.3` installé) | `6.8.3-1.fc45` | `layer-shell-qt-devel` | Manquant | Requis (M2) | Plasma/KWin 6.8.3 | https://invent.kde.org/plasma/layer-shell-qt |
| **KWin (devel)** | Effets C++ et intégration KWin | *Non installé* (runtime `6.8.3` installé) | `6.8.3-2.fc45` | `kwin-devel` | Manquant | Requis (M2/M8) | KWin 6.8.3 | https://develop.kde.org/docs/plasma/kwin/ |
| **KWayland (devel)** | Bindings Qt pour protocoles KDE Wayland | *Non installé* (runtime `6.8.3` installé) | `6.8.3-1.fc45` | `kwayland-devel` | Manquant | Requis (M3) | Plasma 6.8.3 | https://invent.kde.org/plasma/kwayland |
| **Wayland Utils** | `wayland-info` pour inspecter le compositeur | `1.3.0-4.fc45` | `1.3.0` | `wayland-utils` | Installé | Requis (Tests) | Fedora 45 | https://gitlab.freedesktop.org/wayland/wayland-utils |

---

## E. Dépendances C++ et Services Système

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **D-Bus (devel)** | Communication IPC système | `1.16.4-2.fc45` | `1.16.4` | `dbus-devel` | Installé | Requis | Fedora 45 | https://www.freedesktop.org/wiki/Software/dbus/ |
| **sdbus-cpp (devel)** | Bindings C++20 modernes pour D-Bus | *Non installé* (runtime `2.3.1` installé) | `2.3.1-3.fc45` | `sdbus-cpp-devel` | Manquant | Optionnel (recommandé) | C++20 | https://github.com/Kistler-Group/sdbus-cpp |
| **PipeWire (devel)** | Contrôle audio et capture vidéo | *Non installé* (runtime `1.6.12` installé) | `1.6.12-1.fc45` | `pipewire-devel` | Manquant | Requis (M4/M5) | PipeWire 1.6 | https://docs.pipewire.org/ |
| **NetworkManager (devel)** | Intégration réseau native | *Non installé* (runtime `1.58.1` installé) | `1.58.1-3.fc45` | `NetworkManager-libnm-devel` | Manquant | Requis (M4/M5) | NM 1.58 | https://networkmanager.dev/docs/libnm/latest/ |

---

## F. Dépendances Rust

| Nom | Rôle | Version installée | Version recommandée | Paquet / Outil | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Rustc & Cargo** | Compilation des services système (`services/*`) | `1.99.1` | `>= 1.80` | `rust`, `cargo` (ou `rustup`) | Installé | Requis | Fedora 45 | https://doc.rust-lang.org/ |
| **Rust Analyzer & Clippy** | LSP et linter Rust | Installé (`~/.cargo/bin`) | Dernière | `rust-analyzer`, `clippy` | Installé | Requis | Rust 1.99.1 | https://rust-analyzer.github.io/ |
| **Crates D-Bus (`zbus`)** | Services D-Bus asynchrones en Rust (`tokio`) | Géré par Cargo | `zbus >= 4.x` | `Cargo.toml` | À déclarer par service | Requis (M4) | Linux D-Bus | https://dbus2.github.io/zbus/ |

---

## G. Outils de Design UI/UX

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Inkscape** | Création d'icônes SVG et maquettes vectorielles | *Non installé* | `1.4.4-5.fc45` | `inkscape` | Manquant | Optionnel (Design) | Fedora 45 | https://inkscape.org/learn/ |
| **GIMP** | Édition d'assets raster et fonds d'écran | *Non installé* | `3.2.6-2.fc45` | `gimp` | Manquant | Optionnel (Design) | Fedora 45 | https://docs.gimp.org/ |

---

## H. Outils de Test, Profilage et Packaging

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Weston** | Compositeur Wayland imbriqué de test | `15.0.1` | `15.0.1` | `weston` | Installé | Requis (Tests) | Wayland | https://wayland.pages.freedesktop.org/weston/ |
| **GDB / Valgrind** | Débogage et détection fuites mémoire | `18.1` / `3.28.0` | Actuels | `gdb`, `valgrind` | Installé | Requis | Fedora 45 | https://valgrind.org/docs/ |
| **RPM Build** | Construction de paquets `.rpm` | `6.1.0-1.fc45` | `6.1.0` | `rpm-build` | Installé | Requis (M9) | Fedora 45 | https://rpm-packaging-guide.github.io/ |
| **RPM Devtools & rpmlint** | Génération de `.spec` et validation RPM | *Non installé* | `9.6-15.fc45` / `2.9.0-3.fc45` | `rpmdevtools`, `rpmlint` | Manquant | Requis (M9) | Fedora 45 | https://docs.fedoraproject.org/en-US/package-maintainers/ |
| **Mock** | Build RPM en chroot propre Fedora | *Non installé* | `6.9-1.fc45` | `mock` | Manquant | Optionnel (M9) | Fedora 45 | https://rpm-software-management.github.io/mock/ |

---

## I. Utilitaires Optionnels

| Nom | Rôle | Version installée | Version recommandée | Paquet Fedora | Statut | Requis / Optionnel | Compatibilité | Documentation officielle |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Clang / LLD / LLDB** | Chaîne LLVM alternative et `clang-format`/`clang-tidy` | *Non installé* | `23.1.6-1.fc45` | `clang`, `lld`, `lldb` | Manquant | Optionnel | Fedora 45 | https://clang.llvm.org/docs/ |
| **Qt Creator / KDevelop** | IDE spécialisés Qt/QML/KDE | *Non installé* | `20.0.1` / `26.08.3` | `qt-creator`, `kdevelop` | Manquant | Optionnel (VS Code présent) | Fedora 45 | https://doc.qt.io/qtcreator/ |

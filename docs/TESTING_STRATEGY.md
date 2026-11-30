# Stratégie de Tests & Environnement Sûr — Aether Desktop

**Principe fondamental :** Aucun test ne doit modifier, remplacer ou compromettre la session KDE Plasma 6.8.3 ni le gestionnaire d'affichage `plasmalogin.service` de l'hôte Fedora 45.

---

## 1. Pyramide de Tests

### Niveau 1 — Analyse statique & Linting (à chaque commit)
- **QML :** `qmllint-qt6` sur tous les fichiers `.qml` (`0` erreur, `0` avertissement).
- **C++ :** Compilation avec `-Wall -Wextra -Wpedantic` via CMake/Ninja.
- **Rust :** `cargo fmt --check`, `cargo clippy --workspace --all-targets -- -D warnings`.
- **RPM :** `rpmlint packaging/rpm/*.spec` (à partir de M9).

### Niveau 2 — Tests unitaires isolés (`ctest` & `cargo test`)
- **Qt/C++ (`QTest` / `QtQuickTest`) :** Exécution avec `QStandardPaths::setTestModeEnabled(true)` et `QT_QPA_PLATFORM=offscreen` (ou `wayland` si disponible) pour ne jamais toucher `~/.config/`.
- **Rust (`cargo test`) :** Tests unitaires des services et tests d'intégration D-Bus sur un bus de session privé (`dbus-run-session`).

### Niveau 3 — Tests d'applications QML indépendantes (Session courante)
- Durant les phases M1 à M7, les composants Aether (`aether-dock`, `aether-panel`, `aether-launcher`, apps) s'exécutent comme **applications Wayland indépendantes** dans la session KDE Plasma active :
  ```bash
  QT_QPA_PLATFORM=wayland ./build/bin/aether-dock
  ```
- Aucune modification de `/usr/share/wayland-sessions/` ni de `/usr/lib/` n'est requise.

### Niveau 4 — Tests compositeur Wayland isolé (`Weston` & `kwin_wayland` imbriqué)
- **Weston 15.0.1 (déjà installé) :** Permet de tester le comportement `zwlr_layer_shell_v1` et `xdg-shell` dans une fenêtre isolée sans perturber le bureau principal :
  ```bash
  weston --width=1280 --height=720 &
  WAYLAND_DISPLAY=wayland-1 ./build/bin/aether-panel
  ```
- **KWin Wayland imbriqué :** Permet de tester `org_kde_plasma_window_management` et les effets KWin en isolation :
  ```bash
  dbus-run-session kwin_wayland --wayland-display aether-nested --width 1280 --height 720
  ```

### Niveau 5 — Tests de Session Complète & RPM (M8 / M9)
- **Machine Virtuelle (QEMU/KVM / GNOME Boxes / virt-manager) :** Installation d'une VM Fedora 45 propre pour tester :
  - L'installation des paquets `.rpm` construits via `mock`.
  - La sélection d'`Aether Desktop` dans `plasmalogin.service` (`/usr/share/wayland-sessions/aether.desktop`).
  - Le démarrage complet de la session (`systemd --user`), la récupération après crash (`Restart=on-failure`) et la compatibilité SELinux (`Enforcing`, 0 AVC denial).

---

## 2. Journalisation et Rapports de Crash

- **Journalisation :**
  - C++/Qt : Catégories `QLoggingCategory("aether.<module>")` redirigées vers `journald`.
  - Rust : Crate `tracing` + `tracing-journald` / sortie structurée.
- **Inspection des logs en test :**
  ```bash
  journalctl --user -t aether-dock -f
  ```
- **Crashs & Fuites mémoire :** `gdb`, `valgrind --leak-check=full`, `coredumpctl list`.

# Architecture Technique — Aether Desktop

## 1. Principes Directeurs

Aether Desktop est un environnement de bureau Wayland-native modulaire, indépendant de KDE Plasma (tout en s'appuyant sur des briques éprouvées comme `KWin`, `layer-shell-qt` et certains `KDE Frameworks 6` sélectionnés).

### Séparation en 3 couches
1. **Couche Présentation (`shell/`, `apps/`, `libraries/design-system`, `libraries/components`)**
   - **Technologies :** Qt 6.11+, Qt Quick / QML, Qt Shader Tools, `layer-shell-qt` (`zwlr_layer_shell_v1`).
   - **C++20 :** Modèles de données (`QAbstractListModel`), intégration Wayland (`KWayland` / `plasma-window-management`), ponts D-Bus (`libraries/dbus`).
2. **Couche Services (`services/`)**
   - **Technologies :** Rust (`tokio`, `zbus`, `serde`, `tracing`) exécutés en tant que services utilisateur (`systemd --user`).
   - **Responsabilités :**
     - `settings` (`org.aetherdesktop.Settings`) : thème, préférences, schémas de configuration.
     - `system-info` (`org.aetherdesktop.SystemInfo`) : télémétrie CPU, RAM, GPU AMD (`sysfs`/`drm`), capteurs.
     - `network` (`org.aetherdesktop.Network`) : façade simplifiée sur `org.freedesktop.NetworkManager`.
     - `device-manager` (`org.aetherdesktop.DeviceManager`) : façade sur `UDisks2`, `UPower`, `PipeWire`/`WirePlumber`.
3. **Couche Système & Compositeur**
   - **Compositeur :** `kwin_wayland` (6.8.3+) pour la gestion des fenêtres, le rendu GPU AMD (`radeonsi`/ACO) et les protocoles Wayland (`zwlr_layer_shell_v1`, `wp_fractional_scale_manager_v1`, `ext_background_effect_manager_v1`).
   - **Daemons Linux :** `NetworkManager`, `PipeWire`, `WirePlumber`, `UDisks2`, `UPower`, `systemd-logind`, `xdg-desktop-portal`.

---

## 2. Communication Inter-Processus (IPC)

- **UI <-> Services :** Exclusivement via **D-Bus** (bus de session `org.aetherdesktop.*`) avec appels asynchrones et signaux `PropertiesChanged`.
- **Shell <-> Compositeur :** Protocoles Wayland standards (`zwlr_layer_shell_v1` pour dock/panel/notifications, `org_kde_plasma_window_management` pour le suivi des fenêtres).

---

## 3. Décisions Architecturales (ADR)

- **ADR-001 (Shell multi-processus) :** `aether-panel`, `aether-dock`, `aether-launcher` et `aether-notifications` sont des binaires distincts. Un crash d'un composant n'entraîne pas la chute du bureau entier, et chaque composant peut être testé isolément sur la session Plasma actuelle.
- **ADR-002 (Rust pour les daemons) :** Les services d'arrière-plan sont écrits en Rust (`zbus` + `tokio`) pour garantir la sûreté mémoire, une faible empreinte RAM et l'absence de blocage de l'interface QML.
- **ADR-003 (Compatibilité Gaming & Waydroid) :** Conservation de `kwin_wayland`, `gamemode`, `mangohud` et support natif de `waydroid` (Wayland multi-fenêtres) sans surcouche X11.

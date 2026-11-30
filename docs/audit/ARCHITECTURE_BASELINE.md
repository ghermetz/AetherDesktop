# Architecture — État de référence (baseline)

**Date :** 2026-11-30 · **Commit :** `3db8288` · Document descriptif : il décrit **ce qui existe**, pas ce qui devrait exister (voir `docs/architecture/ARCHITECTURE_REVIEW.md` pour l'évaluation).
Chaque affirmation provient de la lecture du code (`shell/*/main.cpp`, `packaging/session/*`, `libraries/`) ou d'une introspection de la session live.

---

## 1. Architecture annoncée vs architecture réelle

| Aspect | `ARCHITECTURE.md` (annoncé) | Réalité du dépôt |
| :--- | :--- | :--- |
| Couche services | 4 daemons Rust `zbus`/`tokio` en `systemd --user` (`org.aetherdesktop.Settings`, `.SystemInfo`, `.Network`, `.DeviceManager`) | **Aucune ligne de Rust.** L'intégration système est faite en C++ **dans les processus d'interface** (`SystemTrayBackend`, `SystemInfoHelper`, `StoreBackend`, `DockController`) et en QML |
| IPC UI ↔ services | D-Bus `org.aetherdesktop.*` | N'existe pas. Les processus d'UI parlent **directement** aux services système (NetworkManager, BlueZ, logind, KWin…) et lancent des **outils en ligne de commande** via `QProcess` |
| `libraries/dbus` | Ponts D-Bus C++ | Vide (`.gitkeep`) |
| Shell | `aether-panel`, `aether-dock`, `aether-launcher`, `aether-notifications` : binaires distincts pour l'isolation (ADR-001) | `aether-panel` existe mais n'est démarré par rien ; `aether-notifications` n'existe pas : **le dock** possède `org.freedesktop.Notifications`, la zone système, `org.aether.Shell` et la barre des tâches |
| Flou | `ext_background_effect_manager_v1` | `KWindowEffects::enableBlurBehind` (protocole KWin) |
| Compositeur | `kwin_wayland` | Conforme |
| Kirigami, KConfig, KIO | Cités comme briques | Non utilisés ; seule `KF6::WindowSystem` est liée |

---

## 2. Démarrage de session (vérifié)

```mermaid
sequenceDiagram
    participant PL as plasmalogin.service
    participant SW as startaether-wayland
    participant K as kwin_wayland
    participant I as aether-session-init
    participant SD as systemd --user / D-Bus
    participant W as aether-wallpaper
    participant D as aether-dock --exclusive
    PL->>SW: exec plasma-dbus-run-session-if-needed
    SW->>SW: force LANG=fr_FR.UTF-8, XKB fr, XDG_CURRENT_DESKTOP=Aether:KDE<br/>QML_IMPORT_PATH, LD_LIBRARY_PATH, XCURSOR_THEME=Aether-Glass
    SW->>K: exec kwin_wayland --xwayland --exit-with-session=aether-session-init
    K->>I: à l'initialisation
    I->>SD: dbus-update-activation-environment --systemd (WAYLAND_DISPLAY, XDG_*, XCURSOR_*)
    I->>SD: start aether-session.target, xdg-desktop-portal*.service
    I->>I: kwalletd6 &, agent polkit &, waydroid session start & (si présents)
    loop jusqu'à arrêt propre du dock
        I->>W: lance (LayerBackground)
        I->>D: lance (avant-plan) · si crash : relance après 0,5 s
        I->>W: arrêt à chaque itération
    end
    I->>SD: stop aether-session.target
```

Règles de sortie : le dock qui se termine avec le code 0 termine la session ; un code différent de 0 et de 143 (SIGTERM) déclenche un redémarrage immédiat, **sans délai croissant ni plafond** ; un fichier `$XDG_RUNTIME_DIR/aether-reload-$UID` force une relance (script `reload-aether-shell.sh`).

Configuration par défaut imposée au compositeur via `XDG_CONFIG_DIRS=/usr/local/share/aether/xdg:…` : `kwinrc` (4 bureaux, effets blur/contrast/slide/fade, `Meta` seul → `org.aether.Shell /AetherShell toggleLauncher`, pas de bordures électriques), `kglobalshortcutsrc` (raccourcis des `.desktop` Aether et d'applications système), `kcminputrc`, `kxkbrc`, `foot.ini`. Les fichiers utilisateur de Plasma ne sont jamais écrits.

---

## 3. Surfaces Wayland (layer-shell)

| Binaire | Couche | Ancrages | Marges (g,h,d,b) | Zone exclusive | Clavier | Portée (`scope`) | Persistence |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `aether-dock` | Top | bas + gauche + droite | 8, 0, 8, 6 | 62 (`--exclusive`), 76 en mode pilule | **Aucune** | `aether-dock` | persistant, 1 fenêtre par écran |
| `aether-panel` | Top | haut + gauche + droite | 0 | 36 si `--exclusive` | **Aucune** | `aether-panel` | non démarré |
| `aether-launcher` | Overlay | bas + gauche | 8, 0, 0, 10 | 0 | À la demande | `aether-launcher` | éphémère (`Qt.quit()` à la perte d'activation) |
| `aether-control-panel` | Overlay | haut + droite + bas | 0, 8, 8, 10 | 0 | À la demande | `aether-control-panel` | éphémère |
| `aether-snap-layouts` | Overlay | bas | 0, 0, 0, 10 | 0 | À la demande | `aether-snap-layouts` | éphémère |
| `aether-wallpaper` | Background | les 4 | 0 | −1 | Aucune | `aether-wallpaper` | persistant, 1 fenêtre par écran |

Ouverture des surfaces éphémères : raccourci global → KGlobalAccel lance le `.desktop` correspondant, ou `Meta` seul → KWin appelle `org.aether.Shell.toggleLauncher()` (dock) qui lance/ferme le lanceur. Fermeture : `Escape`, perte d'activation (minuteur de grâce de 60 ms) ou bascule.

---

## 4. Bibliothèques et modules QML

| Cible CMake | URI QML | Types C++ exposés | QML | Dépend |
| :--- | :--- | :--- | :--- | :--- |
| `aether_design_system` | `Aether.DesignSystem` | `AetherSettings` (singleton) | `Theme` (singleton), `ThemeColors`, `ThemeTypography`, `ThemeSpacing`, `ThemeRadius`, `ThemeMotion` | Qt Core/Gui/Quick/Qml |
| `aether_components` | `Aether.Components` | `AppLauncher`, `DesktopAppModel`, `GlassBlur`, `SystemTrayBackend` | `AetherButton`, `AetherCard`, `AetherDialog`, `AetherGlassSurface`, `AetherSwitch`, `AetherTextField` | design-system, Qt DBus, KF6::WindowSystem |
| `aether-dock` | `Aether.Dock` | `DockController`, `WindowTrackerModel` | `DockWindow` | components, LayerShellQt, Plasma::KWaylandClient, Qt DBus |
| `aether-snap-layouts` | `Aether.SnapLayouts` | `SnapController` | `SnapWindow` | components, LayerShellQt, Qt DBus |
| `aether-control-panel`, `aether-launcher`, `aether-panel` | `Aether.ControlPanel`, `.Launcher`, `.Panel` | — | 1 fichier chacun | components, LayerShellQt |
| `aether-wallpaper` | `Aether.Wallpaper` | — | `WallpaperWindow` | design-system, LayerShellQt |
| `aether-settings` | `Aether.SettingsApp` | `SystemInfoHelper` | `SettingsWindow` | components, Qt Network |
| `aether-store` | `Aether.Store` | `StoreBackend` | `StoreWindow` | components |

Résolution des modules : chaque `main.cpp` fait `engine.addImportPath(AETHER_QML_IMPORT_DIR)` avec un **chemin absolu compilé** (`<arbre de build>/qml`) placé en tête de liste, puis la variable d'environnement `QML_IMPORT_PATH=/usr/local/lib64/qml:…` (session), puis les chemins Qt.

Fournisseurs d'images : `image://theme/<icône>` (`ThemeIconProvider`, pixmaps, thread GUI) dans dock, launcher, control-panel, settings, store ; `image://winthumb/…` (`WindowThumbnailProvider`) dans le dock.
Propriétés de contexte (non typées, invisibles à `qmllint`) : `initialReserveSpace`, `initialFullWidth`, `initialUseDistroLogo` (dock), `initialPanelPage` (panneau), `initialSettingsPage` (paramètres).

---

## 5. Interfaces entre processus et avec le système

| Direction | Interface | Fournisseur → consommateur | Mode |
| :--- | :--- | :--- | :--- |
| Fourni | D-Bus session `org.aether.Shell`, objet `/AetherShell` : `toggleLauncher()`, `toggleControlPanel()` | dock → KWin (`ModifierOnlyShortcuts`), tout client de la session | asynchrone, sans argument |
| Fourni | D-Bus session `org.freedesktop.Notifications` | dock → toutes les applications | démon de notifications |
| Consommé | Wayland `org_kde_plasma_window_management` | KWin → dock (`WindowTrackerModel`) | protocole |
| Consommé | D-Bus `org.kde.KWin` (scripts, `ScreenShot2`), `org.kde.KGlobalAccel` | KWin → dock, snap-layouts | D-Bus |
| Consommé | Wayland flou d'arrière-plan (`KWindowEffects`) | KWin → `GlassBlur` | protocole |
| Consommé | Bus système : NetworkManager, BlueZ, UPower/logind, PipeWire/WirePlumber, etc. | services système → `SystemTrayBackend`, `SystemInfoHelper`, `StoreBackend` | D-Bus **et** outils en ligne de commande via `QProcess` |
| Consommé | Lancement d'applications : `.desktop` (KApplicationTrader ou analyse manuelle — voir audit du launcher), `Exec` + codes de champs, liste de repli `cmds` des applications épinglées | `AppLauncher`, `DesktopAppModel` | `QProcess::startDetached` |

**Propagation des erreurs.** Il n'existe **aucun mécanisme structuré** : pas de catégorie de journalisation (2 `qWarning` dans tout le projet, aux points d'entrée), pas de remontée d'échec vers l'interface, pas de code d'erreur partagé entre modules. Un sous-processus qui échoue, un service D-Bus absent ou une valeur de configuration invalide se traduisent par un état vide ou figé dans la vue. *(Détail par commande : `docs/security/SECURITY_AUDIT.md`.)*

---

## 6. Gestion de la configuration

Fichier unique `$XDG_CONFIG_HOME/aether/aetherrc` (format INI via `QSettings`), écrit par `AetherSettings` ; synchronisation inter-processus par `QFileSystemWatcher` sur le fichier.

| Clé | Type | Défaut | Bornes | Consommateur |
| :--- | :--- | :--- | :--- | :--- |
| `Appearance/themeMode` | entier | 0 (Sombre) ; 1 Clair ; 2 Contraste élevé | **non validé** | tous |
| `Appearance/glassOpacity` | réel | 0,26 | 0,10 – 1,0 | design system |
| `Appearance/windowEffectEnabled` | booléen | vrai | — | effets de fenêtre |
| `Appearance/reducedMotion` | booléen | faux | — | `Theme.motion` |
| `Appearance/wallpaperPath` | chaîne | vide | — | fond d'écran |
| `Dock/fullWidth`, `Dock/centered`, `Dock/useDistroLogo` | booléens | vrai, faux, faux | — | dock |
| `Dock/height` | entier | 56 | 40 – 84 | dock |
| `Dock/sideMargin` | entier | 8 | 0 – 240 | dock |
| `Dock/cornerRadius` | entier | 16 | 0 – 32 | dock |
| `Dock/position` | chaîne | `bottom` | `bottom` \| `top` | dock |
| `Dock/pinnedAppsJson` | JSON (`[{id,label,icon,cmds}]`) | 6 applications en dur (libellés français) | — | dock, launcher |

Caractéristiques : le fichier est créé avec ses défauts au premier démarrage de tout binaire ; chaque setter appelle `saveValue()` → nouvelle instance `QSettings` + `sync()` (écriture disque immédiate, à chaque changement de propriété) ; les défauts sont répétés en trois endroits et les bornes en deux ; les valeurs par défaut des applications épinglées référencent `aether-files` (application inexistante).

---

## 7. Privilèges et intégration Fedora

- Tous les composants tournent **non privilégiés** dans la session utilisateur ; aucun service système, aucune règle polkit, aucune politique D-Bus propre.
- Les actions privilégiées éventuelles passent par des outils existants (à vérifier commande par commande).
- Déploiement dans `/usr/local` (hors RPM) + un fichier dans `/usr/share/wayland-sessions` ; coexistence avec Plasma assurée par l'isolement des chemins et l'usage de `XDG_CONFIG_DIRS` pour les défauts.
- SELinux `Enforcing` sur l'hôte ; contexte des fichiers `/usr/local` : `usr_t` (après `restorecon`).

---

## 8. Ce que l'architecture fait bien

- Un crash du dock ne fait pas tomber le compositeur ni les applications ; le script de session relance le shell.
- Modèle multi-fenêtres par écran natif (`screenAdded` / `screenRemoved`).
- Un module QML par exécutable + deux bibliothèques partagées : séparation claire des responsabilités de *build*.
- Compilé avec un jeu d'avertissements strict et zéro avertissement.
- Configuration par défaut du compositeur injectée sans écrire dans les fichiers utilisateur.

## 9. Limites structurelles (résumé ; détail dans `ARCHITECTURE_REVIEW.md`)

1. **Le dock est un point unique de défaillance** qui contredit la rationale d'isolation d'ADR-001 (notifications + zone système + barre des tâches + service de lancement).
2. **Logique d'intégration système dans l'interface** : pas de propriétaire unique par domaine (réseau, Bluetooth, son présents à la fois dans le panneau et dans Paramètres — à confirmer par l'audit de code), dupliquée entre processus au lieu d'être factorée.
3. **Aucune observabilité** : pas de journalisation, pas de propagation d'erreur.
4. **Chemin QML compilé en dur** : couplage entre les binaires installés et l'arbre de build.
5. **Inversion de couche** : la couche de tokens (`design-system`) porte la configuration et les défauts métier du dock.
6. **La documentation d'architecture décrit un système qui n'existe pas** (Rust, `libraries/dbus`, notifications séparées).

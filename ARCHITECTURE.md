# Architecture technique — Aether Desktop

**Ce document décrit le code tel qu'il existe** (vérifié le 2026-12-05 sur `audit/professionalization`, commit `e587733`). L'évaluation de cette architecture et les chantiers proposés sont dans `docs/architecture/` (`ARCHITECTURE_REVIEW.md`, `ARCHITECTURE_IMPROVEMENTS.md`) ; l'état de référence mesuré est dans `docs/audit/ARCHITECTURE_BASELINE.md`.

> La version précédente de ce fichier décrivait quatre démons Rust, `libraries/dbus` rempli de ponts D-Bus et un binaire `aether-notifications`. Rien de tout cela n'existe dans le dépôt : voir §5 (ADR-001, ADR-002).

## 1. Principes directeurs

- **Shell Wayland natif, sans fork de compositeur.** Les surfaces du shell sont des fenêtres `layer-shell` (`layer-shell-qt`) affichées par `kwin_wayland`.
- **Multi-processus.** Un binaire par composant, deux bibliothèques partagées ; l'arrêt d'un composant n'entraîne pas celui des applications.
- **Indépendant de Plasma, compatible avec Plasma.** Pas de `plasmashell` ; aucune écriture dans les fichiers utilisateur de Plasma ; installation dans `/usr/local`, defaults du compositeur injectés par `XDG_CONFIG_DIRS`.
- **Intégration système en C++ dans les processus d'interface** : D-Bus (session et système) et outils en ligne de commande.

### Couches

| Couche | Emplacement | Contenu |
| :--- | :--- | :--- |
| Présentation | `shell/*`, `apps/*` | un module QML et un `main.cpp` par exécutable, contrôleurs C++ (`DockController`, `SnapController`, `SystemInfoHelper`, `StoreBackend`) |
| Bibliothèques partagées | `libraries/design-system` (`Aether.DesignSystem`), `libraries/components` (`Aether.Components`) | tokens et `AetherSettings` ; composants QML, `DesktopAppModel`, `AppLauncher`, `SystemTrayBackend`, `ThemeIconProvider`, `GlassBlur` |
| Compositeur et services | hors dépôt | `kwin_wayland` 6.8, Xwayland, NetworkManager, BlueZ, PipeWire / WirePlumber, UPower, logind, xdg-desktop-portal, lecteurs MPRIS |

## 2. Processus

| Binaire | Rôle | Cycle de vie |
| :--- | :--- | :--- |
| `aether-dock` | barre des tâches et dock ; zone système ; zone de notification (`StatusNotifierItem`) ; démon de notifications ; service `org.aether.Shell` | persistant, un par écran ; relancé par la session avec un délai croissant (0,5 s → 8 s) |
| `aether-launcher` | menu des applications | à la demande (`Super`, `org.aether.Shell.toggleLauncher()`) ; se ferme à la perte d'activation |
| `aether-control-panel` | panneau latéral : réseau, Bluetooth, son, média, calendrier, notifications, session | à la demande (`Super+I`) |
| `aether-snap-layouts` | choix d'une disposition de fenêtres | à la demande (`Super+Z`) |
| `aether-settings` | application Paramètres (12 pages) | à la demande (fenêtre normale) |
| `aether-store` | logithèque (RPM, Flatpak, Snap, COPR) | à la demande (fenêtre normale) |
| `aether-wallpaper` | fond d'écran (couche `background`) | persistant, un par écran |
| `aether-panel` | barre supérieure | construit et installé, **non démarré par la session** |
| `aether-gallery` | galerie du design system | construit avec `BUILD_TESTING` seulement |

Les trois fenêtres à la demande (`aether-launcher`, `aether-control-panel`, `aether-snap-layouts`) s'ouvrent sur l'écran de la barre du dock qui les demande : la barre transmet son écran (`--screen <nom>`, le nom que KWin donne à la sortie). Lancées par un raccourci clavier, sans argument, elles prennent l'écran que KWin déclare actif — celui de la fenêtre active ou celui qui est sous le pointeur — ; `Meta` seule passe par le dock, qui demande cet écran à KWin. Une surface layer-shell qui ne désigne pas d'écran va sur l'écran principal. Une fenêtre déjà ouverte sur un autre écran cède la place à celle qui est demandée ; une ouverte au clavier, qui ne désigne donc aucun écran, est fermée par n'importe quelle barre (`libraries/components/WindowScreen.h`).

Répertoires présents mais vides (`.gitkeep`, hors build) : `services/` (4 sous-dossiers), `libraries/dbus`, `apps/files`, `apps/launcher`, `apps/system-monitor`, `shell/dashboard`, `shell/notifications`, `design/{icons (sauf le logo),mockups,themes,wallpapers}`.

## 3. Interfaces entre processus et avec le système

| Direction | Interface | Fournisseur → consommateur |
| :--- | :--- | :--- |
| Fournie | D-Bus session `org.aether.Shell`, objet `/AetherShell` : `toggleLauncher()`, `toggleControlPanel()` | dock → KWin (`ModifierOnlyShortcuts`), tout client |
| Fournie | D-Bus session `org.freedesktop.Notifications` | dock → toutes les applications |
| Fournie | D-Bus session `org.kde.StatusNotifierWatcher` (`/StatusNotifierWatcher`) | dock → applications à icône de notification ; le dock lit ensuite les propriétés `org.kde.StatusNotifierItem` de chaque élément |
| Consommée | Wayland `org_kde_plasma_window_management` (liste des fenêtres) | KWin → dock |
| Consommée | Wayland flou d'arrière-plan (`KWindowEffects::enableBlurBehind`), capture `org.kde.KWin.ScreenShot2`, scripts KWin, `org.kde.KGlobalAccel` | KWin → dock, `snap-layouts`, composants de verre |
| Consommée | D-Bus session `org.kde.KWin` (`/KWin`) : `activeOutputName`, `showingDesktop`, `nextDesktop`, `previousDesktop` | KWin → dock, lanceur, panneau de configuration |
| Consommée | Bus système : NetworkManager, BlueZ, UPower, logind, PipeWire / WirePlumber, MPRIS | → `SystemTrayBackend`, `SystemInfoHelper`, `StoreBackend` — par D-Bus **et** par outils en ligne de commande (`nmcli`, `bluetoothctl`, `wpctl`, `dnf`, `flatpak`, `snap`…) |
| Consommée | Fichiers `.desktop` et protocole `Exec` | → `DesktopAppModel` (liste), `AppLauncher` (lancement) |

**Configuration.** Un fichier, `$XDG_CONFIG_HOME/aether/aetherrc` (`QSettings`), écrit par `AetherSettings` et surveillé par `QFileSystemWatcher` dans chaque processus ; valeurs bornées à l'écriture et à la lecture. Les notifications sont dans `$XDG_CONFIG_HOME/aether/notifications.json`.

**Installation déplaçable.** Chaque exécutable cherche ses modules QML relativement à sa propre position (`<binaire>/../<répertoire de bibliothèques>/qml`, puis `<binaire>/qml`, puis le chemin de compilation) — `libraries/design-system/AetherQmlPaths.h`, le répertoire étant celui que CMake retient pour la distribution (`lib64` sur Fedora et openSUSE, `lib` sur Arch Linux, Debian et Ubuntu) — et trouve ses bibliothèques par un RUNPATH en `$ORIGIN`. Dix modules QML sont installés (huit exécutables, deux bibliothèques) ; la galerie ne l'est pas. Chaque greffon QML porte un second nom, `lib<nom>.so`, que Debian et Ubuntu exigent (`aether_alias_qml_plugin_with_lib_prefix`, `CMakeLists.txt` racine).

## 4. Session

```
aether.desktop (Exec=/usr/local/bin/startaether-wayland, DesktopNames=Aether;KDE)
└─ startaether-wayland        bus D-Bus privé si la session n'en fournit pas ; locale et clavier
   │                          conservés (français par défaut) ; XDG_CURRENT_DESKTOP=Aether:KDE ;
   └─ kwin_wayland --xwayland --exit-with-session=aether-session-init
      └─ aether-session-init  cible systemd utilisateur, portails, agents (portefeuille, polkit), Waydroid ;
                              puis, jusqu'à l'arrêt du dock : aether-wallpaper + aether-dock --exclusive,
                              dock relancé après 0,5 s, 1 s, 2 s, 4 s, 8 s s'il échoue (arithmétique du shell seule)
```

La sortie du dock avec le code 0 termine la session. `$XDG_RUNTIME_DIR/aether-reload-<uid>` force une relance (`scripts/reload-aether-shell.sh`). Les scripts de session cherchent à plusieurs emplacements les programmes dont le chemin dépend de la distribution (agent polkit, outil D-Bus de Qt, répertoire des bibliothèques) ; ce qui est vérifié par distribution est dans `docs/INSTALLATION.md`. Les defaults de KWin (`kwinrc`, `kglobalshortcutsrc`…) sont lus dans `/usr/local/share/aether/xdg`, placé en tête de `XDG_CONFIG_DIRS`.

## 5. Décisions architecturales

- **ADR-001 — Shell multi-processus (amendé).** Les binaires sont `aether-dock`, `aether-launcher`, `aether-control-panel`, `aether-snap-layouts`, `aether-wallpaper`, `aether-settings` et `aether-store`. `aether-notifications` n'existe pas : **le dock** porte les notifications, la zone de notification, la zone système, `org.aether.Shell` et la barre des tâches — c'est un point unique de défaillance, atténué par la reprise sur plantage de la session. `aether-panel` est construit et installé mais rien ne le lance ; son sort est une décision ouverte.
- **ADR-002 — Services en Rust (non réalisé).** Le dépôt ne contient aucune ligne de Rust : `services/` et `libraries/dbus` sont vides. L'intégration système se fait en C++ dans les processus d'interface (voir §3). Rester en C++ et factoriser, ou introduire un service, est une décision ouverte (`ARCHITECTURE_REVIEW.md`).
- **ADR-003 — Compositeur et jeu.** `kwin_wayland` avec Xwayland, sans surcouche X11. Le lanceur filtre les applications Waydroid et la session démarre `waydroid session start` si Waydroid est installé. `gamemode` et `mangohud` ne sont pas utilisés par le code du projet.
- **ADR-004 — Installation indépendante de l'arbre de compilation.** Les modules QML sont résolus relativement à l'exécutable et les bibliothèques par `$ORIGIN` (2026-11-30) ; vérifié par un test de relocalisation.
- **ADR-005 — Flou fourni par KWin.** Le verre délègue le flou à `KWindowEffects::enableBlurBehind` (protocole KWin), pas à `ext_background_effect_manager_v1`.
- **ADR-006 — Icônes du shell embarquées.** Les glyphes du shell sont un jeu de SVG compilé dans `libaether_components` (`AetherIcon`), indépendant du thème d'icônes de la machine ; les icônes d'*applications* restent celles du thème.
- **ADR-007 — Aucune écriture dans la configuration de Plasma.** Les defaults sont injectés par `XDG_CONFIG_DIRS` ; le script d'installation ne touche que `/usr/local` et `/usr/share/wayland-sessions/aether.desktop`.

## 6. Limites structurelles

Elles sont analysées dans `docs/architecture/ARCHITECTURE_REVIEW.md` et chiffrées dans `docs/audit/TECHNICAL_DEBT.md` : le dock comme point unique de défaillance ; l'intégration système dupliquée entre processus au lieu d'avoir un propriétaire par domaine ; aucune journalisation ni propagation d'erreur structurée ; attentes bloquantes sur le thread graphique ; couche de tokens portant la configuration.

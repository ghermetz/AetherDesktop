# Inventaire complet du projet — Aether Desktop

**Date :** 2026-11-30 · **Commit audité :** `3db8288` (`main` = `origin/main`) · **Branche de travail :** `audit/professionalization`
**Hôte :** Fedora 45 · kernel 7.3.6 · KDE Plasma / KWin 6.8.3 · Qt 6.11.2 · KF 6.32.0 · GCC 16.2.1 · CMake 4.3.0 · Ninja 1.13.2
**Matériel :** AMD Ryzen 7 3800X (8 c./16 t.) · 31 Gio RAM · Radeon RX 7600 (Navi 33, `radeonsi`/Mesa 26.2.7) · 1 écran actif `HDMI-A-2` 1920×1080@60, échelle 1
**Contexte :** la session Aether elle-même est en cours d'exécution sur ce poste (voir §9).

> Chaque chiffre de ce document a été obtenu par une commande ou par lecture du code. Les points qui restent à vérifier sont explicitement marqués **À VÉRIFIER**.
>
> **Mise à jour du 2026-12-04.** L'inventaire décrit `3db8288`. Depuis : 15 commits de correction (30/11, `REFACTORING_REPORT.md`), puis `62d6f0e` (zone de notification dans le dock, installation autonome) et `0b56749`. Les totaux de lignes et de fichiers ont changé : voir `POST_AUDIT_REVIEW.md`.

---

## 1. Résumé exécutif

| Fait | Valeur |
| :--- | :--- |
| Fichiers suivis | 497, dont **357 dans `assets/`** (thèmes de curseurs) ; 140 fichiers de travail |
| Code écrit à la main | **10 786 lignes** — QML 6 266 · C++ 3 618 · en-têtes 902 |
| Autres sources | CMake 449 · scripts shell 250 · configuration de session 219 · Python (générateur de curseurs) 411 |
| Cibles de build | 2 bibliothèques (modules QML), 8 exécutables, 1 galerie, 2 binaires de tests |
| Concentration | Les 5 plus gros fichiers totalisent **5 337 lignes, soit 49,5 % du code** |
| Build propre (Release, sans ccache) | 3,4 s de configuration + **28,6 s** de compilation (262 étapes, 269 s CPU) — **0 avertissement** |
| Tests | **3/3 réussis en 0,28 s** (11 cas au total) |
| Lint QML (cible de build `all_qmllint`) | **1 734 avertissements**, 0 erreur — non exécuté par le build par défaut |
| Historique Git | 4 commits, tous le 2026-11-30 entre 19h14 et 19h22 ; **tout le code tient dans le commit initial** |
| Couche Rust | **Aucune ligne** ; `services/*` ne contiennent que `.gitkeep` (contrairement à `ARCHITECTURE.md`) |
| Empreinte live | dock : PSS 184 Mo (RSS 301 Mo), CPU au repos 0,0–0,3 % · fond d'écran : PSS 44 Mo |

**Constat général.** Le projet est petit, homogène et compile sans avertissement sous un jeu de flags strict. Sa dette n'est pas dans le compilateur : elle est **structurelle** (quatre fichiers QML de 900 à 1 600 lignes, duplication entre applications), **qualitative** (1 734 avertissements QML jamais remontés, 27 couleurs en dur dans la logithèque, aucune annotation d'accessibilité hors composants partagés), **documentaire** (architecture, design system et dépendances décrivent un projet différent de celui du dépôt) et **packaging** (les binaires installés dépendent de l'arbre de build).

---

## 2. Répertoire

```
AetherDesktop/
├── CMakeLists.txt            racine : Qt6, KF6::WindowSystem, LayerShellQt, KWayland, ECM
├── libraries/
│   ├── design-system/        Theme*.qml (tokens) · AetherSettings (config persistante)   → Aether.DesignSystem
│   ├── components/           6 contrôles Aether*.qml · SystemTrayBackend · DesktopAppModel ·
│   │                         AppLauncher · GlassBlur · ThemeIconProvider                 → Aether.Components
│   └── dbus/                 vide (.gitkeep)
├── shell/
│   ├── dock/                 DockWindow.qml · DockController · WindowTrackerModel · miniatures → aether-dock
│   ├── launcher/             LauncherWindow.qml                                             → aether-launcher
│   ├── control-panel/        ControlPanelWindow.qml                                         → aether-control-panel
│   ├── snap-layouts/         SnapWindow.qml · SnapController                               → aether-snap-layouts
│   ├── workspace/            WallpaperWindow.qml                                            → aether-wallpaper
│   ├── panel/                PanelWindow.qml — **aucun lanceur**                            → aether-panel
│   ├── notifications/        vide · dashboard/ vide
├── apps/
│   ├── control-center/       SettingsWindow.qml (1 570 l.) · SystemInfoHelper              → aether-settings
│   ├── store/                StoreWindow.qml · StoreBackend                                 → aether-store
│   ├── files/ · launcher/ · system-monitor/   vides (.gitkeep)
├── services/                 settings · system-info · network · device-manager : **vides**
├── tests/                    tst_design_system (QML) · tst_shell_controllers (C++) · gallery/
├── packaging/
│   ├── session/              startaether-wayland · aether-session-init · aether.desktop ·
│   │                         aether-session.target · 3 .desktop · xdg/{kwinrc,kglobalshortcutsrc,…}
│   └── rpm/                  vide
├── scripts/                  install / uninstall / reload de session · dépendances de dev
├── assets/cursors/           5 thèmes Xcursor × 69 curseurs + générateur Python
├── design/                   logo SVG uniquement (icons/ mockups/ themes/ wallpapers/ vides)
├── docs/                     6 documents + 6 captures d'écran
└── .agents/                  rules/AGENTS.md · skills/ (26) · UPSTREAM_SKILLS.md
```

Taille du dépôt : 8,7 Mo (ressources 4,1 Mo, `.git` 2,4 Mo). Plus gros fichiers suivis : captures d'écran (214 Ko) et curseurs animés (185 Ko).

---

## 3. Inventaire des modules

| Cible | Type | Répertoire | Lignes | Rôle vérifié dans le code |
| :--- | :--- | :--- | ---: | :--- |
| `aether_design_system` | biblio + module QML `Aether.DesignSystem` | `libraries/design-system` | 646 | Tokens (`Theme` singleton : couleurs, typographie, espacements, rayons, mouvements) ; `AetherSettings` (singleton C++, `aetherrc`, synchronisation inter-processus par `QFileSystemWatcher`) |
| `aether_components` | biblio + module QML `Aether.Components` | `libraries/components` | 1 799 | 6 contrôles (`AetherButton` 4 variantes, `Card`, `Dialog`, `GlassSurface`, `Switch`, `TextField`) ; backends : `SystemTrayBackend` (878 l.), `DesktopAppModel` (314), `AppLauncher` (151), `GlassBlur` (125), `ThemeIconProvider` (36) |
| `aether-dock` | exécutable + QML `Aether.Dock` | `shell/dock` | 2 147 | Barre des tâches / dock, zone système, **démon de notifications `org.freedesktop.Notifications`**, **service `org.aether.Shell`** (`toggleLauncher`, `toggleControlPanel`), miniatures de fenêtres ; une fenêtre layer-shell par écran |
| `aether-launcher` | exécutable + QML `Aether.Launcher` | `shell/launcher` | 544 | Menu démarreur (surface `LayerOverlay`, se ferme en `Qt.quit()` à la perte d'activation) |
| `aether-control-panel` | exécutable + QML `Aether.ControlPanel` | `shell/control-panel` | 1 088 | Panneau latéral (réseau, Bluetooth, son, calendrier, médias, notifications, session) |
| `aether-snap-layouts` | exécutable + QML `Aether.SnapLayouts` | `shell/snap-layouts` | 331 | Dispositions de fenêtres par scripts KWin |
| `aether-wallpaper` | exécutable + QML `Aether.Wallpaper` | `shell/workspace` | 140 | Fond d'écran (`LayerBackground`, une fenêtre par écran) |
| `aether-panel` | exécutable + QML `Aether.Panel` | `shell/panel` | 138 | Barre supérieure — construit et installé, **démarré par rien** |
| `aether-settings` | exécutable + QML `Aether.SettingsApp` | `apps/control-center` | 1 918 | Application Paramètres (12 pages dans un seul fichier de 1 570 l.) |
| `aether-store` | exécutable + QML `Aether.Store` | `apps/store` | 1 516 | Logithèque (RPM, Flatpak, Snap) |
| `aether-gallery` | exécutable de test + QML `Aether.Gallery` | `tests/gallery` | 268 | Galerie des composants |
| `tst_design_system` · `tst_shell_controllers` | tests | `tests` | 251 | 5 cas QML + 6 cas C++ |

Répartition du QML : Paramètres 1 570 · Dock 1 095 · Panneau 1 029 · Logithèque 932 · Launcher 495 · composants 295 · galerie 246 · snap 156 · panel 91 · test 93 · fond d'écran 74 · design system 190.
Répartition du C++ (en-têtes inclus) : composants 1 504 · dock 1 162 · logithèque 559 · design system 456 · paramètres 314 · snap 132 · tests 158 · points d'entrée 304.

### Dossiers ne contenant qu'un `.gitkeep`

`libraries/dbus` · `shell/notifications` · `shell/dashboard` · `apps/files` · `apps/launcher` · `apps/system-monitor` · `services/{settings,system-info,network,device-manager}` · `packaging/rpm` · `design/{mockups,themes,wallpapers}`.

---

## 4. Architecture et dépendances

### 4.1 Modèle de processus (vérifié sur la session live)

```mermaid
flowchart TB
    PL["plasmalogin.service"] --> S["startaether-wayland"]
    S --> K["kwin_wayland --xwayland<br/>--exit-with-session=aether-session-init"]
    K --> I["aether-session-init<br/>(boucle de supervision, redémarrage 0,5 s)"]
    I --> W["aether-wallpaper<br/>LayerBackground · PSS 44 Mo"]
    I --> D["aether-dock --exclusive<br/>LayerTop · PSS 184 Mo"]
    D --- N["possède : org.freedesktop.Notifications<br/>org.aether.Shell · zone système"]
    K -. "raccourcis kglobalshortcutsrc / Meta seul" .-> L
    K -. "raccourcis" .-> C
    K -. "raccourcis" .-> P
    L["aether-launcher<br/>LayerOverlay, éphémère"] 
    C["aether-control-panel<br/>LayerOverlay, éphémère"]
    P["aether-snap-layouts<br/>LayerOverlay, éphémère"]
    U["utilisateur"] --> ST["aether-settings"]
    U --> SE["aether-store"]
```

Deux processus persistants (dock, fond d'écran), trois surfaces à la demande, deux applications. `aether-panel` n'est lancé par aucun script.

### 4.2 Graphe de dépendances CMake

```mermaid
flowchart LR
    Qt["Qt6 : Core Gui Quick Qml DBus (Network)"] 
    KF["KF6::WindowSystem"]
    LS["LayerShellQt::Interface"]
    KW["Plasma::KWaylandClient"]
    DS["aether_design_system"] --> Qt
    CP["aether_components"] --> DS
    CP --> KF
    CP --> Qt
    D["aether-dock"] --> CP
    D --> LS
    D --> KW
    L["aether-launcher"] --> CP
    L --> LS
    C["aether-control-panel"] --> CP
    C --> LS
    P["aether-snap-layouts"] --> CP
    P --> LS
    W["aether-wallpaper"] --> DS
    W --> LS
    ST["aether-settings"] --> CP
    SE["aether-store"] --> CP
    T["tests"] --> CP
```

Chaque exécutable porte son **propre module QML** (`Aether.Dock`, `Aether.Launcher`, …) via `qt_add_qml_module`. `AetherSettings` — y compris la liste des applications épinglées du dock — vit dans la couche design-system : inversion de couche légère (la couche de tokens connaît les defaults du dock, avec des libellés en dur en français, dont un gestionnaire de fichiers `aether-files` qui n'existe pas).

### 4.3 Interfaces externes (vérifiées)

| Type | Interface | Utilisée par |
| :--- | :--- | :--- |
| Wayland | `zwlr_layer_shell_v1` (via `LayerShellQt`) | les 6 surfaces ; portées `aether-dock`, `aether-launcher`, `aether-control-panel`, `aether-snap-layouts`, `aether-wallpaper`, `aether-panel` |
| Wayland | `org_kde_plasma_window_management` (via `Plasma::KWaylandClient`) | dock (`WindowTrackerModel`) |
| Wayland | flou d'arrière-plan KWin via `KWindowEffects::enableBlurBehind` | `GlassBlur` |
| D-Bus (fourni) | `org.aether.Shell` `/AetherShell` : `toggleLauncher()`, `toggleControlPanel()` | dock ; appelé par `kwinrc [ModifierOnlyShortcuts]` |
| D-Bus (fourni) | `org.freedesktop.Notifications` | dock (introspecté sur la session live) |
| D-Bus (consommé) | `org.kde.KWin` (scripts, ScreenShot2), `org.kde.KGlobalAccel` | dock, snap-layouts |
| Sous-processus | `QProcess` / `startDetached` : 36 références dans `SystemTrayBackend`, 7 dans `SystemInfoHelper`, 4 dans `StoreBackend`, 10 dans `AppLauncher`, 4 dans `DockController` | liste exacte des commandes : voir `docs/security/SECURITY_AUDIT.md` |
| Fichiers | `$XDG_CONFIG_HOME/aether/aetherrc` (écrit) ; `.desktop` de `XDG_DATA_DIRS` (lu) ; `/proc`, `/sys` (lecture système) ; `~/.config/aether/` | tous |

---

## 5. Build

| Élément | Constat |
| :--- | :--- |
| Générateur / standard | Ninja · C++20 (`CMAKE_CXX_EXTENSIONS OFF`) · CMake ≥ 3.28 |
| Type | `Release` dans l'arbre de l'utilisateur (`build/`), `-O3 -DNDEBUG` |
| Avertissements | Jeu strict fourni par `KDECompilerSettings` (ECM 6.32) : `-Wall -Wextra -pedantic -Wcast-align -Wformat-security -Wnon-virtual-dtor -Woverloaded-virtual -Wsuggest-override -Wvla -Werror=return-type -Werror=init-self -Werror=undef` + `-fno-exceptions` + `QT_NO_KEYWORDS`, `QT_NO_CAST_FROM_ASCII`, `QT_NO_FOREACH`, `QT_STRICT_ITERATORS`, `QT_USE_QSTRINGBUILDER` |
| Durées | configuration 3,38 s · build propre 28,58 s (sans ccache, 16 threads) · build sans changement 0,03 s |
| Chemin QML | **`AETHER_QML_IMPORT_DIR` = chemin absolu de l'arbre de build**, compilé dans chaque binaire (`engine.addImportPath`, en tête de liste) |
| Tests compilés deux fois | `tests/CMakeLists.txt` recompile 6 fichiers sources pour `tst_shell_controllers` au lieu de lier une cible commune |
| Lint | `all_qmllint` existe mais n'appartient pas à `all` ; résultat : 1 734 avertissements (1 386 accès non qualifiés, 218 import, 120 délégués sans `required property`), 0 erreur |
| Arbre de l'utilisateur | `build/` : Release, tests activés, compilateur = wrapper **ccache**, `CMAKE_INSTALL_PREFIX=/usr/local`, pas de `compile_commands.json` |
| Mesure de référence | faite dans `build-audit-baseline/` (ignoré) pour ne pas toucher `build/` |

---

## 6. Dépendances

| CMake | Paquet Fedora | Installé |
| :--- | :--- | :--- |
| `Qt6 … Core Gui Quick Qml DBus` ≥ 6.8 (+ `Network`, `Test`, `QuickTest`) | `qt6-qtbase-devel`, `qt6-qtdeclarative-devel` | 6.11.2 |
| `KF6 WindowSystem` | `kf6-kwindowsystem-devel` | 6.32.0 |
| `LayerShellQt` | `layer-shell-qt-devel` | 6.8.3 |
| `KWayland` (`Plasma::KWaylandClient`) | `kwayland-devel` | 6.8.3 |
| `ECM` (optionnel) | `extra-cmake-modules` | 6.32.0 |

Non utilisées par le code bien que listées « Requis » dans `docs/DEPENDENCIES.md` et installées par `scripts/install-development-dependencies.sh` : Kirigami, KConfig, KIO, KNotifications, KDBusAddons, KGlobalAccel, KIconThemes, `qt6-qtsvg-devel`, `sdbus-cpp`, `pipewire-devel`, `NetworkManager-libnm-devel`, `wayland-devel`, `kwin-devel`, `mock`. Dépendances d'exécution : `kwin_wayland`, `kglobalaccel`, portails xdg, NetworkManager, PipeWire/WirePlumber, BlueZ, UPower/logind, thème d'icônes, **polices** (voir §8).

---

## 7. Tests

| Test | Type | Cas | Durée | Couvre |
| :--- | :--- | :-: | ---: | :--- |
| `appstreamtest` | script ECM | — | 0,01 s | rien de réel (passe trivialement) |
| `tst_design_system` | Qt Quick Test | 5 | 0,15 s | modes de thème, synchronisation des réglages, mouvement réduit, instanciation des 4 contrôles, résolution d'exécutables |
| `tst_shell_controllers` | Qt Test | 6 | 0,11 s | persistance et bornage des réglages, logo du dock, résolution d'exécutables, filtrage du modèle d'applications, génération de scripts KWin, 3 parseurs de mises à jour |

**Non testé :** `SystemTrayBackend` (711 l., le fichier le plus sensible), `WindowTrackerModel`, `SystemInfoHelper`, tout le code de lancement des processus, toute l'interface QML. Aucun test d'intégration, D-Bus ou compositeur.

---

## 8. Documentation existante et écarts avec le code

| Document | Écart constaté |
| :--- | :--- |
| `ARCHITECTURE.md` | Décrit 4 daemons Rust (`org.aetherdesktop.*`) et des ponts `libraries/dbus` : **inexistants**. ADR-001 cite `aether-notifications` : **inexistant** (les notifications sont dans le dock). Cite `ext_background_effect_manager_v1` : le flou passe en réalité par `KWindowEffects`. |
| `docs/DESIGN_SYSTEM.md` | Opacité `bg.surface` annoncée 92 % (code : 52 %), `bg.elevated` 85 % (62 %) ; tokens `shadow.sm/lg` et composant `AetherMenu` **inexistants** ; `spacing.lg` 16 (code : 18) ; `radius.lg` 18 (16) ; « aucune couleur codée en dur » : faux (27 dans la logithèque) ; « navigation clavier complète » : faux. Polices annoncées avec repli : aucune liste de repli dans le code. |
| `docs/DEPENDENCIES.md` | Obsolète (29/11) : déclare « Manquants » des paquets installés (layer-shell-qt-devel, kwin-devel, kwayland-devel, pipewire-devel, …) et « Requis » des bibliothèques non utilisées ; déclare Clippy installé alors que `cargo clippy` échoue. |
| `docs/TESTING_STRATEGY.md` | Promet des catégories de journalisation `aether.<module>` : **aucune** dans le code ; « 0 avertissement qmllint » : 1 734. |
| `docs/ROADMAP.md` | M4 (Rust), M6 (fichiers, moniteur système), M9 (RPM) non réalisés ; M8 réalisée sur l'hôte alors que la feuille de route exige une validation en VM d'abord. |
| `CHANGELOG.md` | S'arrête à `0.1.0-m0` ; rien sur le shell, les applications, la session. |
| `README.md` | Fonctionnel et globalement exact ; ne mentionne pas que les binaires installés dépendent de l'arbre de build. |
| `AGENTS.md` (racine) | N'existait pas (ZCode lit `<dépôt>/AGENTS.md`, pas `.agents/rules/AGENTS.md`) — **créé** pendant cet audit. |
| Licence | **Aucun fichier `LICENSE`** dans le dépôt. |

Polices : les tokens désignent `Inter` et `JetBrains Mono`, **non installées** (`fc-match Inter` → Noto Sans). Les paquets `rsms-inter-fonts` et `jetbrains-mono-fonts` existent dans les dépôts Fedora 45.

---

## 9. Packaging et session

| Élément | État |
| :--- | :--- |
| `packaging/rpm/` | vide — aucun `.spec` |
| Déploiement réel | `scripts/install-aether-session.sh` (root) : `cmake --install --prefix /usr/local` + copie de 2 scripts, 1 cible systemd utilisateur, `aether.desktop` dans `/usr/share/wayland-sessions`, 5 thèmes de curseurs, 3 `.desktop` |
| **Défaut majeur** | Les binaires installés incorporent `/home/ghermetz/Projects/AetherDesktop/build/qml` (vérifié par `strings -e l`) et seuls `Aether.Components` et `Aether.DesignSystem` sont installés sous `/usr/local/lib64/qml` : **la session live charge le QML depuis l'arbre de build** ; hors de ce poste, les binaires ne trouvent pas leurs modules |
| Session | `startaether-wayland` **force** `LANG=fr_FR.UTF-8` et `XKB_DEFAULT_LAYOUT=fr` ; exporte `QML_IMPORT_PATH`, `LD_LIBRARY_PATH` (redondant avec le RUNPATH `/usr/local/lib64`) |
| Supervision | `aether-session-init` : redémarre le dock en cas de crash toutes les 0,5 s **sans back-off ni plafond** ; un `SIGTERM` sur le dock (code 143) **termine la session** |
| Désinstallation | ne retire ni `aether-session.target`, ni les 5 thèmes de curseurs, ni les `aether_*plugin.so` ; liste codée en dur, séparée de la liste d'installation |
| `restorecon` | joué récursivement sur **tout** `/usr/local/bin` et `/usr/local/lib64` |
| Écrans | géométrie calculée une seule fois à la création de la fenêtre ; zone exclusive du dock codée en dur (62 / 76) dans `main.cpp` alors que la hauteur est réglable de 40 à 84 |
| Clavier | dock et panel en `KeyboardInteractivityNone` : **jamais atteignables au clavier** |

---

## 10. Historique Git

| Commit | Heure | Contenu |
| :--- | :--- | :--- |
| `d6e2241` | 19:14:30 | Commit initial : 491 fichiers, 13 759 insertions (tout le projet) |
| `223a242` | 19:18:25 | docs : capture des curseurs, fonctionnalités, tags |
| `a627070` | 19:19:59 | docs : README |
| `3db8288` | 19:22:48 | docs : captures d'écran |

Dépôt distant : `https://github.com/ghermetz/AetherDesktop.git`. Aucune étiquette, une seule branche. **Il n'y a pas d'historique exploitable** (pas de zones de changement fréquentes, pas de retour arrière possible au-delà du commit initial).

---

## 11. Mesures de référence (baseline)

| Mesure | Valeur | Méthode |
| :--- | :--- | :--- |
| Build propre | 28,58 s / 262 étapes / 0 avertissement | `build-audit-baseline/`, sans ccache |
| `ctest` | 3/3, 0,28 s | `-platform offscreen` |
| `qmllint` (cible de build) | 1 734 avertissements | `ninja all_qmllint` |
| Linter amont QML | 523 trouvailles / 31 règles | `qt-qml-review` |
| Linter amont C++ | 36 trouvailles / 8 règles | `qt-cpp-review` |
| Dock — mémoire | PSS 184 Mo · RSS 301 Mo · 63 threads | `/proc/<pid>/smaps_rollup` |
| Dock — CPU au repos | 0,0–0,3 % | `top -b -n 4 -d 3` |
| Fond d'écran | PSS 44 Mo · RSS 135 Mo · 26 threads · 0,0 % | idem |
| `kwin_wayland` | 6,6–8,6 % CPU au repos, RSS 311 Mo | idem |
| Couleurs hors design system | 39 littéraux hexadécimaux (27 logithèque, 6 dock, 4 fond, 2 launcher) | `grep` |
| `Accessible.*` hors composants | 4 occurrences (dock uniquement) | `grep` |
| `qsTr()` | présent dans toutes les vues (81 paramètres, 38 panneau, 35 logithèque…) | `grep` |
| Contrastes (WCAG) | blanc sur accent sombre 3,68:1 ; sur accent survolé 2,54:1 ; succès 2,28:1 ; avertissement 2,15:1 | calculé depuis `ThemeColors.qml` |

---

## 12. Évaluation des risques initiale

| Risque | Sévérité | Vraisemblance | Commentaire |
| :--- | :-: | :-: | :--- |
| Binaires installés liés à l'arbre de build | **P1** (distribution) | certain | bloque tout packaging ; un `cmake --build build` modifie la session live au prochain lancement |
| Session live utilisée comme environnement de dev | P1 | moyen | toute construction dans `build/` ou tout `cmake --install` impacte l'utilisateur — règle d'isolement ajoutée (`AGENTS.md`) |
| Sécurité des sous-processus (arguments construits depuis des données système/utilisateur) | **À VÉRIFIER** (audit sécurité) | — | 36 références `QProcess` dans un seul fichier non testé |
| Boucle de crash de la session sans back-off | P2 | faible | écran sans shell en cas de dock cassé |
| Accessibilité : dock, panel et launcher inaccessibles au clavier | P2 | certain | conforme au code |
| Détail de dette | voir `TECHNICAL_DEBT.md` | — | — |

---

## 13. Ce que cet inventaire ne dit pas

- Les commandes externes exactes et leurs arguments (agents d'audit par module → `SECURITY_AUDIT.md`).
- Le comportement réel à l'écran (audit visuel en compositeur imbriqué → `docs/design/VISUAL_AUDIT.md`).
- Les temps de démarrage et les profils CPU/GPU (→ `docs/performance/PERFORMANCE_BASELINE.md`).

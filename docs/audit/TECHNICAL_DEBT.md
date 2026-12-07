# Dette technique — registre priorisé (P0 → P3)

**Date :** 2026-11-30 · **Commit :** `3db8288` · **Source :** lecture directe du code, cinq audits de module (quatre par agents, le dock par lecture ciblée), linters, mesures d'exécution.
Preuves détaillées et références ligne par ligne : `docs/aegis/work/2026-11-30-aether-professionalization/raw-module-audits.md`.

**Échelle** (définitions du brief) : **P0** sécurité critique ou perte de données · **P1** défaillance fonctionnelle ou problème de performance sévère · **P2** problème significatif de maintenabilité ou d'UX, performance modérée · **P3** cosmétique ou mineur.
**Statut** : *vérifié* = lu dans le code (et revérifié par le responsable pour tout ce qui est P1) ; *mesuré* = observé à l'exécution ; *soupçonné* = nécessite un test que cet audit n'a pas pu faire.

---

> **Statut après la passe de correction.**
> **30/11, 15 commits (`0b0c73f` — détail dans `REFACTORING_REPORT.md`) — corrigés :** T01, T03, T05, S1 (textes), S2, S3, S6, R11, F1, F2, F3, F4, X3 (imports), X10, X11 (partiel), U1, U5, U8, V9, V10.
> **04/12 (`0b56749`) — corrigés :** S5 (défaut mémoire du code arrivé après l'audit), F5 (`ARCHITECTURE.md` réécrit).
> **07/12 (`82adf9e`) — S2 achevé :** le dock relève les instances par `pgrep -a` (motif ancré) et les termine par leur identifiant de processus ; `pkill` n'est plus utilisé. Raison : un `pkill` par motif, lancé juste avant une nouvelle instance, la tue aussi (`docs/testing/TEST_RESULTS.md` §8.2).
> **Non traités :** T02 (verrouillage d'écran — nécessite une décision sur la session réelle), T04 et son complément du 04/12, T06, T07, T08, T09, S1 (info-bulles), R13, U11, les P1–P10, M1–M11, R1–R12 restants, la majorité des U/V, et F6, F8, F9 (documentation et licence).

## 1. Synthèse

| Priorité | Nombre | Thèmes |
| :-: | :-: | :--- |
| P0 | **0** | — |
| P1 | **9** | packaging, verrouillage d'écran, confirmation des actions de session, blocages du thread GUI, deux fonctions en échec silencieux, accessibilité clavier, mot de passe Wi-Fi |
| P2 | **62** | sécurité (texte riche, `pkill -f`), stabilité (délais, états d'erreur), performance (polling, écritures, instanciation, mémoire du dock), duplication, UX/visuel, intégration Fedora, documentation |
| P3 | **12 groupes** | style, i18n, valeurs magiques, code mort |

Il n'existe **aucun défaut P0** : aucune injection de commande (aucun shell, listes d'arguments partout, aucun secret en ligne de commande), aucun privilège excessif, aucun chemin de perte de données automatique.

---

## 2. P1 — à corriger en premier

| ID | Thème | Où | Constat | Statut |
| :-: | :--- | :--- | :--- | :--- |
| T01 | Packaging | tous les `main.cpp`, `CMakeLists.txt` | Les binaires installés incorporent le chemin absolu `<build>/qml` (`AETHER_QML_IMPORT_DIR`) ; 7 modules QML sur 9 ne sont jamais installés. La session live charge son QML depuis l'arbre de build ; ailleurs, les binaires ne démarrent pas. | vérifié (`strings`) |
| T02 | Sécurité | `AppLauncher.cpp:106-109` ; `aether-session-init` | **Aucun verrouillage d'écran.** « Verrouiller » ne lance que `loginctl lock-session` (signal sans abonné) ; `Meta+L` appartient à `ksmserver`, non démarré ; aucun économiseur lancé par la session. | vérifié statiquement |
| T03 | Perte de données | `ControlPanelWindow.qml:535-539` ; `SettingsWindow.qml:1349-1352` ; `LauncherWindow.qml:483-488` ; `StoreWindow.qml:369-372, 778-783, 809-814` | Déconnexion, redémarrage, extinction, désinstallation et « Tout mettre à jour » s'exécutent **en un clic, sans confirmation** ; `systemctl poweroff` ne demande pas de mot de passe à une session locale active. | vérifié |
| T04 | Stabilité | `SystemTrayBackend.cpp:633-658, 679` ; `SystemInfoHelper.cpp:67-69, 122, 153, 180, 189` ; `DockController.cpp:199-201` | Attentes bloquantes **sur le thread GUI** : `waitForFinished(1500)` ×3 et `execute()` sans délai dans le constructeur du backend commun (dock, panneau, Paramètres) ; `execute()` sans délai dans les setters d'écran ; `waitForFinished(300)` à chaque bascule du lanceur. Non observé sur ce poste (première image en 0,3 s) mais sans plafond. | vérifié / gel non reproduit ici |
| T05 | Fonctionnel | `SettingsWindow.qml:1468` | La recherche des Paramètres appelle `appModel.setSearchQuery()` : méthode inexistante (`DesktopAppModel` n'expose que `filterText`) → `TypeError`, aucun filtrage. | vérifié (lint + code) |
| T06 | Fonctionnel | `StoreBackend.cpp:259-286, 43-61` | La recherche **DNF ne renvoie jamais rien** (parseur inadapté à la sortie de dnf5) ; l'indicateur « occupé » peut rester bloqué (pas de `errorOccurred`, `pkexec` jamais sondé). | vérifié par traçage |
| T07 | Accessibilité | `LauncherWindow.qml:137-445` ; `SettingsWindow.qml:169-212` ; `StoreWindow.qml:261-272, 578-581, 669-672` ; `ControlPanelWindow.qml:142-333` ; dock, panel | Au clavier : le lanceur ne lançe que le premier résultat ; la barre latérale des Paramètres et trois onglets de la logithèque sont inaccessibles ; le dock et la barre ont `KeyboardInteractivityNone`. Aucune flèche, aucun `Accessible.*` hors des deux listes du dock. | vérifié |
| T08 | Fonctionnel | `SystemTrayBackend.cpp:185` | Aucun chemin de mot de passe Wi-Fi : `nmcli dev wifi connect <ssid>` sans PSK ; `nmcli` peut attendre sur stdin ; échec silencieux. | vérifié / stdin soupçonné |
| T09 | Stabilité | `launcher/main.cpp:38`, `snap-layouts/main.cpp` | Focus clavier à l'ouverture des surfaces layer-shell non prouvé (`requestActivate` sans effet probables) : taper juste après `Meta` peut ne rien faire. | **soupçonné** (test : taper après Meta ; `1` après Meta+Z) |

---

## 3. P2 — significatif

### 3.1 Sécurité

| ID | Où | Constat | Statut |
| :-: | :--- | :--- | :--- |
| S1 | `ControlPanelWindow.qml:490-965`, `SettingsWindow.qml:935-1520`, `StoreWindow.qml:461-917` | `Text` sans `textFormat` → `AutoText` (HTML, images distantes) pour notifications, titres média, SSID, noms Bluetooth, sorties de `dnf`/`flatpak` | absence vérifiée ; exploitabilité soupçonnée |
| S2 | `DockController.cpp:190-210` | Bascule lanceur/panneau par `pgrep -f` + `pkill -f "/<binaire>"` : **tue tout processus dont la ligne de commande contient la chaîne** | vérifié |
| S3 | `StoreBackend.cpp:376-377, 391-392` | Saisie brute dans `pkexec dnf copr enable -y <slug>` et `flatpak remote-add <nom> <url>` (auto-injection, demande polkit) | vérifié |
| S4 | `SystemTrayBackend.cpp:461, 468, 511-515` | `onUnityLauncherUpdate` exporté en D-Bus (badges falsifiables par tout client) ; `replacesId` non vérifié | vérifié |

### 3.2 Stabilité et fiabilité

| ID | Où | Constat |
| :-: | :--- | :--- |
| R1 | `SystemTrayBackend.cpp:76-127, 633-680` ; tous les `QProcess` du projet | Aucun délai, aucune garde « en cours », aucun contrôle de code de sortie, aucun `errorOccurred`, **aucune journalisation** (2 `qWarning` dans tout le projet) |
| R2 | `StoreBackend.cpp:105-154, 236-287` | Rafraîchissements concurrents sans identifiant de requête → doublons, résultats périmés |
| R3 | `SystemTrayBackend.cpp:439-462, 159` | Notifications : `registerService` ignoré ; écriture non atomique ; `m_nextNotifId = 1` à chaque lancement ; pas de `NotificationClosed`/`ActionInvoked` ; `actions`, `hints`, `expireTimeout` ignorés |
| R4 | `SystemInfoHelper.cpp:69, 122` ; `SettingsWindow.qml:659-662` | Changement d'écran sans chemin d'erreur ni délai de retour arrière ; débranchement → brouillon perdu sans avertissement |
| R5 | `WallpaperWindow.qml:14, 64-73` | Image absente → écran uni ; toute chaîne ne commençant pas par `/` devient une URL |
| R6 | `DesktopAppModel.cpp:103-110, 192-217` | Un fichier utilisateur `Hidden=true` ne masque pas l'entrée système ; `OnlyShowIn`/`NotShowIn`/`TryExec` ignorés |
| R7 | `SettingsWindow.qml:1512-1513`, `LauncherWindow.qml:237` | Applications épinglées : `Exec.split(" ")[0]` → arguments perdus |
| R8 | `SnapWindow.qml:70-96` / `SnapController.cpp:18-41` | Aperçu des dispositions **différent du résultat réel** (0,48/0,52 contre 0,5/0,5 ; ordre) |
| R9 | `ControlPanelWindow.qml:291` | « Comptes » ouvre « À propos » (indices de page en dur) ; `--page=99` → panneau vide |
| R10 | dock | Le dock ne rafraîchit jamais le volume ni Bluetooth ; `windowsUpdated` recalcule toute la liste à chaque changement de titre |
| R11 | `aether-session-init` | Boucle de redémarrage sans délai croissant ; `SIGTERM` sur le dock = fin de session |
| R12 | `SystemTrayBackend.cpp:88, 145` | Sortie `nmcli` découpée sur `:` sans gérer `\:` → mauvais SSID |

### 3.3 Performance (mesurée ou vérifiée)

| ID | Où | Constat | Statut |
| :-: | :--- | :--- | :--- |
| P1 | `DockWindow.qml:250-255` | 2 sous-processus `nmcli` toutes les 5 s **par écran**, sans s'abonner à NetworkManager | vérifié |
| P2 | `ControlPanelWindow.qml:688, 743, 1008` ; `SettingsWindow.qml:1256, 1308` | Un processus `wpctl` par pas de slider de volume | vérifié |
| P3 | `SettingsWindow.qml:283` ; `AetherSettings.cpp:148-153` | `aetherrc` réécrit à chaque changement de propriété (par pixel pour l'opacité) et `reload()` dans chaque autre processus | vérifié |
| P4 | `ControlPanelWindow.qml:281-991` ; `SettingsWindow.qml` (12 pages) | Toutes les pages instanciées au démarrage, sans `Loader` | vérifié |
| P5 | `DesktopAppModel.cpp:86-118` ; `ThemeIconProvider.h` | Balayage récursif des `.desktop` (la plupart des répertoires deux fois) et rastérisation des icônes sur le thread GUI avant la première image | vérifié |
| P6 | `WallpaperWindow.qml:64` | Pas de `sourceSize` : décodage à la taille native, une fois par écran | vérifié |
| P7 | lanceur | En veille, le lanceur redessine ≈ 5 images en 2 s : le **clignotement du curseur** du champ de recherche (500 ms), uniquement pendant qu'il est ouvert | mesuré (différence d'image : 1×18 px) |
| P8 | `StoreBackend.cpp:156-186` ; `SB.h:17-20` | Jusqu'à 3 sondages de système de fichiers par carte sur le thread GUI ; modèle entier remplacé à chaque changement | vérifié |
| P9 | `SystemTrayBackend.cpp:313-346` ; `DockController.cpp:269-292` | D-Bus bloquant : 5 allers-retours par lecteur MPRIS ; `QDBusInterface` construit par appel (introspection bloquante) | vérifié |
| P10 | dock | PSS d'un dock fraîchement démarré : **64 MiB** ; dock de la session après une heure d'utilisation : **197–202 MiB**, dont 160 MiB de tas ; la valeur fluctue (−5 MiB en 2 min) : **rétention après usage**, pas une fuite linéaire au repos | mesuré (cause à caractériser) |

### 3.4 Duplication et structure

| ID | Où | Constat |
| :-: | :--- | :--- |
| M1 | `ControlPanelWindow.qml` ↔ `SettingsWindow.qml` | Pages **réimplémentées deux fois** : Wi-Fi (543–622 / 868–987), Bluetooth (884–991 / 1103–1191), Son (624–748 / 1192–1317, délégués sortie/entrée répétés dans chaque fichier), Notifications (416–526 / 1359–1447), apparence, boutons de session, horloge |
| M2 | 6 × `main.cpp` | Plaque layer-shell (config + `show()`) ; boucle par écran ×2 ; analyse `--page=` ×2 |
| M3 | `AetherSettings.cpp` | Défauts en 3 endroits, bornes en 2 ; defaults du dock (libellés français, `aether-files` inexistant) dans la couche de tokens |
| M4 | `Theme.qml:13-29` | Quatre propriétés synchronisées par **trois** mécanismes ; le `Connections` détruit les liaisons |
| M5 | `tests/CMakeLists.txt:50-64` | Six sources recompilées pour un test au lieu d'une cible partagée |
| M6 | `libraries/components/SystemTrayBackend.cpp` (711 l.) | Intégration système (NM, BlueZ, PipeWire, MPRIS, démon D-Bus) rangée dans le module de composants d'interface ; `libraries/dbus` vide |
| M7 | `StoreWindow.qml` | 4 × bouton, 4 × carte, 3 × paire de textes ; `StoreBackend.cpp` : 12 lambdas identiques, parseurs copiés |
| M8 | `DesktopAppModel.cpp:155-244`, `AppLauncher.cpp:52-82`, `LauncherWindow.qml:237` | Analyse `.desktop` ×3 avec deux nettoyeurs d'`Exec` divergents |
| M9 | Fichiers de 900 à 1 570 lignes | `SettingsWindow.qml` 1 570 · `DockWindow.qml` 1 095 · `ControlPanelWindow.qml` 1 029 · `StoreWindow.qml` 932 |
| M10 | `shell/panel/` | `aether-panel` : binaire construit, installé, jamais lancé |
| M11 | `SettingsWindow.qml:54-69`, `ControlPanelWindow.qml:60-67` | Deux instances de `SystemTrayBackend` (une par processus) refont le même travail à chaque ouverture du panneau **et** de Paramètres |

### 3.5 UX et visuel (détail dans `docs/design/VISUAL_AUDIT.md`)

| ID | Constat |
| :-: | :--- |
| U1 | Icônes = emoji et glyphes Unicode dans le panneau de contrôle, dont un **glyphe manquant** (Bluetooth) |
| U2 | 6 curseurs, 1 case à cocher (semblable à un bouton radio), 15 popups, 12 info-bulles, 9 éléments de menu en style Basic de Qt |
| U3 | Polices d'identité non installées (`Inter`, `JetBrains Mono`) : tout est rendu en Noto Sans |
| U4 | Textes de 9–11 px (panneau, logithèque, dock) |
| U5 | Contraste insuffisant : blanc sur accent 3,68:1, au survol 2,54:1 (bouton Principal) |
| U6 | Champ de fond d'écran sans étiquette ni sélecteur ; thème Aether non propagé aux autres applications ni aux décorations |
| U7 | Fenêtre des Paramètres de hauteur fixe (à l'étroit à 150 %) ; aucune page défilante |
| U8 | Thème clair : tuiles du panneau invisibles, sélection d'onglet peu marquée |
| U9 | Lanceur : « Favoris & Épinglées » n'affiche jamais les applications épinglées |
| U10 | Barre de titre claire sur fenêtre sombre (décoration KWin hors thème) |

### 3.6 Intégration Fedora et documentation

| ID | Constat |
| :-: | :--- |
| F1 | Désinstallation incomplète (cible systemd, 5 thèmes de curseurs, greffons) ; liste codée en dur séparée de l'installation |
| F2 | `app_id` Wayland vide (aucun `setDesktopFileName`) → erreur du portail dans le journal |
| F3 | Locale et disposition clavier **imposées** par `startaether-wayland` ; `Qt.locale("fr_FR")` en dur à 4 endroits |
| F4 | Aucune icône d'application, aucun metainfo, aucun `.desktop` pour `aether-settings` et `aether-store` |
| F5 | `ARCHITECTURE.md` décrit 4 daemons Rust et `libraries/dbus` inexistants ; `aether-notifications` inexistant |
| F6 | `docs/DESIGN_SYSTEM.md` : opacités fausses, tokens d'ombre et `AetherMenu` inexistants, promesses non tenues |
| F7 | `docs/DEPENDENCIES.md` obsolète (paquets « manquants » installés, bibliothèques « requises » inutilisées, Clippy déclaré fonctionnel) ; `scripts/install-development-dependencies.sh` installe 14 paquets inutilisés |
| F8 | `docs/TESTING_STRATEGY.md` promet des catégories de journalisation et 0 avertissement `qmllint` (1 734 réels) ; `CHANGELOG.md` arrêté à `0.1.0-m0` |
| F9 | Aucun fichier `LICENSE` ; session installée sur l'hôte contrairement à la feuille de route M8 |

### 3.7 Qualité de code (mesures)

| ID | Mesure | Valeur de référence |
| :-: | :--- | :--- |
| Q1 | `ninja all_qmllint` | 1 734 avertissements : 1 386 accès non qualifiés, 218 import, 120 délégués sans `required property` |
| Q2 | Linter amont QML | 523 trouvailles / 31 règles : 40 `property var`, 60 `var`, 192 assignations après propriété attachée, 24 `clip: true`, 17 rectangles transparents, 5 assignations destructrices de liaison, 5 `Image` sans `sourceSize` |
| Q3 | Linter amont C++ | 36 trouvailles mineures / 8 règles |
| Q4 | Couleurs hors design system | 39 littéraux (19 sont des couleurs de marque du catalogue de la logithèque) |
| Q5 | Tests | 11 cas ; 0 sur `SystemTrayBackend`, `WindowTrackerModel`, `SystemInfoHelper`, toute l'interface |
| Q6 | Propriétés de contexte non typées | 5 (`initialReserveSpace`, `initialFullWidth`, `initialUseDistroLogo`, `initialPanelPage`, `initialSettingsPage`) |

---

### 3.8 Arrivé après l'audit (commit `62d6f0e`, revue du 2026-12-04)

Détail et preuves : `docs/audit/POST_AUDIT_REVIEW.md`.

| # | Où | Constat | Priorité | Statut |
| :--- | :--- | :--- | :--- | :--- |
| S5 | `SystemTrayBackend.cpp`, `pixmapPropToDataUrl()` | Tailles d'une icône `IconPixmap` prises telles quelles : `raw.size() >= w * h * 4` déborde en 32 bits. Une entrée déclarée 32 768 × 32 768 avec 4 octets était acceptée, un tampon de 0 octet alloué, et la boucle de conversion devait écrire 4 Gio au travers (établi par le calcul, puis reproduit le 05/12 : sur une icône forgée envoyée par un élément de notification, le dock de `62d6f0e` disparaît — capture vide 7 s après son lancement, fin observée par `SIGSEGV` — alors que le dock corrigé reste affiché et met une icône de repli ; `POST_AUDIT_REVIEW.md` §3) | P2 | **corrigé** (`0b56749`, `tst_components`) |
| S1 (suite) | `DockWindow.qml:647, 785, 880, 932` | Info-bulles du dock en `AutoText` (libellé d'application, titre de fenêtre, titre d'icône de notification, nom du réseau) : un titre commençant par `<img src=…>` charge une image. `ToolTip` n'a pas de `textFormat` dans Qt 6.11.2 ; le correctif propre est un composant `AetherToolTip` | P2 | ouvert |
| T04 (suite) | `SystemTrayBackend::refreshTrayItems()` | Un appel D-Bus **bloquant** (`Block`, 300 ms) par élément enregistré, sur le thread graphique, à chaque enregistrement ou désenregistrement ; tous les éléments sont redemandés et leurs images ré-encodées à chaque changement | P1 | ouvert |
| R3 (suite) | `startNotificationServer()` | Le résultat de `registerService("org.kde.StatusNotifierWatcher")` est ignoré : si le nom est pris, la zone de notification reste vide sans message | P2 | ouvert |
| R13 | `StatusNotifierWatcherObj::addOrRefreshItem()` | Liste des éléments enregistrés sans borne : tout processus de la session peut en ajouter, chacun déclenchant le rafraîchissement bloquant | P2 | ouvert |
| U11 | `DockWindow.qml:828-887` | Délégué de la zone de notification : fond blanc à 7 % et tailles (34, 26, 18, 4) codés en dur — invisible en thème clair, hors tokens ; `var` ; ni rôle `Accessible` ni focus clavier (T07) | P3 | ouvert |

## 4. P3 — mineur

| ID | Constat |
| :-: | :--- |
| X1 | Valeurs magiques et hors tokens : `radius: 8`, tailles de police 9/10/15/24/26, largeurs 235/190/62/82/38/58/52/46/140, `pill` rangé dans `spacing`, `cornerRadius: 16` en dur |
| X2 | Chaînes hors `qsTr` (panneau, lanceur, snap, paramètres) ; aucun catalogue `.ts`/`.qm` : les `qsTr` existants sont inactifs |
| X3 | Code mort : `SystemInfoHelper::setAudioVolume`, champ `section`, `has*` du backend store, colonne `version`, `import QtQuick.Window` ×3, `DockController::runningAppIds`, `SW:75-83`, `SW:474`, `anchors.margins` inerte |
| X4 | `std::function` sans `<functional>` ; `INT_MAX` sans `<climits>` ; enums sans type sous-jacent ; 23 `qBound`/`qMin` (style) |
| X5 | `Terminal=true` → `konsole -e` en dur alors que le terminal de la session est `foot` |
| X6 | Script KWin écrit dans `$XDG_RUNTIME_DIR`, jamais supprimé ; échec non remonté |
| X7 | Décoration des fenêtres et style Basic non pilotés par le thème |
| X8 | Zone système : sémantique de couleur implicite, icônes de 16 px, bande vide au centre de la barre, trait vertical à droite |
| X9 | `.section('.',0,0)` tronque `python3.12` ; tri des écrans par `x` seul |
| X10 | Étiquettes SELinux `user_home_t` sur les thèmes de curseurs installés ; `restorecon -R` sur des répertoires entiers |
| X11 | `XDG_DATA_DIRS` avec `/usr/local/share` en double ; `LD_LIBRARY_PATH` redondant avec le RUNPATH |
| X12 | Histoire Git : tout le code dans un commit initial ; aucune étiquette |

---

## 5. Dettes **non** confirmées par cet audit

- E2/T9 (focus clavier des surfaces layer-shell), B4 (attente `nmcli` sur stdin), B9 (poignée rappelée pendant le glisser), D6 (authentification Flatpak) : **soupçonnés**, à tester en session interactive.
- Gel au démarrage lié à T04 : **non reproduit** sur ce poste (première image en 0,14 à 0,36 s pour tous les composants) ; le risque vaut pour une machine lente ou un service bloqué.
- Fuite mémoire du dock : la croissance au repos n'est pas démontrée (voir `docs/performance/PERFORMANCE_BASELINE.md` pour l'expérience contrôlée).

---

## 6. Ordre de traitement proposé

1. **T01, T02, T03** — sécurité des données et du poste, indépendants, à faible risque de code.
2. **T05, T06, R7, R9** — défauts fonctionnels à correction ponctuelle, chacun avec un test.
3. **S1, S2, R1** — suppression du texte riche, remplacement de `pkill -f`, délais et journalisation.
4. **U1, U2, U4, U5** — gain visuel maximal pour un risque minimal (icônes symboliques, `AetherSlider`, tailles minimales, contraste de l'accent).
5. **P1, P3, P7** — polling, écritures, rendu continu.
6. **M1–M9** — refactorisation par étapes, après tout ce qui précède.

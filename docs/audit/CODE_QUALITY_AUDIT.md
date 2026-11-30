# Audit de qualité de code — Aether Desktop

**Date :** 2026-11-30 · **Commit :** `3db8288`. Mesures : lignes (`wc`), `ninja all_qmllint`, linters amont (`qt-qml-review`, `qt-cpp-review`), relevés manuels de duplication par lecture intégrale des cinq grands modules et des fondations.

---

## 1. Mesures de référence

| Indicateur | Valeur |
| :--- | :--- |
| Lignes écrites à la main | **10 786** — QML 6 266 · C++ 3 618 · en-têtes 902 (+ CMake 449, scripts 250, session 219, Python 411) |
| Fichiers de 900 lignes et plus | 4 (`SettingsWindow.qml` 1 570 · `DockWindow.qml` 1 095 · `ControlPanelWindow.qml` 1 029 · `StoreWindow.qml` 932) — **42 % du code** ; avec `SystemTrayBackend.cpp` (711), **49,5 %** |
| Avertissements du compilateur | 0 (jeu strict ECM) |
| `ninja all_qmllint` | **1 734** avertissements : 1 386 accès non qualifié · 218 import · 120 délégués sans `required property` · 10 autres — par fichier : Paramètres 534, Panneau 405, Logithèque 243, Dock 238, Lanceur 110, Galerie 100, Panel 31, Snap 26, Fond 12 |
| Linter amont QML | 523 trouvailles / 31 règles |
| Linter amont C++ | 36 trouvailles / 8 règles (toutes mineures) |
| Tests | 11 cas ; 251 lignes |
| Dépendances CMake | 5 (`Qt6`, `KF6WindowSystem`, `LayerShellQt`, `KWayland`, `ECM`) |

---

## 2. Lint QML — ce que disent les nombres

| Règle (linter amont) | Nb | Exemple | Portée |
| :--- | :-: | :--- | :--- |
| `ORD-1` propriété assignée après propriété attachée | 192 | `SettingsWindow.qml:138…` | style, bruit de relecture |
| `STY-3` notation pointée (`font.`, `anchors.`) au lieu de groupe | 54 | `SettingsWindow.qml:148` | style |
| `JS-1` `var` au lieu de `let`/`const` | 60 | `SettingsWindow.qml:77` | portée et remontée : risque réel faible, lisibilité |
| `ORD-1` `id` après une assignation | 39 | `SettingsWindow.qml:170` | style |
| `BND-1` `property var` non typé | 40 | `SettingsWindow.qml:171` | **empêche `qmlsc` de compiler et masque les types** |
| `PRF-3` `clip: true` | 24 | `SettingsWindow.qml:165` | coût de rendu si inutile (acceptable sur une `ListView`) |
| `PRF-1` `Rectangle` transparente | 17 | `DockWindow.qml:166` | un nœud de géométrie pour rien → `Item` |
| `STY-1` racine sans `id: root` | 19 | — | style |
| `STY-6` `id` égal au nom du type | 5 | `SnapWindow.qml:72` (`id: SnapController`) | masque le type |
| `IMP-1` `import QtQuick.Window` redondant | 3 | `SettingsWindow.qml:6` | inutilisé |
| `BND-2` assignation impérative détruisant une liaison | 5 | `DockWindow.qml:47, 66, 78, 87` ; `SettingsWindow.qml:329` | **à vérifier intention par intention** |
| `IMG-1` `Image` sans `sourceSize` | 5 | `WallpaperWindow.qml:64` | mémoire (P6) |
| `LAY-1` ancres et `Layout.*` sur le même item | 2 | `StoreWindow.qml:413`, `ControlPanelWindow.qml:207` | conflit de pose |
| `QL:layout-positioning` (qmllint) | 3 | `ControlPanelWindow.qml:210`, `Main.qml:199-200` | **comportement indéfini** selon Qt |
| `QL:missing-property` | 1 | `SettingsWindow.qml:1468` `setSearchQuery` | **défaut fonctionnel (T05)** |

Les 1 386 « accès non qualifiés » de qmllint viennent surtout des propriétés de contexte (5, non typées) et des identifiants de délégués ; la règle amont (« toujours référencer par `id` explicite ») est la correction de fond. Ce sont des dettes de **lisibilité et de sûreté**, pas des défauts visibles.

---

## 3. Duplication (relevé avec emplacements)

| # | Quoi | Copies | Lignes |
| :-: | :--- | :--- | :--- |
| 1 | Pages Wi-Fi, Bluetooth, Son, Notifications, apparence, boutons de session, horloge | Panneau ↔ Paramètres | CP:543-622/868-987 · 884-991/1103-1191 · 624-748/1192-1317 · 416-526/1359-1447 · 362-412/248-301 · 527-540/1349-1352 · 69-80/71-81 |
| 2 | Délégué « sortie audio » ≡ « entrée audio » | **dans chaque fichier** | CP:651-691 ≡ 706-746 ; SW:1228-1263 ≡ 1279-1314 |
| 3 | Configuration layer-shell + `show()` | 6 `main.cpp` | launcher:26-37 · panel:25-36 · snap:23-32 · workspace:37-49 · dock:51-73 · control-panel:35-48 |
| 4 | Boucle « une fenêtre par écran » | 2 | workspace/main.cpp:25-63 · dock/main.cpp:38-87 |
| 5 | Analyse `--page=` | 2 | control-center/main.cpp:13-18 · control-panel/main.cpp:15-20 |
| 6 | Défauts de `AetherSettings` | 3 | `AetherSettings.h:109-122` · `.cpp:79-91` · `.cpp:99-135` (bornes ×2 : `.cpp:123-129` et setters) |
| 7 | Synchronisation `Theme` ↔ `AetherSettings` | 3 mécanismes pour 4 propriétés | `Theme.qml:13-29` |
| 8 | Analyse de `.desktop` | 3 (+2 découpages au premier jeton) | `DesktopAppModel.cpp:155-244` · `AppLauncher.cpp:52-82` · `LauncherWindow.qml:237` · `SettingsWindow.qml:1513` |
| 9 | Tables d'applications par défaut | 3 | `LauncherWindow.qml:48-58, 113-118` · `AetherSettings.cpp:31-70` |
| 10 | Bouton « Ouvrir/OBTENIR » ; carte d'application | 4 + 4 | `StoreWindow.qml:350-360, 471-482, 612-623, 699-710` ; `444-484, 572-625, 667-712, 745-785` |
| 11 | Lambdas de `StoreBackend` (ajout/émission, installation, suppression, erreur) | 12 | `73-78/85-90/96-101`, `297-321`, `334-345`, `378-398` |
| 12 | Parseurs de mises à jour copiés « en ligne » | 2 | `StoreBackend.cpp:116-127, 139-150` vs `425-459` |
| 13 | Sources recompilées pour un test | 6 | `tests/CMakeLists.txt:50-64` |

**Ordre de priorité de déduplication** : 1 et 2 (même logique métier deux fois, dans deux processus) → 8 (surface d'injection) → 3, 4, 5 (mécanique, risque nul) → 6, 7 → 10–12. Les copies 3–5 sont les candidats idéaux pour une **première refactorisation sans risque**.

---

## 4. Code mort et code inutilisé (vérifié par `git grep`)

| Élément | Où | Preuve |
| :--- | :--- | :--- |
| `aether-panel` | `shell/panel/` | construit (`CMakeLists.txt:45`), installé, retiré par la désinstallation ; aucun lanceur, aucune référence hors documentation |
| `SystemInfoHelper::setAudioVolume` | `SystemInfoHelper.h:42`, `.cpp:217-225` | aucun appelant |
| Propriétés `has*` | `StoreBackend.h:21-23` | non lues |
| Colonne `version` de recherche | `StoreBackend.cpp:248-250` | jamais affichée |
| `StoreBackend.cpp:304-313` (installation Snap) | aucun chemin QML | inatteignable |
| `StoreWindow.qml:75-83`, `:474`, `:415-416` | repli de lettre jamais montré (le fournisseur rend toujours un pixmap) ; couleur toujours vraie ; marges sans ancre ni layout | |
| Champ `section` | `SettingsWindow.qml:85-96` | jamais lu |
| `DockController::runningAppIds` | `DockController.cpp:294-323` | aucun appelant QML |
| `import QtQuick.Window` | `SettingsWindow.qml:6`, `StoreWindow.qml:6`, `tests/gallery/Main.qml:5` | redondant avec `QtQuick` |
| `anchors.margins` inerte | `ControlPanelWindow.qml:210` | sans ancre |
| Rôle `security` | `SystemTrayBackend.cpp:154` | calculé, jamais affiché |
| Répertoires à `.gitkeep` seul | `libraries/dbus`, `shell/notifications`, `shell/dashboard`, `apps/files`, `apps/launcher`, `apps/system-monitor`, `services/*`, `packaging/rpm`, `design/{mockups,themes,wallpapers}` | |

**Aucune suppression n'a été effectuée pendant l'audit** : chaque suppression (notamment `aether-panel`) est une décision à faire avec l'utilisateur.

---

## 5. Dépendances

| Trouvée par CMake | Réellement liée | Paquet |
| :--- | :--- | :--- |
| `Qt6 Core Gui Quick Qml DBus` (+ `Network`, `Test`, `QuickTest`) | oui ; `Network` ne sert qu'à `QNetworkInterface` | `qt6-qtbase-devel`, `qt6-qtdeclarative-devel` |
| `KF6::WindowSystem` | oui (`KWindowEffects`) | `kf6-kwindowsystem-devel` |
| `LayerShellQt::Interface` | oui | `layer-shell-qt-devel` |
| `Plasma::KWaylandClient` (`find_package(KWayland)`) | oui (dock) | `kwayland-devel` |
| `ECM` | oui (réglages de compilation) | `extra-cmake-modules` |

Dépendances d'exécution implicites, **non déclarées** nulle part : `nmcli`, `wpctl`, `bluetoothctl`, `kscreen-doctor`, `dnf`, `flatpak`, `snap`, `pkexec`, `loginctl`, `systemctl`, `pgrep`/`pkill`, `konsole`, `foot`, `pcmanfm-qt`, `spectacle`, `plasma-systemmonitor`, `kglobalaccel`, portails xdg. Inversement, `scripts/install-development-dependencies.sh` installe 14 paquets que le build n'utilise pas (Kirigami, KConfig, KIO, KNotifications, KDBusAddons, KGlobalAccel, KIconThemes, qtsvg, sdbus-cpp, pipewire, libnm, wayland, kwin, weston) — voir `DEVELOPMENT_TOOLS.md` §9.

---

## 6. Qualité par langage

### C++ — points forts
Zéro avertissement sous un jeu strict ; `QML_ELEMENT` partout (aucun `setContextProperty` pour les objets) ; `QProcess` parentés à `this` et lambdas avec `this` comme contexte ; séparation « fonctions `static` pures » / exécution sur trois parseurs ; `override` systématique ; pas de `new`/`delete` nus hors `new QProcess(this)` et `new …Provider()` transférés au moteur.

### C++ — faiblesses
23 sites de sous-processus sans utilitaire commun (aucun délai, aucun contrôle de code de sortie, aucune journalisation) ; 6 attentes bloquantes sur le thread GUI ; D-Bus bloquant (`QDBusInterface` par appel, `property()`) ; logique système dans le module d'interface ; un seul fichier de 711 lignes pour cinq domaines.

### QML — points forts
`pragma ComponentBehavior: Bound` là où il faut ; `required property` dans les délégués des vues du lanceur et de la logithèque ; `qsTr()` partout dans les vues ; aucune couleur en dur dans Paramètres et le panneau ; composants partagés réellement utilisés (40 `AetherButton` dans Paramètres, 23 dans le panneau).

### QML — faiblesses
Quatre monofichiers ; `property var` (40) ; assignations impératives qui cassent des liaisons (5) ; trois mécanismes de synchronisation dans `Theme.qml` ; indices de page entiers partagés entre processus via la ligne de commande ; contrôles génériques non stylés ; aucune annotation d'accessibilité hors de deux listes du dock.

---

## 7. Complexité

Aucun outil de complexité cyclomatique n'a été exécuté (aucun installé ; les linters amont ne la mesurent pas). Les indicateurs retenus sont la **taille des fichiers**, la **duplication** et la **profondeur d'imbrication** : les pages de `SettingsWindow.qml` et `ControlPanelWindow.qml` atteignent 7 à 9 niveaux d'imbrication (fenêtre → colonne → carte → rangée → colonne → délégué → rangée → …), ce que la règle amont « extraire au-delà de 3 niveaux » qualifie de seuil de découpage.

---

## 8. Synthèse

Le code est **propre dans sa matière** (C++ sans avertissement, conventions respectées, composants partagés utilisés là où ils existent) et **lourd dans sa forme** (quatre fichiers géants, deux pages métier dupliquées entre processus, aucune bibliothèque d'intégration système). Le levier le plus rentable n'est pas de réécrire mais de **déplacer** : extraire les pages partagées, un utilitaire de sous-processus, un analyseur `.desktop`, un helper layer-shell. Le détail des actions réalisées est dans `REFACTORING_REPORT.md`.

# Audit de sécurité — Aether Desktop

**Date :** 2026-11-30 · **Commit :** `3db8288` · Lecteur : « auditeur sécurité Linux ».
**Méthode :** lecture de chaque site de création de processus, d'appel D-Bus, d'accès fichier et de rendu de texte ; relecture directe par le responsable de toutes les constatations P1 et P2 de sécurité ; inspection du journal de la session live et des étiquettes SELinux. Aucun test d'intrusion actif n'a été mené.

---

## 1. Verdict

| Question | Réponse | Preuve |
| :--- | :--- | :--- |
| Injection de commande ? | **Non.** Aucun `sh -c`/`bash -c` ; 100 % des sous-processus reçoivent une liste d'arguments | `git grep -nE '"(sh\|bash\|dash) -c"'` : 0 résultat ; lecture de `AppLauncher.cpp`, `SystemTrayBackend.cpp`, `StoreBackend.cpp`, `SystemInfoHelper.cpp`, `DockController.cpp`, `SnapController.cpp` |
| Secret sur une ligne de commande ? | **Non.** Aucun chemin ne transmet de phrase se passe ou de code PIN | il n'existe aucun mécanisme de saisie de secret (voir §4, T08) |
| Exécution de contenu distant ? | **Non.** Aucune requête HTTP dans le projet ; tout le réseau est le fait des outils appelés (`dnf`, `flatpak`, `snap`) | pas de `QNetworkAccessManager`, `XMLHttpRequest` ni `Image` `http(s)` ; `Qt6::Network` ne sert qu'à `QNetworkInterface` |
| Interface tournant en root ? | **Non.** | `pkexec` uniquement, depuis la logithèque |
| Isolation Wayland ? | **Oui** : surfaces layer-shell, portails xdg, aucune dépendance X11 (XWayland lancé par le compositeur pour les applications) | `startaether-wayland`, `main.cpp` |
| Refus SELinux ? | Aucun relevé ; tout tourne en `unconfined_t` | journal de session |
| Défaut P0 ? | **Aucun** | — |

Le projet part donc sur de bonnes bases. Les faiblesses réelles sont au nombre de six : un **verrouillage d'écran inexistant**, des **actions privilégiées sans confirmation**, du **texte non sûr affiché en riche**, un **`pkill -f` trop large**, une **saisie non validée vers `pkexec`** et **aucune traçabilité** (aucune journalisation des échecs).

---

## 2. Surface d'attaque : sous-processus

Tous les sites où Aether lance un programme. « Contrôlé » = argument provenant de l'utilisateur, du système ou du réseau.

| Programme | Où | Arguments contrôlés | Délai | Évaluation |
| :--- | :--- | :--- | :--- | :--- |
| `nmcli -t -f … dev` · `radio wifi` · `dev wifi list` · `radio wifi on\|off` | `SystemTrayBackend.cpp:114, 127, 160, 172` | aucun | **aucun** | sans risque ; échec silencieux |
| `nmcli dev wifi connect <ssid>` | `:185` | SSID (donnée radio, un seul argument) | **aucun** | pas d'injection (un seul argument, le SSID reste positionnel) ; **T08** : aucun mot de passe ; `nmcli` peut attendre sur stdin |
| `wpctl status` · `set-default\|set-volume\|set-mute <entier>` | `:212, 223, 235, 246` ; `ControlPanelWindow.qml:1008` | numérique | aucun | sans risque |
| `bluetoothctl show` · `devices [Connected]` | `:634, 644, 657` | aucun | 1 500 ms bloquant | pas de risque d'injection ; gel du thread GUI |
| `bluetoothctl power on\|off` | `:679` | aucun | **aucun** (bloquant) | gel possible |
| `bluetoothctl --timeout 5 scan on` · `connect\|disconnect <mac>` | `:698, 709` | adresse MAC (format du noyau) | auto-limité | sans risque |
| `kscreen-doctor -o` · `output.<nom>.primary` · `position.x,y` · `scale.f` | `SystemInfoHelper.cpp:67, 122, 153, 180, 189` | `QScreen::name()`, entiers, 4 valeurs d'échelle | 1 500 ms ou **aucun** | sans risque d'injection ; **gel du thread GUI** (T04) |
| `dnf check-update` · `repolist` · `search -q <texte>` | `StoreBackend.cpp:71, 195, 260` | **texte de recherche de l'utilisateur** | aucun | pas d'injection (un argument) ; résultats périmés (D4) |
| `flatpak list` · `remote-ls` · `remotes` · `search <texte>` | `:82, 112, 217, 248` | texte de recherche | aucun | idem |
| `flatpak install -y <id>` · `uninstall -y <id>` · `update -y` | `:295, 332, 354` | identifiant du catalogue ou de `flatpak` | aucun | **sans confirmation** (D6) ; installation **système** par défaut |
| `flatpak remote-add --if-not-exists <nom> <url>` | `:376` | **texte brut de l'utilisateur** | aucun | **S3** : non validé, tout schéma accepté |
| `snap list` · `refresh --list` | `:94, 135` | aucun | aucun | sans risque |
| `pkexec snap install\|remove <id>` · `pkexec dnf install -y <id>` | `:305, 315, 340` | identifiant | aucun | code mort ou inaccessible (D1) ; sans confirmation |
| **`pkexec dnf upgrade -y`** | `:362` | aucun | aucun | **mise à jour de tout le système en root**, déclenchée par un clic (D6) |
| **`pkexec dnf copr enable -y <slug>`** | `:391` | **texte brut de l'utilisateur** | aucun | **S3** : texte non validé vers une commande root |
| `loginctl lock-session` · `terminate-session $XDG_SESSION_ID` | `AppLauncher.cpp:100-108` | variable d'environnement | — | **T02** (pas de verrouillage) ; **T03** (déconnexion sans confirmation) |
| `systemctl suspend\|reboot\|poweroff` | `AppLauncher.cpp:111-124` ; `SettingsWindow.qml:1351-1352` | aucun | — | **T03** : sans confirmation, sans mot de passe pour une session locale |
| `pgrep -f /<binaire>` · `pkill -f /<binaire>` | `DockController.cpp:199-204` | nom constant | 300 ms bloquant | **S2** : tue tout processus dont la ligne de commande contient la chaîne |
| `qdbus-qt6 org.kde.Shutdown /Shutdown logout` | `AppLauncher.cpp:95` | aucun | — | jamais appelé sous Aether |
| `<Exec=.desktop>` + `codes de champs` | `AppLauncher.cpp:52-81`, `DesktopAppModel.cpp:226-244` | contenu d'un fichier `.desktop` (niveau de confiance : utilisateur) | — | aucune injection vers un autre programme ; analyse incomplète (E5, E12) |
| `aether-launcher`, `aether-control-panel`, `aether-snap-layouts` | `DockController.cpp:190-210` | chemin = répertoire de l'exécutable + nom constant | — | sans risque |

---

## 3. Interfaces D-Bus exposées

| Service · objet | Où | Méthodes exposées | Évaluation |
| :--- | :--- | :--- | :--- |
| `org.aether.Shell` · `/AetherShell` | `DockController.cpp:15-22` (`ExportScriptableSlots`) | `toggleLauncher()`, `toggleControlPanel()` | Sans risque : bascule d'interfaces. Résultat de `registerService` ignoré ; avec plusieurs écrans, l'objet appartient au contrôleur du premier écran (perte du raccourci `Meta` si cet écran disparaît : **soupçonné**) |
| `org.freedesktop.Notifications` | `SystemTrayBackend.cpp:459-462` (`ExportAllSlots`) | `Notify`, `CloseNotification`, `GetCapabilities`, **`onUnityLauncherUpdate`** | `ExportAllSlots` publie aussi les slots internes : **S4** `onUnityLauncherUpdate` permet à tout client de la session de falsifier les badges. Pas de suivi de l'émetteur (`replacesId` falsifiable), pas de `NotificationClosed`/`ActionInvoked`. |
| Portails xdg | `aether-session-init` | — | Correct : `xdg-desktop-portal` et le greffon KDE sont démarrés ; l'`app_id` vide empêche toute identification fiable (F2) |

Tout client de la session bus peut appeler ces méthodes : c'est le modèle habituel d'une session utilisateur, sans élévation de privilège possible.

---

## 4. Constats

| ID | Sév. | Catégorie | Constat | Statut | Correction |
| :-: | :-: | :--- | :--- | :--- | :--- |
| T02 | **P1** | Verrouillage | Aucun verrouillage d'écran : « Verrouiller » → `loginctl lock-session` (signal `Lock` sans abonné) ; `Meta+L` → composant `ksmserver` absent ; aucun économiseur lancé | vérifié | lancer un agent de verrouillage dans la session et appeler son API |
| T03 | **P1** | Confirmation | Déconnexion, redémarrage, extinction, désinstallation, mise à jour complète et `dnf upgrade` : **un clic, aucune confirmation** (6 endroits) | vérifié | dialogue de confirmation systématique |
| T04 | **P1** | Disponibilité | Attentes bloquantes sans plafond sur le thread GUI (`execute()` sans délai ×6, `waitForFinished` ×5) | vérifié | tout en asynchrone avec délai |
| S1 | P2 | Injection de texte riche | `Text` en `AutoText` pour des données externes (notifications, titres média, SSID, noms Bluetooth, sorties `dnf`/`flatpak`) : balisage HTML et **chargement d'images distantes** | absence vérifiée ; exploitabilité soupçonnée | `textFormat: Text.PlainText` |
| S2 | P2 | Arrêt de processus | `pkill -f "/aether-launcher"` et `"/aether-control-panel"` : motif trop large | vérifié | suivre le PID lancé, ou D-Bus |
| S3 | P2 | Commande root | `pkexec dnf copr enable -y <slug>` et `flatpak remote-add <nom> <url>` avec saisie brute | vérifié | validation (expression rationnelle, `https://`, `--`) |
| S4 | P3 | Surface D-Bus | `onUnityLauncherUpdate` publié par `ExportAllSlots` ; `replacesId` non vérifié | vérifié | `ExportScriptableSlots` + suivi de l'émetteur |
| S5 | P2 | Traçabilité | Aucune journalisation des échecs de sous-processus, de D-Bus ou de fichiers ; pas d'identifiant d'application dans le journal | vérifié | `QLoggingCategory("aether.<module>")` + `setDesktopFileName()` |
| S6 | P3 | Validation d'entrée | `Appearance/themeMode` non validé à la lecture ; `glassOpacity` borné à l'écriture mais pas à la lecture ; `--page=` non borné | vérifié | validation à la lecture |
| S7 | P3 | Fichiers | `notifications.json` écrit par troncature non atomique ; script KWin replacé dans `/tmp` si `XDG_RUNTIME_DIR` est absent | vérifié | `QSaveFile`, `loadScriptFromString` |
| S8 | P3 | Installations | Flatpak installé en **système** par défaut depuis la logithèque | vérifié (comportement d'authentification soupçonné) | `--user` par défaut |

---

## 5. Privilèges, fichiers, étiquettes

- Aether ne possède **aucun binaire setuid, aucune règle polkit, aucune politique D-Bus, aucun service système**.
- Fichiers écrits : `$XDG_CONFIG_HOME/aether/aetherrc`, `$XDG_CONFIG_HOME/aether/notifications.json` (tous deux via `QStandardPaths`, donc isolés en mode test), `$XDG_RUNTIME_DIR/aether-snap-layout.js`, `$XDG_RUNTIME_DIR/aether-reload-$UID`. Aucune écriture hors des répertoires utilisateur.
- Fichiers lus : `.desktop` de tous les répertoires XDG (dont `~/.local/share/applications` : niveau de confiance utilisateur), `/proc/*/comm`, `/etc/os-release`, `/proc` et `/sys` (informations système).
- SELinux : `Enforcing` ; composants en `unconfined_t` ; thèmes de curseurs installés avec le contexte `user_home_t` (X10).
- Étiquettes binaires attendues : `bin_t`, `lib_t`, `usr_t` — conformes.

---

## 6. Dépendances et chaîne d'approvisionnement

- Bibliothèques : uniquement des paquets système (Qt 6.11.2, KF6 6.32, KWin 6.8.3, layer-shell-qt, KWayland) ; aucun code tiers vendored dans les sources.
- Contenu tiers ajouté pendant cet audit : 8 skills de `TheQtCompanyRnD/agent-skills` (documentation et scripts Python de lint), revus ligne par ligne avant copie : aucun accès réseau, aucune écriture, sous-processus limités à `git`, `qtpaths`/`qmllint`, `clang-tidy`/`clazy` (voir `.agents/UPSTREAM_SKILLS.md`).
- Aucun écosystème de dépendances applicatif (pas de `Cargo.lock`, pas de `conan`, pas de sous-module).

---

## 7. Recommandations (ordre de priorité, aucune exécutée)

1. **Verrouillage d'écran** (T02) : condition de déploiement sur un vrai poste.
2. **Confirmation** de toute action de session, d'alimentation, d'installation ou de suppression (T03, D6).
3. `textFormat: Text.PlainText` sur tout `Text` recevant une donnée externe (S1) — une ligne par élément, sans effet visuel.
4. Remplacer `pkill -f` par le suivi du PID enfant ou un appel D-Bus (S2).
5. Valider les deux saisies de la page Dépôts (S3) ; `ExportScriptableSlots` à la place d'`ExportAllSlots` (S4).
6. Ajouter une catégorie de journalisation par module et journaliser tout échec (S5).
7. `QStandardPaths::writableLocation(GenericConfigLocation)` pour `notifications.json`, `QSaveFile` pour l'écriture (S7).

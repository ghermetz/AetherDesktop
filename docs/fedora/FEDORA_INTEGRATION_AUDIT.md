# Audit d'intégration Fedora — Aether Desktop

**Date :** 2026-11-30 · **Commit :** `3db8288` · **Hôte :** Fedora 45, SELinux `Enforcing`, `plasmalogin.service` activé et actif.
Chaque constat est vérifié par une commande (`desktop-file-validate`, `ls -Z`, `rpm -qf`, `strings`, `busctl`) ou par lecture d'un fichier. Aucune modification du système n'a été faite.

---

## 1. Résumé

| Domaine | État | Sévérité |
| :--- | :--- | :-: |
| Coexistence avec KDE Plasma | **Bonne** : chemins isolés dans `/usr/local`, aucun fichier Plasma modifié, configuration par défaut injectée par `XDG_CONFIG_DIRS` | — |
| Session Wayland sélectionnable | Fonctionnelle ; l'entrée cohabite avec `plasma.desktop` et `cosmic.desktop` | — |
| **Binaires installés dépendants de l'arbre de build** | Le chemin `<dépôt>/build/qml` est compilé dans chaque binaire ; les modules QML par exécutable ne sont pas installés | **P1** |
| Écrans de verrouillage | Aucun écran de veille démarré par la session ; « Verrouiller » n'appelle que `loginctl lock-session` | **P1** (sécurité) |
| Paquet RPM | Aucun `.spec`, `packaging/rpm/` vide, `mock` absent | P2 (feuille de route M9) |
| Désinstallation | Incomplète : cible systemd, thèmes de curseurs et greffons non retirés | P2 |
| Identification des fenêtres | `app_id` Wayland vide : aucun `setDesktopFileName` ; erreur du portail dans le journal | P2 |
| SELinux | Thèmes de curseurs installés avec le contexte `user_home_t` ; `restorecon -R` sur des répertoires entiers | P3 |
| Métadonnées | Pas de fichier metainfo, pas d'icônes d'application, pas de `Icon=` | P3 |
| Locale et clavier forcés | `LANG=fr_FR.UTF-8`, disposition `fr` imposés à tous les utilisateurs | P2 |

---

## 2. Coexistence avec Plasma (vérifiée)

- **Aucun fichier Plasma écrit** : les répertoires cibles sont `/usr/local/bin`, `/usr/local/lib64`, `/usr/local/lib/systemd/user`, `/usr/local/share/{aether,applications,icons}` et un seul fichier sous `/usr/share` : `wayland-sessions/aether.desktop`.
- **Aucun paquet propriétaire** pour ces fichiers (`rpm -qf` : « n'appartient à aucun paquet ») : ils sont hors de tout gestionnaire, donc sans mise à jour ni dépendance suivie.
- **Configuration par défaut sans écriture utilisateur** : `startaether-wayland` place `/usr/local/share/aether/xdg` en tête de `XDG_CONFIG_DIRS` ; KWin, KGlobalAccel et les portails lisent les fichiers par défaut d'Aether sans toucher `~/.config/kwinrc`, `kglobalshortcutsrc`, etc.
- **SELinux** : `Enforcing` ; tous les composants tournent non privilégiés (`unconfined_t`), sans règle polkit ni politique D-Bus propre.
- **Le gestionnaire de connexion n'est pas modifié** ; l'entrée de session s'appuie sur l'assistant de Plasma (`/usr/libexec/plasma-dbus-run-session-if-needed`).

---

## 3. Entrée de session et fichiers `.desktop`

| Fichier | `desktop-file-validate` | Constat |
| :--- | :--- | :--- |
| `aether.desktop` (session Wayland) | erreur sur la clé `DesktopNames` | **Faux positif** : la clé est utilisée telle quelle par `plasma.desktop` (`DesktopNames=KDE`) et `cosmic.desktop`. À conserver. |
| `aether-launcher.desktop`, `aether-control-panel.desktop`, `aether-snap-layouts.desktop` | OK | `NoDisplay=true` (servent aux raccourcis globaux de `kglobalshortcutsrc`). **Aucune clé `Icon`**, aucun `Comment`, aucune `Categories`. |

Constat complémentaire : les trois identifiants sont bien résolus sur le poste (`/usr/local/share/applications/…`), de même que `pcmanfm-qt`, `foot`, `org.kde.spectacle` et `org.kde.plasma-systemmonitor` référencés par les raccourcis.

**`app_id` vide.** Aucun `main.cpp` n'appelle `QGuiApplication::setDesktopFileName()`. Le journal de la session live ne contient qu'un message du dock depuis la connexion : `Failed to register with host portal … Could not register app ID: App info not found for ''`. Conséquences : les portails ne peuvent identifier l'application, et KWin ne peut associer les fenêtres à leur fichier `.desktop` (icône dans les sélecteurs de fenêtres, règles de fenêtre). Correction : `app.setDesktopFileName(QStringLiteral("aether-dock"))` dans chaque point d'entrée — et créer les `.desktop` manquants pour `aether-settings` (référencé par les applications épinglées par défaut sous le nom `aether-settings.desktop`) et `aether-store`.

---

## 4. Installation (flux `/usr/local`)

`scripts/install-aether-session.sh` (root) effectue `cmake --install build --prefix /usr/local` puis copie scripts, cible systemd, entrée de session, configuration par défaut, curseurs et `.desktop`.

### 4.1 Défaut majeur : les binaires installés dépendent de l'arbre de build

- Chaque `main.cpp` fait `engine.addImportPath(QStringLiteral(AETHER_QML_IMPORT_DIR))` avec `AETHER_QML_IMPORT_DIR="${CMAKE_BINARY_DIR}/qml"` : **chemin absolu compilé**.
- Vérifié : `strings -e l /usr/local/bin/aether-dock` contient `/home/ghermetz/Projects/AetherDesktop/build/qml`.
- Seuls `Aether.Components` et `Aether.DesignSystem` sont installés sous `/usr/local/lib64/qml/Aether` (ils ont une règle `install(DIRECTORY …)`) ; les modules propres à chaque exécutable (`Aether.Dock`, `Aether.Launcher`, `Aether.ControlPanel`, `Aether.SnapLayouts`, `Aether.Wallpaper`, `Aether.SettingsApp`, `Aether.Store`) **ne sont jamais installés**.
- Conséquences : (1) sur ce poste, la session live charge son QML depuis `build/qml` — tout `cmake --build build` modifie le bureau au prochain lancement ; (2) sur toute autre machine, ou depuis un RPM (chemin de buildroot compilé), les binaires ne trouvent pas leurs modules.

### 4.2 Étiquettes SELinux et portée de `restorecon`

| Chemin installé | Contexte | Attendu |
| :--- | :--- | :--- |
| `/usr/local/bin/aether-dock`, `aether-session-init` | `bin_t` | `bin_t` ✓ |
| `/usr/local/lib64/libaether_components.so`, `/usr/local/lib64/qml` | `lib_t` | ✓ |
| `/usr/local/lib/systemd/user/aether-session.target` | `lib_t` | ✓ |
| `/usr/share/wayland-sessions/aether.desktop`, `/usr/local/share/aether`, `/usr/local/share/applications` | `usr_t` | ✓ |
| `/usr/local/share/icons/Aether-*/…` (5 thèmes de curseurs) | **`user_home_t`** | `usr_t` |

Les thèmes sont copiés avec `cp -a` depuis le domicile ; le `restorecon -Rv` du script ne couvre que `/usr/local/bin`, `/usr/local/lib64` et l'entrée de session. Par ailleurs ce `restorecon -R` s'applique à **tout** le contenu de ces deux répertoires, pas seulement aux fichiers Aether.

### 4.3 Jeu de fichiers installé

8 binaires (dont `aether-panel`, que rien ne lance) · 2 bibliothèques + 2 copies de greffons directement dans `/usr/local/lib64` (`aether_design_systemplugin.so`, `aether_componentsplugin.so`, redondantes avec celles de `qml/Aether/*/`) · 2 modules QML sur 9 · 2 scripts de session · 1 cible systemd utilisateur · 1 entrée de session · 5 thèmes de curseurs · 3 `.desktop` · 5 fichiers de configuration par défaut.

**Installé ≠ source :** sur le poste, seul `aether-dock` date du 30/11 (19:09) ; les sept autres binaires datent du 29/11 (19:05 à 21:12), alors que le commit initial est du 30/11 19:14. La version installée ne correspond pas à l'état du dépôt pour sept binaires sur huit.

---

## 5. Désinstallation et mise à niveau

- `scripts/uninstall-aether-session.sh` utilise une **liste codée en dur**, distincte de la liste d'installation. Il **ne retire pas** : `/usr/local/lib/systemd/user/aether-session.target`, `/usr/local/share/icons/Aether-{Glass,Aurora,Minimal,Crystal,DarkGlass}`, `/usr/local/lib64/aether_*plugin.so`. Il ne recharge pas systemd (`daemon-reload`) et ne reconstruit pas le cache d'icônes (`gtk-update-icon-cache`).
- **Aucune notion de version** : `project(… VERSION 0.1.0)` n'est affichée nulle part, `CHANGELOG.md` s'arrête à `0.1.0-m0`, aucune base de migration pour `aetherrc`. Une mise à niveau consiste à réinstaller par-dessus.
- `cmake --install` produit `build/install_manifest.txt` : la désinstallation pourrait en être dérivée au lieu d'une liste manuelle.

---

## 6. systemd, D-Bus, Wayland

| Élément | Constat |
| :--- | :--- |
| `aether-session.target` | `Wants=graphical-session.target`, `Before=graphical-session.target`, unité statique ; **aucune unité par composant** : ni `Restart=on-failure`, ni journalisation par unité, ni durées de vie — contrairement à ce que promet la feuille de route M8. La supervision est une boucle `bash` (redémarrage toutes les 0,5 s sans délai croissant). |
| Journalisation | Les messages Qt des composants vont dans le journal (Qt écrit dans journald dès que stderr n'est pas un terminal) sans identifiant d'application exploitable (`_COMM=aether-dock` seulement). |
| Activation D-Bus | Aucun fichier `.service`. `org.aether.Shell` est enregistré à l'exécution par le dock ; `org.freedesktop.Notifications` également (le dock **est** le démon de notifications). |
| Portails | `aether-session-init` démarre `xdg-desktop-portal.service` et `plasma-xdg-desktop-portal-kde.service` ; tous les greffons de portail sont actifs dans la session (KDE, GTK, GNOME, COSMIC, kwallet). |
| Agent polkit, trousseau | `/usr/libexec/polkit-kde-authentication-agent-1` et `kwalletd6` sont lancés par le script de session. |
| **Écran de verrouillage** | Le script de session ne démarre **aucun** écran de veille ni démon de verrouillage. Le raccourci `Meta+L` appartient au composant `[ksmserver]` de `kglobalshortcutsrc`, or `ksmserver` n'est pas lancé par la session : aucune action n'est associée. Le bouton « Verrouiller » du panneau n'appelle que `loginctl lock-session`, qui ne fait qu'émettre un signal `Lock` — sans abonné. **La session ne se verrouille pas.** |
| Wayland | Six surfaces layer-shell avec portées nommées (`aether-dock`, `aether-launcher`, `aether-control-panel`, `aether-snap-layouts`, `aether-wallpaper`, `aether-panel`) ; `XCURSOR_THEME=Aether-Glass` ; zone exclusive du dock codée en dur (62/76) dans `main.cpp`. |
| Environnement de session | `XDG_DATA_DIRS` contient `/usr/local/share` **deux fois** (préfixé par le script alors que Flatpak et Snap l'ajoutent déjà) ; `LD_LIBRARY_PATH=/usr/local/lib64` redondant avec le RUNPATH absolu des binaires. |

---

## 7. Icônes, types MIME, métadonnées

- **Icônes** : un seul actif, `aether-logo.svg`, présent **deux fois avec deux contenus différents** (`design/icons/` et `shell/dock/`). Aucune icône d'application installée dans la hiérarchie des tailles, aucun thème d'icônes Aether.
- **Types MIME** : rien déclaré.
- **AppStream** : aucun fichier metainfo ; le test `appstreamtest` de la suite passe trivialement (0,01 s) faute de fichier à vérifier.
- **Polices** : les tokens désignent `Inter` et `JetBrains Mono`, non installées ; les paquets existent (`rsms-inter-fonts` 4.1, `jetbrains-mono-fonts` 2.304).

---

## 8. Packaging RPM

Rien n'existe : `packaging/rpm/` est vide, aucun `.spec`, `mock` n'est pas installé. Avant d'écrire un `.spec`, quatre prérequis : corriger le chemin QML compilé (§4.1), séparer les fichiers par paquet (`aether-libs`, `aether-shell`, `aether-apps`, `aether-session`, `aether-cursors`), ajouter les dépendances d'exécution (`kwin`, `plasma-workspace` pour `kglobalaccel` et les portails, `network-manager-applet`, `wireplumber`, `bluez`, `kscreen`, `polkit`), et prévoir les fichiers sous `%{_datadir}` plutôt que `/usr/local`.

---

## 9. Recommandations (par priorité, aucune exécutée)

1. **P1 — Rendre les binaires autonomes** : résoudre le chemin d'importation QML relativement à l'exécutable (ou incorporer les modules via les ressources de `qt_add_qml_module`) et installer les neuf modules.
2. **P1 — Fournir un verrouillage réel** : démarrer un écran de verrouillage dans la session et appeler son API depuis « Verrouiller » et `Meta+L`.
3. **P2 — `setDesktopFileName()`** dans les huit points d'entrée + `.desktop` et icônes pour `aether-settings` et `aether-store`.
4. **P2 — Ne pas forcer la locale** : reprendre celle du gestionnaire de connexion (`LANG`, disposition clavier).
5. **P2 — Parité install/désinstallation** : désinstallation pilotée par `install_manifest.txt`, `daemon-reload`, retrait des curseurs et des greffons.
6. **P3 — `restorecon` ciblé** sur les fichiers installés, y compris `/usr/local/share/icons` ; contexte `usr_t` pour les curseurs.
7. **P3 — Unités systemd par composant** avec `Restart=on-failure` et back-off, à la place de la boucle `bash`.

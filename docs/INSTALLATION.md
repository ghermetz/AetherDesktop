# Installer Aether Desktop — guide par distribution

**Date :** 2026-12-05 · **Arbre vérifié :** `e587733` de la branche `audit/professionalization` (`d3d35ab` n'ajoute qu'un commentaire)
**Objet :** compiler, tester et installer la session Aether Desktop sur les distributions Linux courantes.

> **À lire d'abord : le §1.** Il dit, distribution par distribution, ce qui a été vérifié, comment, et ce qui ne l'a pas été. Hors de Fedora, Aether a été compilé, testé et lancé dans des conteneurs et sur un compositeur de test — jamais sur une machine réelle, depuis un écran de connexion.

---

## 1. État par distribution

| Distribution | Où | Compilation | Tests unitaires | Shell lancé | Session entière |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Fedora 45** (avec KDE) | machine réelle | 0 avertissement | 4/4 | oui | **oui** : démarrée depuis Plasma Login Manager, rechargée à chaud, a survécu à un redémarrage le 5 décembre |
| **Ubuntu 26.04.1 LTS** | conteneur, puis compositeur de test | 0 avertissement | 3/3 | oui : fond d'écran, dock et lanceur démarrent et dessinent | **non testée** |
| **Arch Linux** (état du 5 décembre 2026) | idem | 0 avertissement | 3/3 | oui | **non testée** |
| **openSUSE Tumbleweed** (idem) | idem | 0 avertissement | 3/3 | oui | **non testée** |
| **Debian 13** « trixie » | conteneur | **échoue** (§6) | 1/3 | — | — |
| Toute autre distribution | — | non testée | — | — | — |

**Lecture des colonnes.**

- *Où — conteneur* : image officielle de la distribution, sous Podman ; paquets installés par son propre gestionnaire ; arbre `e587733` exporté par `git archive`.
- *Shell lancé* : après installation dans un préfixe temporaire, `aether-wallpaper`, `aether-dock --exclusive` et `aether-launcher` sont restés en exécution 11 secondes et ont rendu des images, sans erreur de chargement de module. Les binaires et leurs bibliothèques (Qt, KDE Frameworks, LayerShellQt) sont ceux de la distribution ; le compositeur est celui de la machine de test (KWin 6.8.3, sortie virtuelle, bus de session privé). Le conteneur n'a pas de GPU : le rendu y est logiciel (7 images du dock en 11 secondes).
- *Tests unitaires* : `ctest`. 4 sur la machine Fedora, 3 ailleurs : le quatrième, `appstreamtest`, n'est créé que là où AppStream est installé.
- *Session entière* : démarrage depuis l'écran de connexion, portails, agents, verrouillage, suspension, écrans multiples, GPU réel.

**Ce que ces vérifications ne disent pas.** Hors de Fedora, rien n'établit qu'une session Aether démarre depuis SDDM, GDM ou LightDM, ni ce qu'elle donne sur un GPU réel, avec plusieurs écrans, après une suspension, ou avec Flatpak, Snap et Waydroid. Le §12 en fait la liste.

---

## 2. Ce qu'il faut

Aether n'embarque ni compositeur ni serveur d'affichage : la session s'appuie sur ceux de la distribution et s'installe dans `/usr/local`.

### 2.1 Pour compiler

| Composant | Rôle | Contrainte | Versions éprouvées |
| :--- | :--- | :--- | :--- |
| CMake, Ninja, GCC | outils | CMake ≥ 3.28, C++20 | CMake 3.31 à 4.5 ; GCC 15.2 et 16.2 |
| Qt 6 : Core, Gui, Quick, Qml, DBus, Svg, ShaderTools, Wayland, Tools | toute l'interface | Qt ≥ 6.8 | 6.10.2, 6.11.2, 6.12.1 |
| extra-cmake-modules (ECM) | règles d'installation et de compilation de KDE | ≥ 6.0 | 6.24.0 à 6.32.0 |
| KDE Frameworks 6 : KWindowSystem (en-têtes) | fenêtres, flou | ≥ 6.0 | 6.24.0 à 6.32.0 |
| KWin : en-têtes de développement ; KWayland (en-têtes) | compilation | — | KWin 6.6.7 à 6.8.3 |
| LayerShellQt (en-têtes) | surfaces du shell : dock, lanceur, panneau, fond d'écran, dispositions | **doit fournir `LayerShellQt::Window::setScreen`** | 6.6.4 et 6.8.3 conviennent ; 6.3.4 (Debian 13) est trop ancien |
| libwayland, wayland-protocols, libxkbcommon | en-têtes et protocoles | — | — |

Les bornes basses sont celles que déclare `CMakeLists.txt` ; elles ne suffisent pas : Debian 13 les satisfait toutes et échoue sur LayerShellQt.

### 2.2 Pour faire tourner la session

| Composant | Programme appelé | Rôle |
| :--- | :--- | :--- |
| KWin | `kwin_wayland` | compositeur de la session |
| Xwayland | `Xwayland` | applications X11 |
| D-Bus | `dbus-run-session`, `dbus-update-activation-environment` | bus de session (créé par le script quand la session n'en fournit pas) |
| systemd | `systemctl --user`, `loginctl` | cible de session, verrouillage, arrêt |
| Portails XDG | `xdg-desktop-portal` et ses greffons KDE et GTK | Flatpak, ouverture de fichiers, capture d'écran |
| NetworkManager | `nmcli` | réseau (panneau latéral, zone système) |
| PipeWire et WirePlumber | `wpctl` | son |
| BlueZ | `bluetoothctl` | Bluetooth |
| libkscreen | `kscreen-doctor` | page Écrans des Paramètres |
| KDE Wallet | `kwalletd6` | secrets des applications |
| Agent polkit de KDE | `polkit-kde-authentication-agent-1` | demandes de mot de passe |
| polkit | `pkexec` | logithèque |
| Thèmes d'icônes et de curseurs Breeze | — | icônes des applications, curseur de la session |
| Applications par défaut | `konsole` (ou `foot`), `kwrite` (ou `kate`), `spectacle`, `pcmanfm-qt` (ou `dolphin`), `firefox` | raccourcis et lanceur |
| Flatpak, snapd | `flatpak`, `snap` | logithèque |

Le shell vérifie la présence de `nmcli`, `wpctl`, `bluetoothctl` et `kscreen-doctor` avant de les appeler, et le script de session celle de chaque programme qu'il démarre : absent, il est passé. Cet aspect a été lu dans le code, pas éprouvé composant par composant. Sans thème d'icônes, les vignettes du lanceur restent vides (observé dans un conteneur).

---

## 3. Étapes communes

```bash
git clone https://github.com/ghermetz/AetherDesktop.git
cd AetherDesktop

# 1. Dépendances : la commande de votre distribution est au §4 (Fedora), §5 (Ubuntu),
#    §6 (Debian), §7 (Arch Linux) ou §8 (openSUSE).

# 2. Compilation
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build

# 3. Tests : tous doivent passer avant d'installer
ctest --test-dir build --output-on-failure

# 4. Installation (mot de passe administrateur)
sudo ./scripts/install-aether-session.sh
```

Avec un autre répertoire de compilation que `build` : `sudo AETHER_BUILD_DIR=/chemin/vers/build ./scripts/install-aether-session.sh`.

**Ce que l'installation écrit.** Dans `/usr/local` : les huit exécutables `aether-*`, `startaether-wayland`, `aether-session-init`, les deux bibliothèques et leurs dix modules QML (dans `lib64` ou `lib`, suivant la distribution), `lib/systemd/user/aether-session.target`, `share/aether/xdg/` (réglages par défaut de KWin), les cinq thèmes de curseurs `share/icons/Aether-*` et les entrées `share/applications/aether-*.desktop`. Hors de `/usr/local`, un seul fichier : `/usr/share/wayland-sessions/aether.desktop`.

**Ce qu'elle ne touche jamais.** Aucun fichier d'un bureau existant, aucun gestionnaire de connexion, aucune configuration dans `/etc`, rien dans `/usr/lib`. Sous Fedora avec SELinux, seuls ses propres fichiers sont ré-étiquetés.

**Démarrer.** Déconnectez-vous et choisissez *Aether Desktop (Wayland)* sur l'écran de connexion. Vérifié avec Plasma Login Manager sous Fedora 45 ; SDDM, GDM et LightDM lisent le même répertoire, mais cela n'a pas été essayé. Depuis une console texte, sans gestionnaire de connexion : `startaether-wayland` (prévu par le script, non essayé sur une machine réelle).

---

## 4. Fedora

Le plus simple est le script du dépôt, qui installe la compilation, l'exécution et des applications par défaut :

```bash
./scripts/install-development-dependencies.sh --dry-run   # liste sans rien installer
./scripts/install-development-dependencies.sh              # installe par dnf
```

Il installe plus que nécessaire (outils de packaging RPM, Weston, en-têtes KF6 que le code n'utilise pas). La liste ci-dessous est l'équivalent de ce qui a suffi sur les autres distributions ; ses 37 noms existent dans les dépôts activés d'une Fedora 45, mais la compilation avec cette seule liste n'a pas été faite :

```bash
sudo dnf install cmake ninja-build gcc-c++ \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtshadertools-devel qt6-qtsvg-devel \
  qt6-qtwayland qt6-qtwayland-devel qt6-qttools \
  extra-cmake-modules kf6-kwindowsystem-devel kwin kwin-devel kwayland-devel \
  layer-shell-qt layer-shell-qt-devel wayland-devel wayland-protocols-devel libxkbcommon-devel \
  xorg-x11-server-Xwayland dbus-daemon NetworkManager wireplumber bluez libkscreen polkit-kde \
  breeze-icon-theme breeze-cursor-theme konsole kwrite spectacle pcmanfm-qt flatpak \
  xdg-desktop-portal xdg-desktop-portal-kde xdg-desktop-portal-gtk
```

L'agent polkit est `/usr/libexec/kf6/polkit-kde-authentication-agent-1`. Versions de la machine de test : Qt 6.11.2, ECM 6.32.0, KWin 6.8.3, LayerShellQt 6.8.3, GCC 16.2.1, CMake 4.3.0.

---

## 5. Ubuntu

```bash
sudo apt update
sudo apt install --no-install-recommends \
  cmake ninja-build g++ pkg-config \
  qt6-base-dev qt6-declarative-dev qt6-shadertools-dev qt6-svg-dev qt6-wayland qt6-wayland-dev \
  qt6-tools-dev qt6-tools-dev-tools extra-cmake-modules libkf6windowsystem-dev \
  kwin-wayland kwin-dev kwayland-dev liblayershellqtinterface-dev \
  libwayland-dev wayland-protocols libxkbcommon-dev \
  xwayland dbus-daemon network-manager wireplumber bluez libkscreen-bin kwallet6 polkit-kde-agent-1

# Portails, thèmes, applications par défaut, logithèque
sudo apt install xdg-desktop-portal xdg-desktop-portal-kde xdg-desktop-portal-gtk pkexec polkitd \
  breeze-icon-theme breeze-cursor-theme konsole kwrite kde-spectacle pcmanfm-qt flatpak foot
```

| Programme | Paquet | État le 5 décembre 2026 |
| :--- | :--- | :--- |
| `kwin_wayland` | `kwin-wayland` | installé, présent |
| `Xwayland` | `xwayland` | installé, présent |
| `dbus-run-session`, `dbus-update-activation-environment` | `dbus-daemon` | installé, présents |
| `nmcli` · `wpctl` · `bluetoothctl` | `network-manager` · `wireplumber` · `bluez` | installés, présents |
| `kscreen-doctor` · `kwalletd6` | `libkscreen-bin` · `kwallet6` | installés, présents |
| Agent polkit | `polkit-kde-agent-1` | installé : `/usr/lib/x86_64-linux-gnu/libexec/polkit-kde-authentication-agent-1`, trouvé par le script de session |
| Portails, thèmes, applications, `snapd` | noms de la seconde commande, et `snapd` | noms trouvés dans les dépôts, paquets non installés |

Versions : Qt 6.10.2, ECM 6.24.0, KWin 6.6.7, LayerShellQt 6.6.4, GCC 15.2.0, CMake 4.2.3. Les bibliothèques s'installent dans `/usr/local/lib`.

---

## 6. Debian

**Debian 13 ne compile pas en l'état.** Ses dépôts fournissent LayerShellQt 6.3.4, qui n'a pas `LayerShellQt::Window::setScreen`, utilisé par le dock et le fond d'écran :

```
/src/shell/dock/DockController.cpp:158:22: error: 'class LayerShellQt::Window' has no member named 'setScreen'; did you mean 'setScope'?
/src/shell/dock/DockController.cpp:262:23: error: ...
/src/shell/workspace/main.cpp:52:26: error: ...
```

`trixie-backports` ne propose, au 5 décembre 2026, ni `liblayershellqtinterface-dev` ni `kwin-dev`. Les paquets ont les mêmes noms que sous Ubuntu (§5) et s'installent ; la configuration CMake passe ; la compilation s'arrête sur ces trois erreurs. Rien n'a été essayé avec Debian testing ou unstable, ni avec une LayerShellQt compilée à la main.

---

## 7. Arch Linux

```bash
sudo pacman -S --needed gcc cmake ninja pkgconf \
  qt6-base qt6-declarative qt6-shadertools qt6-svg qt6-wayland qt6-tools \
  extra-cmake-modules kwindowsystem kwin kwayland layer-shell-qt \
  xorg-xwayland dbus networkmanager wireplumber bluez bluez-utils kwallet kscreen polkit-kde-agent

sudo pacman -S --needed xdg-desktop-portal xdg-desktop-portal-kde xdg-desktop-portal-gtk polkit \
  breeze-icons breeze-cursors konsole kate spectacle pcmanfm-qt flatpak foot
```

| Programme | Paquet | État le 5 décembre 2026 |
| :--- | :--- | :--- |
| `kwin_wayland` | `kwin` | installé, présent (`/usr/sbin`) |
| `Xwayland` | `xorg-xwayland` | installé, présent |
| `dbus-run-session`, `dbus-update-activation-environment` | `dbus` | installé, présents |
| `nmcli` · `wpctl` · `bluetoothctl` | `networkmanager` · `wireplumber` · `bluez-utils` | installés, présents |
| `kscreen-doctor` · `kwalletd6` | `kscreen` · `kwallet` | installés, présents |
| Agent polkit | `polkit-kde-agent` | installé : `/usr/lib/polkit-kde-authentication-agent-1`, trouvé par le script de session |
| Portails, thèmes, applications | noms de la seconde commande | noms trouvés dans les dépôts, paquets non installés |
| `snapd` | — | pas dans les dépôts officiels |

`kwrite` est fourni par `kate`. La configuration affiche `Could NOT find Python3` : sans conséquence observée, la compilation et les tests passent sans Python.

Versions : Qt 6.12.1, ECM 6.32.0, KWin 6.8.3, LayerShellQt 6.8.3, GCC 16.2.1, CMake 4.5.1. Les bibliothèques s'installent dans `/usr/local/lib`.

---

## 8. openSUSE Tumbleweed

```bash
sudo zypper install cmake ninja gcc-c++ pkg-config kf6-extra-cmake-modules \
  qt6-base-devel qt6-declarative-devel qt6-shadertools-devel qt6-svg-devel qt6-wayland-devel \
  kf6-kwindowsystem-devel kwin6-devel kwayland6-devel libxkbcommon-devel layer-shell-qt6-devel \
  kwin6 xwayland dbus-1 dbus-1-daemon NetworkManager wireplumber bluez kwalletd6 kscreen6 polkit-kde-agent-6

sudo zypper install xdg-desktop-portal xdg-desktop-portal-kde6 xdg-desktop-portal-gtk \
  breeze6-cursors kf6-breeze-icons konsole kwrite spectacle pcmanfm-qt flatpak foot
```

| Programme | Paquet | État le 5 décembre 2026 |
| :--- | :--- | :--- |
| `kwin_wayland` | `kwin6` | installé, présent. **Pas dans `kwin6-devel`** |
| `Xwayland` | `xwayland` | installé, présent |
| `dbus-run-session` · `dbus-update-activation-environment` | `dbus-1-daemon` · `dbus-1` | installés, présents. `dbus-1` seul ne suffit pas |
| `nmcli` · `wpctl` · `bluetoothctl` | `NetworkManager` · `wireplumber` · `bluez` | installés, présents |
| `kscreen-doctor` · `kwalletd6` | `kscreen6` · `kwalletd6` | installés, présents |
| Agent polkit | `polkit-kde-agent-6` | installé : `/usr/libexec/polkit-kde-authentication-agent-1`, trouvé par le script de session |
| Portails, thèmes, applications | noms de la seconde commande | noms trouvés dans les dépôts, paquets non installés |
| `snapd` | — | pas dans les dépôts officiels |

Versions : Qt 6.12.1, ECM 6.32.0, KWin 6.8.3, LayerShellQt 6.8.3, GCC 16.2.1, CMake 4.5.1. Les bibliothèques s'installent dans `/usr/local/lib64`.

---

## 9. Autres distributions

La procédure du §3 vaut partout ; seules les commandes d'installation des dépendances changent. Retrouvez dans votre gestionnaire de paquets les composants du §2, en gardant deux points en tête :

- **LayerShellQt doit fournir `setScreen`** (§2.1) : c'est le seul échec rencontré (Debian 13), et CMake ne le détecte pas — l'erreur n'apparaît qu'à la compilation.
- Debian et Ubuntu chargent les greffons QML sous le nom `lib<nom>.so`. Le projet crée ce second nom à la compilation, pour toutes les distributions : rien à faire.

Le script d'installation et celui de désinstallation reconnaissent `lib64`, `lib` et `lib/<architecture>`, et le script de session cherche l'agent polkit aux quatre emplacements connus (Fedora, Arch Linux, Debian et Ubuntu, openSUSE). Aucune distribution hors des quatre du §1 n'a été essayée.

---

## 10. Mettre à jour, revenir en arrière, désinstaller

**Sauvegarder l'installation en cours** (à faire avant une mise à jour ; remplacez `lib64` par `lib` sur Arch Linux, Ubuntu et Debian) :

```bash
sudo tar -czf ~/aether-desktop-avant-update.tar.gz \
  /usr/local/bin/aether-* /usr/local/bin/startaether-wayland /usr/local/bin/aether-session-init \
  /usr/local/lib64/libaether_* /usr/local/lib64/qml/Aether \
  /usr/local/lib/systemd/user/aether-session.target /usr/local/share/aether \
  /usr/local/share/applications/aether-*.desktop /usr/local/share/icons/Aether-* \
  /usr/share/wayland-sessions/aether.desktop
```

**Mettre à jour** :

```bash
git pull
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
ctest --test-dir build --output-on-failure
sudo ./scripts/install-aether-session.sh
./scripts/reload-aether-shell.sh      # dans une session Aether : le shell redémarre sans déconnexion
```

**Revenir à la version sauvegardée** : `sudo tar -xzf ~/aether-desktop-avant-update.tar.gz -C /`, puis `./scripts/reload-aether-shell.sh` ou une reconnexion. Les fichiers apparus avec la version plus récente restent en place, inutilisés.

**Désinstaller** :

```bash
sudo ./scripts/uninstall-aether-session.sh
```

La désinstallation retire tout ce que l'installation a écrit (§3). Le bureau qui était présent avant reste sélectionnable sur l'écran de connexion, puisqu'il n'a jamais été modifié.

---

## 11. Dépannage

| Symptôme | Cause et conduite |
| :--- | :--- |
| `ctest` signale un échec | N'installez pas. Sur une machine sans Dolphin, Konsole, Kate ni Spectacle, vérifiez que vous avez l'arbre `e587733` ou une version ultérieure : les tests plus anciens exigeaient ces applications. |
| `'class LayerShellQt::Window' has no member named 'setScreen'` | LayerShellQt trop ancien (§6). |
| `module "Aether.DesignSystem" is not installed`, ou greffon introuvable, en lançant un binaire hors de `/usr/local/bin` | Les exécutables cherchent leurs modules à côté d'eux. Laissez-les dans `/usr/local/bin`, ou lancez la session par `startaether-wayland`. |
| Écran noir ou retour à l'écran de connexion après avoir choisi Aether | Passez sur une console texte (Ctrl+Alt+F3), connectez-vous, lancez `sudo ./scripts/uninstall-aether-session.sh`, puis retrouvez votre bureau habituel à l'écran de connexion. Les messages du script de session et du dock vont sur la sortie d'erreur de la session, que le gestionnaire de connexion enregistre ; l'emplacement dépend de lui et n'a pas été relevé ici. |
| Vignettes vides dans le lanceur ou le dock | Pas de thème d'icônes : installez `breeze-icon-theme` (Ubuntu, Debian, Fedora), `breeze-icons` (Arch), `kf6-breeze-icons` (openSUSE). |
| Pas de réseau, de son ni de Bluetooth dans le shell | Le programme correspondant manque (`nmcli`, `wpctl`, `bluetoothctl`) : voir §2.2 et la table de votre distribution. |
| Pas de fenêtre de mot de passe pour une action privilégiée | L'agent polkit n'est pas installé, ou pas à un emplacement connu (§4 à §8 donnent l'emplacement vérifié par distribution). |

---

## 12. Ce qui n'a pas été vérifié

- **Hors de Fedora, aucune session entière** : pas de démarrage depuis SDDM, GDM ou LightDM, pas de GPU réel, pas d'écran de verrouillage, de suspension, de multi-écran, de HiDPI, ni de Flatpak, Snap ou Waydroid dans la session.
- **Fedora avec un autre bureau que KDE, ou Fedora minimale** : la machine de test a Plasma installé. Le démarrage depuis une console texte (`startaether-wayland`) n'a pas été essayé non plus.
- **La logithèque hors Fedora** : ses sources RPM appellent `dnf` et les dépôts de Fedora. Son comportement sur les autres distributions n'a pas été regardé.
- **Debian testing et unstable**, une LayerShellQt compilée à la main.
- **Les paquets marqués « noms trouvés »** (portails, thèmes, applications par défaut) : leur existence est vérifiée, leur installation avec ces listes non.
- **La compilation avec la liste minimale de Fedora** (§4) : la machine de test utilisait le script complet.
- **Toute distribution non citée au §1.**

Les mesures complètes, la méthode et les incidents de mesure sont dans `docs/testing/TEST_RESULTS.md` (§6) et `docs/audit/POST_AUDIT_REVIEW.md` (§8, §9).

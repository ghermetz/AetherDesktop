# Aether Desktop

**Aether Desktop** est un environnement de bureau Linux moderne, modulaire et accéléré GPU, conçu pour **Fedora Linux** (cible : Fedora 45, Wayland, KWin 6.8+, Qt 6.11, KDE Frameworks 6).

Il réunit une esthétique **Glassmorphism** translucide et les meilleures idées d'ergonomie desktop — la barre des tâches intelligente et l'App Store façon **macOS**, le tiroir latéral à rail vertical façon **Deepin**, les widgets calendrier/média façon **Budgie Raven** et un centre de paramètres complet façon **GNOME** — tout en s'appuyant directement sur les API natives Linux (**Wayland LayerShell**, **D-Bus**, **PipeWire**, **NetworkManager**, **BlueZ**, **KScreen**).

`fedora` · `wayland` · `qt6` · `qml` · `kwin` · `desktop-environment` · `linux-desktop` · `kde-frameworks` · `glassmorphism`

---

## Aperçu visuel

### Curseurs translucides Aether (`Aether-Glass`, `Aether-Aurora`, `Aether-Minimal`, `Aether-Crystal`, `Aether-DarkGlass`)
![Aperçu des curseurs Aether](docs/screenshots/cursors-preview.png)

---

## Composants de l'environnement

### 1. Shell Wayland (`shell/`)
- **Barre des tâches & Dock (`aether-dock`)** :
  - Deux modes configurables en direct : **Barre complète** ou **Dock pilule flottant**, positionnable en bas ou en haut de l'écran, avec hauteur, marges et arrondis personnalisables.
  - **Épinglage universel** d'applications natives (`.desktop` / RPM), **Flatpak** (`flatpak run ...`), **Snap** ou AppImage, avec réorganisation, lancement de nouvelle instance par clic molette et badges de notifications (`com.canonical.Unity.LauncherEntry` + `org.freedesktop.Notifications`).
  - **Aperçus miniatures en direct au survol** (`org.kde.KWin.ScreenShot2`) affichés au-dessus de chaque icône correspondante, avec support multi-écrans complet, sélection directe de la fenêtre et fermeture individuelle.
  - **Zone système vectorielle HiDPI** : icônes symboliques dynamiques colorisées selon le thème pour le Réseau (Filaire / Wi-Fi / Hors ligne), Bluetooth, Volume PipeWire (contrôle à la molette + clic droit muet), Alimentation/Session, Cloche de notifications synchronisée et Horloge.
- **Menu Démarrer (`aether-launcher`)** :
  - Recherche instantanée dès la frappe, liste complète des applications installées (`DesktopAppModel`), tuiles favorites, épinglage/désépinglage par étoile ou menu contextuel clic droit, et fermeture automatique dès qu'on clique à l'extérieur.
- **Panneau latéral rapide (`aether-control-panel`)** :
  - Tiroir en verre dépoli inspiré de **Deepin Control Center** et **Budgie Raven** avec rail d'icônes vertical :
    - **Navigation** rapide (`3×4`), **Calendrier mensuel & Lecteur média MPRIS** (`org.mpris.MediaPlayer2.*`), **Personnalisation**, **Réseau & Wi-Fi** (`nmcli`), **Bluetooth** (`bluetoothctl`), **Son — Sorties & Entrées** (`wpctl` / PipeWire avec volume et sélection par défaut par périphérique), et **Notifications & Session** (*Ne pas déranger*, historique, verrouillage/déconnexion).
- **Dispositions multi-fenêtres (`aether-snap-layouts`)** :
  - Grille interactive permettant d'organiser rapidement les fenêtres en 2, 3 ou 4 zones.
- **Fond d'écran (`aether-wallpaper`)** :
  - Arrière-plan Wayland (`LayerBackground`) avec thème Aurore dynamique ou image personnalisée.

### 2. Applications système (`apps/`)
- **Paramètres Aether (`aether-settings`)** :
  - Fenêtre complète inspirée de **GNOME Paramètres** avec recherche dans la barre latérale et **12 sous-menus** : *Wi-Fi & Réseau*, *Bluetooth*, *Apparence & Verre*, *Barre & Dock*, *Son*, *Écrans & Fenêtres* (avec **zone de glisser-déposer 2D aimantée** et case à cocher *Écran principal* via `kscreen-doctor`), *Alimentation & Session*, *Notifications*, *Clavier & Raccourcis*, *Applications*, *Date, Heure & Région* et *À propos*.
- **Logithèque (`aether-store`)** :
  - Interface inspirée du **Mac App Store** avec bannière éditoriale, catégories (*Découvrir*, *Créer*, *Travailler*, *Jouer*, *Internet & Social*, *Installées*, *Mises à jour*, *Dépôts*), fiches détaillées, et détection unifiée des applications déjà installées (**RPM / `.desktop`**, **Flatpak**, **Snap**).

### 3. Design System, Bibliothèques & Thèmes (`libraries/`, `assets/`)
- **`libraries/design-system`** : tokens visuels (`Theme`), modes Sombre / Clair / Contraste élevé, transparence réglable et persistance temps réel multi-processus (`AetherSettings` via `QSettings` + `QFileSystemWatcher`).
- **`libraries/components`** : composants QML réutilisables (`AetherGlassSurface`, `AetherCard`, `AetherButton`, `AetherSwitch`, `AetherTextField`, `AetherDialog`) et backends C++20 (`AppLauncher`, `DesktopAppModel`, `SystemTrayBackend`, `GlassBlur`, `ThemeIconProvider`).
- **`assets/cursors`** : générateur Python (`generate_aether_glass_cursors.py`) produisant **5 gammes complètes de curseurs Xcursor** (`24 px`, `32 px`, `48 px` + curseurs animés) dont `Aether-Glass` avec reflet de verre liquide.

---

## Raccourcis clavier principaux

| Raccourci | Action |
| :--- | :--- |
| `Super` / `Alt+F1` | Ouvrir / fermer le Menu Démarrer (`org.aether.Shell`) |
| `Super+I` | Ouvrir le Panneau latéral rapide |
| `Super+Z` | Ouvrir les Dispositions multi-fenêtres |
| `Super+E` | Gestionnaire de fichiers |
| `Ctrl+Alt+T` / `Super+T` | Terminal (`konsole`) |
| `Super+L` | Verrouiller la session |
| `Super+Maj+S` / `Impr.` | Capture d'écran (`spectacle`) |

---

## Compilation, Tests & Installation (Fedora)

### 1. Vérifier les dépendances & compiler
```bash
./scripts/install-development-dependencies.sh --dry-run
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### 2. Installer la session Wayland sélectionnable (sans toucher à KDE Plasma)
L'installation déploie uniquement dans `/usr/local/` et ajoute l'entrée *Aether Desktop (Wayland)* dans `/usr/share/wayland-sessions/aether.desktop` :
```bash
sudo ./scripts/install-aether-session.sh
```
Pour recharger à chaud le shell dans une session Aether active après modification :
```bash
./scripts/reload-aether-shell.sh
```
Pour désinstaller proprement :
```bash
sudo ./scripts/uninstall-aether-session.sh
```

---

## Documentation technique
- [Audit Fedora](docs/AUDIT_FEDORA.md)
- [Matrice des Dépendances](docs/DEPENDENCIES.md)
- [Architecture](ARCHITECTURE.md)
- [Design System](docs/DESIGN_SYSTEM.md)
- [Stratégie de Tests](docs/TESTING_STRATEGY.md)
- [Feuille de Route (Roadmap)](docs/ROADMAP.md)
- [Guide de Contribution](CONTRIBUTING.md)

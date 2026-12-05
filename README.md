# Aether Desktop

**Aether Desktop** est un environnement de bureau Linux moderne, modulaire et accéléré GPU, conçu pour **Fedora Linux** (cible : Fedora 45, Wayland, KWin 6.8+, Qt 6.11, KDE Frameworks 6).

Il réunit une esthétique **Glassmorphism** translucide et le meilleur de chaque grand environnement de bureau — l'ergonomie du **Mac App Store** et du dock **macOS**, le tiroir de contrôle à rail vertical façon **Deepin**, les widgets calendrier/média façon **Budgie Raven**, la configuration multi-écrans et système complète façon **GNOME** — tout en s'appuyant directement sur les API natives Linux (**Wayland LayerShell**, **D-Bus**, **PipeWire**, **NetworkManager**, **BlueZ**, **KScreen**).

`fedora` · `wayland` · `qt6` · `qml` · `kwin` · `desktop-environment` · `linux-desktop` · `kde-frameworks` · `glassmorphism`

---

## Ce qui différencie Aether Desktop

| Fonctionnalité | Aether Desktop | Bureaux traditionnels |
| :--- | :--- | :--- |
| **Barre des tâches / Dock hybride** | Bascule en 1 clic entre **barre complète** et **dock pilule flottant** (haut ou bas, hauteur & marges réglables en direct) | Fixe ou nécessite des extensions tierces |
| **Aperçus multi-fenêtres en direct** | Capture Wayland asynchrone (`KWin.ScreenShot2`) centrée au-dessus de chaque icône sur **tous les écrans**, sans bloquer le clic | Souvent limité à l'écran principal ou sans miniature |
| **Panneau latéral unifié (Deepin + Budgie)** | Rail d'icônes ouvrant directement **Wi-Fi**, **Bluetooth**, **Son PipeWire (entrées/sorties)**, **Calendrier**, **Média MPRIS** et **Notifications** | Réglages dispersés entre plusieurs applets |
| **Épinglage universel** | Support natif des paquets **RPM / `.desktop`**, **Flatpak**, **Snap** et **Waydroid**, avec badges de notifications temps réel | Souvent incomplet pour les Flatpak |
| **Curseurs Glassmorphism natifs** | **5 gammes complètes Xcursor** (`24/32/48 px` + curseurs animés) dont `Aether-Glass` à reflet de verre liquide | Thèmes tiers à installer manuellement |
| **Session isolée sans risque** | S'installe uniquement dans `/usr/local/` en parallèle de KDE Plasma, avec **rechargement à chaud** sans fermer la session | Remplace ou modifie la configuration existante |

---

## Galerie complète

*Captures des versions des 4 et 5 décembre 2026, faites dans un compositeur isolé (thèmes sombre et clair). Les icônes de la zone de notification et la liste d'applications du lanceur sont des éléments d'exemple.*

### 1. Bureau & Barre des tâches / Dock (`aether-dock`)
Barre des tâches translucide avec icônes applicatives natives, indicateur de fenêtre active, zone de notification des applications, zone système symbolique HiDPI (Réseau, Bluetooth, Volume PipeWire, Alimentation, Notifications, Horloge) et bascule instantanée vers le mode **Dock pilule flottant**.

![Bureau et barre des tâches Aether](docs/screenshots/desktop-taskbar.png)
![Thème clair](docs/screenshots/desktop-taskbar-light.png)

![Zone de notification et zone système](docs/screenshots/dock-detail.png)
*À gauche de la zone système : la zone de notification (protocole `StatusNotifierItem`).*

### 2. Menu Démarrer (`aether-launcher`)
Recherche instantanée dès la frappe, filtrage **Toutes / Waydroid**, grille des favoris épinglés, accès rapides latéraux et épinglage par étoile ou clic droit.

![Menu Démarrer Aether](docs/screenshots/launcher.png)
![Menu Démarrer — thème clair](docs/screenshots/launcher-light.png)

### 3. Panneau latéral rapide (`aether-control-panel`)
Inspiré de **Deepin** et **Budgie Raven** : rail vertical gauche pour accéder directement à *Navigation*, *Calendrier & Média MPRIS*, *Personnalisation*, *Réseau & Wi-Fi*, *Bluetooth*, *Son (Sorties & Entrées PipeWire)* et *Notifications & Session*.

![Panneau latéral Aether](docs/screenshots/control-panel.png)
![Panneau latéral Aether — thème clair](docs/screenshots/control-panel-light.png)

### 4. Paramètres complets & Disposition 2D des écrans (`aether-settings`)
Interface façon **GNOME Paramètres** à 12 sous-menus avec barre de recherche et **glisser-déposer 2D aimanté** pour placer vos écrans avec précision et choisir l'écran principal.

![Paramètres Aether — Écrans 2D](docs/screenshots/settings-displays.png)
![Paramètres Aether — Apparence, thème clair](docs/screenshots/settings-appearance-light.png)

### 5. Logithèque façon Mac App Store (`aether-store`)
Bannière éditoriale, catégories (*Découvrir*, *Créer*, *Travailler*, *Jouer*, *Internet & Social*), fiches détaillées et détection unifiée **RPM + Flatpak + Snap**.

![App Store Aether](docs/screenshots/store.png)
![App Store Aether — thème clair](docs/screenshots/store-light.png)

### 6. Curseurs translucides (`Aether-Glass`, `Aether-Aurora`, `Aether-Minimal`, `Aether-Crystal`, `Aether-DarkGlass`)
5 gammes complètes générées en `24 px`, `32 px` et `48 px` avec curseurs animés et reflet de verre liquide.

![Aperçu des curseurs Aether](docs/screenshots/cursors-preview.png)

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

## Compilation, Tests & Installation

Aether Desktop peut être installé **directement sur une installation Fedora fraîche / minimale**, sans qu'aucun autre environnement de bureau (KDE Plasma, GNOME, etc.) ne soit installé au préalable. Les étapes ci-dessous valent pour Fedora ; pour Ubuntu, Arch Linux, openSUSE et les autres distributions, suivez le **[guide d'installation par distribution](docs/INSTALLATION.md)**, qui indique aussi ce qui a été vérifié et ce qui ne l'a pas été.

### 1. Installer les dépendances de compilation et d'exécution
Le script ci-dessous installe tout le nécessaire (Qt6, KF6, KWin Wayland, Xwayland, portails XDG, NetworkManager, WirePlumber, BlueZ, thèmes Breeze et outils de build) :
```bash
# Vérifier d'abord sans modifier le système :
./scripts/install-development-dependencies.sh --dry-run

# Installer les paquets manquants (Fedora) :
./scripts/install-development-dependencies.sh
```

### 2. Compiler et exécuter les tests
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

### 3. Installer la session Wayland Aether
L'installation déploie uniquement dans `/usr/local/` et ajoute l'entrée *Aether Desktop (Wayland)* dans `/usr/share/wayland-sessions/aether.desktop` (sans écraser un éventuel bureau existant) :
```bash
sudo ./scripts/install-aether-session.sh
```
> **Note (Fedora minimale sans gestionnaire de connexion) :** si vous démarrez en TTY sans SDDM/GDM, vous pouvez lancer la session directement après installation via `startaether-wayland`.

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
- [Guide d'installation par distribution](docs/INSTALLATION.md) — Fedora, Ubuntu, Debian, Arch Linux, openSUSE ; ce qui est vérifié et ce qui ne l'est pas
- [Architecture](ARCHITECTURE.md) — le code tel qu'il est ; [revue d'architecture](docs/architecture/ARCHITECTURE_REVIEW.md) et [améliorations proposées](docs/architecture/ARCHITECTURE_IMPROVEMENTS.md)
- [Design system (référence)](docs/design/DESIGN_SYSTEM.md) et [améliorations de design](docs/design/DESIGN_IMPROVEMENTS.md)
- [Stratégie de tests](docs/testing/TEST_STRATEGY.md) et [résultats de tests](docs/testing/TEST_RESULTS.md)
- [Inventaire complet](docs/audit/FULL_PROJECT_INVENTORY.md) · [dette technique](docs/audit/TECHNICAL_DEBT.md) · [qualité de code](docs/audit/CODE_QUALITY_AUDIT.md) · [rapport de refactorisation](docs/audit/REFACTORING_REPORT.md) · [revue du code arrivé après l'audit](docs/audit/POST_AUDIT_REVIEW.md)
- [Audit de sécurité](docs/security/SECURITY_AUDIT.md) et [revue de fiabilité](docs/security/RELIABILITY_REVIEW.md)
- Performance : [mesures de référence](docs/performance/PERFORMANCE_BASELINE.md), [optimisation](docs/performance/PERFORMANCE_OPTIMIZATION.md), [comparaison avant / après](docs/performance/PERFORMANCE_COMPARISON.md)
- [Intégration Fedora](docs/fedora/FEDORA_INTEGRATION_AUDIT.md)
- Documents des premières étapes, à aligner sur l'état actuel : [audit Fedora](docs/AUDIT_FEDORA.md), [matrice des dépendances](docs/DEPENDENCIES.md), [design system (première version)](docs/DESIGN_SYSTEM.md), [stratégie de tests (première version)](docs/TESTING_STRATEGY.md)
- [Feuille de route](docs/ROADMAP.md) · [Guide de contribution](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)

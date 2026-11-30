# Aether Desktop

Environnement de bureau Linux moderne, fluide et modulaire conçu pour **Fedora Linux** (cible : Fedora 45, Wayland, KWin 6.8+, Qt 6.11, KDE Frameworks 6).

`fedora` · `wayland` · `qt6` · `qml` · `kwin` · `desktop-environment` · `linux-desktop` · `kde-frameworks` · `glassmorphism`

## Aperçu

### Curseurs translucides Aether (`Aether-Glass`, `Aether-Aurora`, `Aether-Minimal`, `Aether-Crystal`, `Aether-DarkGlass`)
![Aperçu des curseurs Aether](docs/screenshots/cursors-preview.png)

## Fonctionnalités principales
- **Barre des tâches & Dock (`aether-dock`)** : mode barre complète ou dock pilule, épinglage/réorganisation d'applications (natives, Flatpak, Snap), aperçus miniatures en direct au survol (multi-écrans), badges de notifications, zone système symbolique HiDPI (Réseau/Wi-Fi, Bluetooth, Son PipeWire, Notifications D-Bus, Horloge).
- **Menu Démarrer (`aether-launcher`)** : recherche instantanée à la frappe, favoris, épinglage par clic droit ou étoile, fermeture automatique au clic extérieur.
- **Panneau latéral (`aether-control-panel`)** : rail vertical façon Deepin + widgets façon Budgie Raven (Calendrier, Lecteur média MPRIS, Réseau & Wi-Fi, Bluetooth, Son Sorties/Entrées PipeWire, Notifications & *Ne pas déranger*, Session).
- **Paramètres complets (`aether-settings`)** : interface façon GNOME Paramètres à 12 sous-menus avec disposition multi-écrans en glisser-déposer 2D (`kscreen-doctor`).
- **Logithèque (`aether-store`)** : interface façon Mac App Store multi-sources (Flatpak, DNF, Snap).
- **Dispositions multi-fenêtres (`aether-snap-layouts`)** & **Fond d'écran animé (`aether-wallpaper`)**.

## Compilation & Installation (Fedora)
```bash
./scripts/install-development-dependencies.sh --dry-run
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
sudo ./scripts/install-aether-session.sh
```

## Documentation
- [Audit Fedora](docs/AUDIT_FEDORA.md)
- [Matrice des Dépendances](docs/DEPENDENCIES.md)
- [Architecture](ARCHITECTURE.md)
- [Design System](docs/DESIGN_SYSTEM.md)
- [Stratégie de Tests](docs/TESTING_STRATEGY.md)
- [Feuille de Route (Roadmap)](docs/ROADMAP.md)
- [Guide de Contribution](CONTRIBUTING.md)

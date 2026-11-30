# Aether Desktop

Environnement de bureau Linux moderne, fluide et modulaire conçu principalement pour **Fedora Linux** (cible initiale : Fedora 45, Wayland, Qt 6.11, KDE Frameworks 6.32, Rust).

## État du projet
**Phase actuelle :** M0 — Audit Fedora, analyse des dépendances, architecture et fondations documentaires.

## Documentation
- [Audit Fedora](docs/AUDIT_FEDORA.md)
- [Matrice des Dépendances](docs/DEPENDENCIES.md)
- [Inventaire des Skills Antigravity](docs/SKILLS_INVENTORY.md)
- [Architecture](ARCHITECTURE.md)
- [Design System](docs/DESIGN_SYSTEM.md)
- [Stratégie de Tests](docs/TESTING_STRATEGY.md)
- [Feuille de Route (Roadmap)](docs/ROADMAP.md)
- [Guide de Contribution](CONTRIBUTING.md)

## Vérification des dépendances (non destructif)
```bash
./scripts/install-development-dependencies.sh --dry-run
```

## Configuration CMake (squelette M0)
```bash
cmake -B build -G Ninja
```

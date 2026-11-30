# Outils de développement — inventaire et classification

**Date :** 2026-11-30 · **Hôte :** Fedora 45 · Méthode : `command -v` pour les binaires, `rpm -q` pour l'état d'installation, `dnf -C repoquery` (métadonnées en cache, aucun accès réseau) pour l'existence et la version en dépôt.
**Règle appliquée :** aucun outil n'a été installé pendant cet audit. Toute installation requiert l'approbation explicite de l'utilisateur.

Légende : **O** = obligatoire pour construire et tester le projet tel qu'il est · **R** = recommandé pour la qualité (utilisés ou nécessaires par cette mission) · **P** = optionnel.

---

## 1. Construction et compilation

| Outil | Rôle | Paquet Fedora | État | Classe | Usage dans cette mission |
| :--- | :--- | :--- | :--- | :-: | :--- |
| CMake 4.3.0 | configuration | `cmake` | installé | O | tous les builds de mesure |
| Ninja 1.13.2 | générateur | `ninja-build` | installé | O | idem ; cible `all_qmllint` |
| GCC / G++ 16.2.1 | compilateur | `gcc-c++` | installé | O | baseline 0 avertissement |
| Extra CMake Modules 6.32.0 | `KDECompilerSettings`, `KDEInstallDirs` | `extra-cmake-modules` | installé | O | jeu d'avertissements strict |
| ccache 4.13.6 | cache de compilation | `ccache` | installé (utilisé par l'arbre `build/` de l'utilisateur) | R | désactivé pour la mesure « build propre » |
| CTest | exécution des tests | inclus dans `cmake` | installé | O | 3/3 |
| Clang 23.1 | compilateur alternatif | `clang` | absent | P | — |
| Qt Creator 20.0.1 | IDE, profileur QML graphique | `qt-creator` | absent | P | le profilage se fait avec `qmlprofiler-qt6` en ligne de commande |

## 2. Qt / QML

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| `qmllint-qt6` | lint QML | `qt6-qtdeclarative-devel` | installé | O | 1 734 avertissements via la cible de build |
| `qmlformat-qt6` | formatage | `qt6-qtdeclarative-devel` | installé | R | — |
| `qmlprofiler-qt6` | profileur QML (liaisons, JavaScript) | `qt6-qtdeclarative-devel` | installé | R | phase performance (skill amont `qt-qml-profiler`) |
| `qmltestrunner-qt6`, `qmlscene-qt6`, `qmlplugindump-qt6` | tests et inspection QML | `qt6-qtdeclarative-devel` | installés | R | — |
| `lupdate-qt6`, `lrelease-qt6` | catalogues de traduction | `qt6-qttools-devel` | installés | R | aucun `.ts` n'existe aujourd'hui |
| `qsb-qt6` | compilation de shaders | `qt6-qtshadertools-devel` | installé | P | aucun shader personnalisé |

> Sur Fedora, les outils Qt portent le suffixe `-qt6` : `qmllint`, `qmlprofiler`, `qmltestrunner` n'existent pas en clair. Les scripts qui cherchent le nom nu (comme le linter amont `qt_qml_lint.py`) doivent recevoir `--qmllint=/usr/sbin/qmllint-qt6`.

## 3. Analyse statique C++

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| Avertissements GCC (jeu ECM) | analyse de base | — | actif | O | baseline 0 avertissement |
| Linter amont `qt-cpp-review` | 60+ règles de politique Qt | vendored dans `.agents/skills/` | installé | O | 36 trouvailles |
| clang-tidy, clang-format | analyse et formatage | `clang-tools-extra` (23.1) | **absent** | **R** | le skill amont peut les exécuter (`--analyse`) s'ils sont présents |
| clazy 1.17 | lint spécifique Qt | `clazy` | absent | P | — |
| cppcheck 2.22 | analyse générique | `cppcheck` | absent | P | — |
| gcovr 8.6 | couverture | `gcovr` | absent | P | à ajouter avec la stratégie de tests |

## 4. Rust

Aucun code Rust dans le dépôt ; cette section ne devient pertinente que si les services de l'ADR-002 sont créés.

| Outil | État | Classe | Remarque |
| :--- | :--- | :-: | :--- |
| `rustc`, `cargo` 1.99.1 (`~/.cargo/bin`, rustup) | présents | — | — |
| `rustfmt` | présent | R | — |
| `cargo clippy` | **non fonctionnel** : `cargo-clippy` n'est pas installé pour la chaîne par défaut | R | `rustup component add clippy` (action utilisateur) ; `docs/DEPENDENCIES.md` le déclare à tort installé |
| `cargo-deny` 0.19.9 | absent (`cargo-deny` est en dépôt) | P | — |
| `cargo-audit`, `cargo-flamegraph` | absents, hors dépôts Fedora (`cargo install`) | P | — |

## 5. Performance

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| `perf` 7.2 | profil CPU | `perf` | installé | O | points chauds CPU |
| `sysprof` 51.0 | profil système | `sysprof` | installé | R | — |
| `valgrind` 3.28 | memcheck / massif | `valgrind` | installé | O | fuites, allocations |
| `strace` 7.27 | appels système, démarrage | `strace` | installé | R | temps avant la première image |
| `gdb` 18.1 | débogage | `gdb` | installé | R | — |
| `heaptrack` 1.5.0 | allocations avec chronologie | `heaptrack` | **absent** | **R** | c'est l'outil adapté pour expliquer l'écart de mémoire du dock (64 MiB au démarrage, ≈ 200 MiB après usage) |
| `qmlprofiler-qt6` | voir §2 | — | installé | R | — |
| `mangohud` 0.8.3 | surcouche GPU | `mangohud` | installé | P | — |
| RenderDoc 1.451 | capture de trames GPU | `renderdoc` | absent | P | — |
| `radeontop` 1.4 | charge GPU | `radeontop` | absent | P | `/sys/class/drm/card*/device/gpu_busy_percent` suffit |
| `top`, `/proc/<pid>/smaps_rollup` | CPU instantané, PSS | — | — | O | toutes les mesures de référence |

## 6. Wayland / compositeur

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| `kwin_wayland` 6.8.3 | compositeur ; `--virtual` = framebuffer virtuel isolé | `kwin` | installé | O | les 36 captures et toutes les mesures d'exécution |
| `wayland-info` 1.3.0 | protocoles exposés | `wayland-utils` | installé | O | — |
| Weston 15.0.1 | compositeur de test | `weston` | installé | P | KWin virtuel préféré : il fournit `layer-shell` **et** les protocoles KWin |
| `spectacle` 6.8.3 | captures (`-b -n -f -o -i`) | `spectacle` | installé | O | captures dans le compositeur isolé |
| `kscreen-doctor` | configuration d'écran (utilisée par Paramètres) | `kscreen` | installé | O | — |

## 7. Packaging

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| `rpmbuild` 6.1.0 | construction RPM | `rpm-build` | installé | O (dès qu'il y a un `.spec`) | aucun `.spec` aujourd'hui |
| `rpmdevtools` 9.6 | `rpmdev-newspec`, arborescence | `rpmdevtools` | installé | R | — |
| `rpmlint` 2.9.0 | validation | `rpmlint` | installé | O | — |
| `mock` 6.9 | build en chroot propre | `mock` | **absent** | **R** | indispensable avant tout paquet |
| `desktop-file-validate` 0.28 | validation des `.desktop` | `desktop-file-utils` | installé | O | 4 fichiers validés |
| `appstreamcli` 1.1.3 | métadonnées AppStream | `appstream` | installé | R | aucun fichier metainfo à valider |
| `restorecon`, `semanage` 3.11 | contextes SELinux | `policycoreutils` | installé | O | étiquettes des fichiers installés |
| `ausearch` 4.2.1 | refus AVC | `audit` | installé | R | — |

## 8. Sécurité, scripts, accessibilité, design

| Outil | Rôle | Paquet Fedora | État | Classe | Usage |
| :--- | :--- | :--- | :--- | :-: | :--- |
| `shellcheck` 0.11.0 | analyse des scripts shell | `shellcheck` | **absent** | **R** | 4 scripts + 2 scripts de session non analysés statiquement |
| Semgrep | analyse statique générique | hors dépôts Fedora | absent | P | les linters amont couvrent le besoin |
| Trivy 0.69.3 | vulnérabilités de dépendances/conteneurs | `trivy` | absent | P | peu pertinent sans conteneur ni écosystème de dépendances |
| Orca 51 | lecteur d'écran | `orca` | installé | O (tests d'accessibilité) | non utilisé à ce stade |
| Accerciser 3.48 | inspection de l'arbre d'accessibilité | `accerciser` | absent | R | — |
| ImageMagick 7 | traitement des captures | `ImageMagick` | installé | P | exports JPEG pour la documentation |
| Inkscape 1.4.4, GIMP 3.2.6 | création d'icônes et de fonds | `inkscape`, `gimp` | absents | P | décision design à prendre |
| Polices `Inter` 4.1 et `JetBrains Mono` 2.304 | polices désignées par les tokens | `rsms-inter-fonts`, `jetbrains-mono-fonts` | **absentes** | **R** (ou changer les tokens) | `fc-match Inter` → Noto Sans |

---

## 9. Écarts avec `scripts/install-development-dependencies.sh`

Le script installe des paquets que le build **n'utilise pas** (`kf6-kirigami-devel`, `kf6-kconfig-devel`, `kf6-kio-devel`, `kf6-knotifications-devel`, `kf6-kdbusaddons-devel`, `kf6-kglobalaccel-devel`, `kf6-kiconthemes-devel`, `qt6-qtsvg-devel`, `sdbus-cpp-devel`, `pipewire-devel`, `NetworkManager-libnm-devel`, `wayland-devel`, `kwin-devel`, `weston`) et n'installe pas ceux que la qualité réclame (`clang-tools-extra`, `heaptrack`, `shellcheck`, `mock`, `gcovr`).

## 10. Propositions (aucune exécutée)

À soumettre à l'approbation de l'utilisateur, par ordre d'utilité pour cette mission :

```bash
sudo dnf install heaptrack clang-tools-extra shellcheck mock gcovr rsms-inter-fonts jetbrains-mono-fonts
rustup component add clippy
```

Justification : `heaptrack` pour expliquer la rétention mémoire du dock ; `clang-tools-extra` pour activer l'analyse du skill amont `qt-cpp-review` ; `shellcheck` pour les six scripts shell ; `mock` avant tout essai de paquet ; `gcovr` pour suivre la couverture des tests ; les deux polices seulement si la décision est de conserver `Inter` et `JetBrains Mono` comme typographie d'Aether.

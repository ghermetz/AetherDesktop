# Performance — état de référence (baseline)

**Date :** 2026-11-30 · **Commit :** `3db8288` · **Hôte :** Ryzen 7 3800X (8 c./16 t.), 31 Gio, Radeon RX 7600 (Mesa 26.2.7, `radeonsi`), Fedora 45, KWin 6.8.3, Qt 6.11.2, backend RHI **OpenGL**.
Toutes les mesures d'exécution ont été prises dans un `kwin_wayland --virtual` isolé (`build-audit-baseline/visual/`), sauf celles marquées « session live ». Méthode : harnais Python (`nested_harness.py`), `QSG_RENDER_TIMING` (une ligne « time in renderer » par image rendue), `/proc/<pid>/smaps_rollup`, `top -b`.

---

## 1. Construction

| Mesure | Valeur |
| :--- | :--- |
| Configuration CMake | 3,38 s |
| Build propre, Release, **sans ccache**, 16 threads | **28,58 s** (269 s CPU, 262 étapes) |
| Build sans changement | 0,03 s |
| Avertissements | 0 |

Le temps de build n'est pas un problème à cette taille (10 786 lignes). La double compilation de six sources pour les tests (M5) et l'absence de `compile_commands.json` coûtent peu mais n'apportent rien.

## 2. Démarrage (première image rendue)

| Composant | Première image | PSS au repos | RSS | Threads |
| :--- | ---: | ---: | ---: | ---: |
| `aether-wallpaper` | 0,14 s | 40–44 MiB | 137 MiB | 19 |
| `aether-gallery` | 0,20 s | 58 MiB | 166 MiB | 20 |
| `aether-launcher` | 0,27 s | 65 MiB | 180 MiB | 27 |
| `aether-store` | 0,28 s | 73 MiB | 189 MiB | 24 |
| `aether-dock` | 0,32 s | **63–66 MiB** | 186 MiB | 23 |
| `aether-control-panel` | 0,32 s | 70 MiB | 190 MiB | 23 |
| `aether-settings` | 0,36 s | 75 MiB | 191 MiB | 27 |
| `aether-snap-layouts` | non mesuré | 48 MiB | 153 MiB | 19 |

Lecture : le démarrage est **rapide** — moins de 0,4 s jusqu'à la première image pour tous, y compris les deux processus qui exécutent des sous-processus bloquants dans leur constructeur (T04). Le risque de T04 est donc un risque de machine lente ou de service bloqué, pas un coût mesuré ici. À 150 % d'échelle, `aether-settings` descend à 66 MiB de PSS (rendu identique).

RSS surévalue systématiquement de ×2,5 à ×3,5 la mémoire réellement attributable (bibliothèques partagées) : **toujours comparer les PSS**.

## 3. Au repos

| Indicateur | Valeur | Méthode |
| :--- | :--- | :--- |
| Images rendues en 2 s, tous composants | **0** | `QSG_RENDER_TIMING` |
| Lanceur ouvert | ≈ 5 images en 2 s | clignotement du curseur de recherche (région modifiée : 1 × 18 px, période 500 ms) |
| CPU du dock (session live) | 0,0–0,3 % | `top -b -n 4 -d 3` |
| CPU du fond d'écran (live) | 0,0 % | idem |
| CPU de `kwin_wayland` (live) | 6,6–8,6 % | idem — inclut les effets et les autres fenêtres, non attribuable à Aether seul |
| GPU occupé (live, système entier) | 10–12 % | `gpu_busy_percent` — non attribuable à Aether seul |
| VRAM (live, système entier) | 2,18 Gio / 17,2 Gio | `mem_info_vram_*` |

Aucun composant ne rend de façon continue : c'est le bon comportement pour un shell.

## 4. Mémoire du dock dans le temps (mesuré)

### 4.1 Au repos : aucune croissance

| t | 0 | 30 s | 60 s | … | 300 s |
| :--- | ---: | ---: | ---: | :-: | ---: |
| PSS (MiB) | — | 65,3 | 65,3 | 65,3–65,4 | 65,4 |

Cinq minutes au repos, sondage `nmcli` actif : **+0,1 MiB**. Pas de fuite au repos.

### 4.2 Après usage : rétention avec plafond

| Étape | PSS du dock |
| :--- | ---: |
| Repos, 20 s | 65,1 MiB |
| 6 fenêtres ouvertes, puis fermées (cycle 1) | 71,5 → 76,4 MiB |
| cycle 2 | 104,3 → 104,4 MiB |
| cycle 3 | 104,4 → 104,8 MiB |
| après 30 notifications | 104,8 MiB |

La mémoire augmente avec l'activité (**+60 %** après deux cycles), n'est **pas relâchée** à la fermeture des fenêtres, puis se **stabilise** dès le troisième cycle ; les notifications n'ajoutent rien. C'est le comportement de caches à « plus haut niveau atteint » (textures, pixmaps, objets QML), pas d'une fuite non bornée.

### 4.3 Session live (dock lancé depuis 1 h 10)

| t | PSS | Threads |
| :--- | ---: | ---: |
| 27 min | 184 MiB | 63 |
| 64 min | 202 MiB | 70 |
| 66 min | 197 MiB | 70 |

Décomposition (RSS par mapping) : `[anon]` 98 MiB + `[heap]` 62 MiB = **160 MiB d'allocations propres** ; bibliothèques ≈ 100 MiB (LLVM 34, gallium 17, Qt ≈ 30) majoritairement partagées. La valeur fluctue (−5 MiB en deux minutes) : là encore, rétention liée à l'usage (fenêtres, miniatures, survols) plutôt que croissance au repos.

**Ce qui manque pour conclure :** un profil d'allocations avec chronologie (`heaptrack`, non installé) sur une session interactive avec survol des miniatures, qui est le seul chemin que cet audit n'a pas pu exercer.

## 5. Travail récurrent et coûts vérifiés dans le code

| ID | Où | Coût | Fréquence |
| :-: | :--- | :--- | :--- |
| P1 | `DockWindow.qml:250-255` | 2 processus `nmcli` + 2 `findExecutable` | toutes les 5 s, par écran |
| P2 | `ControlPanelWindow.qml:688, 743, 1008` ; `SettingsWindow.qml:1256, 1308` | 1 processus `wpctl` (+ `wpctl status` à la fin) | chaque pas de slider |
| P3 | `SettingsWindow.qml:283` ; `AetherSettings.cpp:148-153` | réécriture de `aetherrc` + `reload()` dans chaque autre processus | chaque pixel du slider d'opacité |
| Horloges | `DockWindow.qml:265-276`, `ControlPanelWindow.qml:69-80`, `PanelWindow.qml:16-24`, `SettingsWindow.qml:71-81` | reformatage + `Qt.locale("fr_FR")` reconstruit | chaque seconde pour un texte à la minute |
| P4 | `ControlPanelWindow.qml:281-991`, `SettingsWindow.qml` | instanciation de toutes les pages | chaque ouverture |
| P5 | `DesktopAppModel.cpp:86-118`, `ThemeIconProvider.h` | balayage récursif des `.desktop` + rastérisation d'icônes sur le thread GUI | chaque ouverture du lanceur / de Paramètres |
| P6 | `WallpaperWindow.qml:64` | décodage à la taille native | démarrage, par écran |
| P9 | `SystemTrayBackend.cpp:313-346`, `DockController.cpp:269-292` | D-Bus bloquant (5 allers-retours par lecteur MPRIS ; introspection par appel) | construction, chaque appel |
| Multi-écran | `shell/dock/main.cpp:38-87` | un `DockWindow` complet (modèle, backend, sondage) par écran | permanent |

## 6. Ce qui n'a pas été mesuré

Profil CPU sous interaction (pas d'injection d'entrée disponible) ; coût GPU du flou KWin derrière chaque surface ; fluidité des animations (survol du dock, ouverture du lanceur) ; coût d'une miniature de fenêtre ; temps de réaction à un événement NetworkManager ; comportement au-delà de 150 % d'échelle et en multi-écran. Méthodes recommandées : `qmlprofiler-qt6` via le skill amont `qt-qml-profiler`, `heaptrack`, `perf record -g -p <pid>` pendant une interaction, `QSG_RENDER_TIMING` pendant une animation.

## 7. Cibles proposées (à valider)

| Indicateur | Référence | Cible |
| :--- | :--- | :--- |
| Première image | 0,14–0,36 s | < 0,5 s pour tous, sur machine lente |
| Images au repos | 0 | 0 |
| Dock au repos après 1 h | 197–202 MiB | < 150 MiB (cible déjà inscrite dans le skill `desktop-performance`) |
| Processus parasites | 2 / 5 s / écran | 0 (abonnement D-Bus) |
| Écritures de `aetherrc` | 1 par pixel de slider | 1 par modification |

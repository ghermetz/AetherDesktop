# Performance — comparaison avant / après

**Avant :** `3db8288` (build `build-audit-baseline`) · **Après :** `0b0c73f` (build `build-audit-fix`).
**Méthode :** même harnais, même compositeur isolé (`kwin_wayland --virtual` 1920×1080), même configuration temporaire, même machine, même soirée. Médiannes de **3 échantillons alternés** pour la première image (les échantillons uniques trompent de ±50 ms) ; PSS mesuré 7 s après le lancement.

## 1. Démarrage et mémoire (build tree)

| Composant | 1re image — avant | 1re image — après | PSS — avant | PSS — après |
| :--- | ---: | ---: | ---: | ---: |
| `aether-launcher` | 0,347 s (0,338–0,356) | 0,349 s (0,341–0,360) | 64,7 MiB | 64,8 MiB |
| `aether-settings` | 0,409 s (0,405–0,423) | 0,418 s (0,411–0,434) | 75,2 MiB | 75,2 MiB |
| `aether-dock` | 0,321 s | 0,335 s | 65,6 MiB | 65,0 MiB |
| `aether-control-panel` | 0,323 s | 0,308 s | 69,7 MiB | 68,0 MiB |
| `aether-store` | 0,281 s | 0,338 s | 73,6 MiB | 72,3 MiB |
| `aether-wallpaper` | 0,14 s | 0,15 s | 41 MiB | 41 MiB |

Lecture : **aucune régression mesurée** (écarts dans le bruit de mesure), aucun gain notable sauf le panneau (−1,7 MiB : plus de couche `MultiEffect` par icône). Les lignes dock / panneau / logithèque / fond d'écran sont à un échantillon par arbre et ne peuvent donc pas départager des écarts inférieurs à ~50 ms.

## 2. Binaires installés (après seulement)

Après la correction T01, les binaires installés hors de l'arbre de build ont les mêmes performances que ceux de l'arbre de build :

| Binaire installé (préfixe temporaire, arbre de build caché) | 1re image | PSS |
| :--- | ---: | ---: |
| `aether-wallpaper` | 0,15 s | 41 MiB |
| `aether-panel` | 0,19 s | 47 MiB |
| `aether-snap-layouts` | 0,21 s | 48 MiB |
| `aether-dock` | 0,33–0,35 s | 64 MiB |
| `aether-launcher` | 0,35 s | 65 MiB |
| `aether-control-panel` | 0,34 s | 71 MiB |
| `aether-settings` | 0,45 s | 76 MiB |
| `aether-store` | 0,35 s | 74 MiB |

Avant la correction, ces binaires **ne démarraient pas** hors de l'arbre de build (`libaether_components.so` introuvable, modules QML non installés).

Second relevé, le 2026-12-04, sur le commit `0b56749` (préfixe temporaire, un échantillon par binaire, zone de notification vide faute d'élément enregistré) :

| Binaire | 1re image | PSS |
| :--- | ---: | ---: |
| `aether-wallpaper` | 0,14–0,16 s | 40–41 MiB |
| `aether-panel` | 0,18 s | 47 MiB |
| `aether-snap-layouts` | 0,19 s | 48 MiB |
| `aether-store` | 0,32 s | 74 MiB |
| `aether-dock` | 0,31–0,34 s | 64–67 MiB |
| `aether-launcher` | 0,34 s | 66 MiB |
| `aether-control-panel` | 0,30 s | 68 MiB |
| `aether-settings` | 0,45 s | 76 MiB |

Mêmes ordres de grandeur que ci-dessus.

## 3. Au repos

| Indicateur | Avant | Après |
| :--- | :--- | :--- |
| Images rendues en 2 s au repos (tous composants) | 0 | 0 |
| Lanceur ouvert | ≈ 5 (clignotement du curseur) | ≈ 5 |
| CPU dock au repos (session live) | 0,0–0,3 % | non remesuré dans la session live (les binaires installés n'ont pas été changés) |
| Croissance mémoire du dock au repos (5 min) | +0,1 MiB | non remesurée |

## 4. Construction

| Mesure | Avant | Après |
| :--- | :--- | :--- |
| Build propre, Release, sans ccache, 16 threads | 28,6 s | 27,4 s |
| Avertissements | 0 | 0 |

## 5. Ce que cette comparaison ne dit pas

- Aucune optimisation de performance n'a été volontairement implémentée dans cette passe (voir `PERFORMANCE_OPTIMIZATION.md` §3) : cette comparaison est un **contrôle de non-régression**.
- Les mesures de la session live n'ont pas été refaites après correction : `/usr/local` n'a pas été réinstallé (règle : aucune modification du système sans autorisation). Après réinstallation, le script `reload-aether-shell.sh` (ou une reconnexion) permettra de refaire les relevés.
- GPU, fluidité des animations, coût du flou, miniatures de fenêtres : non mesurés avant comme après.

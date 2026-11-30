# Optimisation des performances — ce qui a été fait, ce qui reste

**Baseline :** `docs/performance/PERFORMANCE_BASELINE.md` (commit `3db8288`). Comparaison chiffrée : `PERFORMANCE_COMPARISON.md`.

## 1. Ce que les mesures ont établi

L'audit a fait tomber deux hypothèses de départ et en a confirmé une :

| Hypothèse | Résultat |
| :--- | :--- |
| « Le dock fuit en mémoire » | **Non.** 65,3 → 65,4 MiB sur 5 min au repos. La mémoire du dock **live** (≈ 200 MiB) est une rétention après usage : 65 → 104 MiB après deux cycles d'ouverture/fermeture de 6 fenêtres, puis plateau ; les notifications n'ajoutent rien. |
| « Le lanceur rend des images en continu » | **Non.** ≈ 5 images en 2 s : le clignotement du curseur de recherche (région modifiée : 1 × 18 px). |
| « Le démarrage est ralenti par des sous-processus bloquants » | **Partiellement.** Le risque existe (six `execute()` sans délai) mais il n'est pas réalisé sur ce poste : première image à 0,15–0,45 s partout. |

Aucun composant ne rend d'image au repos. Le CPU au repos du dock est de 0,0–0,3 %. **À cette taille et sur ce matériel, le shell n'a pas de problème de performance mesurable au repos.**

## 2. Optimisations réalisées dans cette passe

| Changement | Effet attendu | Effet mesuré |
| :--- | :--- | :--- |
| `AetherIcon` sans `MultiEffect` (aplatissement fait une fois dans le fournisseur d'images) | une couche hors écran de moins par icône du panneau (19 icônes) | PSS du panneau 69,7 → 68,0 MiB ; 0 image au repos |
| Ressources d'icônes embarquées | plus de recherche dans le thème d'icônes pour 19 icônes à chaque ouverture | non isolé |
| Chemin QML relatif à l'exécutable | aucune | — (correction de packaging) |

Ces gains sont **marginaux** ; ils ne sont pas présentés comme une optimisation.

## 3. Optimisations identifiées mais non réalisées

Par ordre de rapport gain / risque. Chacune est ancrée dans du code lu.

| # | Changement | Où | Gain attendu | Risque |
| :-: | :--- | :--- | :--- | :--- |
| O1 | Remplacer le `Timer` de 5 s par un abonnement aux signaux NetworkManager (`PropertiesChanged`, `StateChanged`) | `DockWindow.qml:250-255`, `SystemTrayBackend.cpp:114-160` | 0 processus toutes les 5 s par écran (≈ 35 000 `nmcli`/jour et par écran) ; état à jour immédiatement | Moyen (nouveau client D-Bus) |
| O2 | Un seul utilitaire `run()` asynchrone avec délai pour les ~25 sites de `QProcess` ; supprimer les 6 `execute()` et 5 `waitForFinished` du thread GUI | tout le projet | plus de gel possible ; traçabilité | Faible à moyen |
| O3 | Persister `aetherrc` au relâchement des curseurs (valeur vive en mémoire) | `SettingsWindow.qml:283`, `AetherSettings.cpp:148` | 1 écriture par modification au lieu d'une par pixel ; plus de `reload()` dans les autres processus pendant le glisser | Faible |
| O4 | `Loader { active: currentPage === id }` par page | `ControlPanelWindow.qml`, `SettingsWindow.qml` | moins d'objets créés à chaque ouverture (7 et 12 pages) | Faible |
| O5 | Objet système **par processus** et non par fenêtre ; horloge alignée sur la minute ; `Qt.locale()` construit une fois | dock, panneau, barre, Paramètres | sur 2 écrans : un seul sondage, un seul abonnement aux fenêtres | Moyen |
| O6 | Fournisseur d'icônes asynchrone (`Image` au lieu de `Pixmap`) + balayage des `.desktop` hors du thread GUI | `ThemeIconProvider.h`, `DesktopAppModel.cpp` | moins de travail avant la première image du lanceur et de Paramètres | Faible |
| O7 | `sourceSize` sur le fond d'écran | `WallpaperWindow.qml:64` | 4K : ≈ 33 Mo de RAM + 33 Mo de VRAM par écran | Faible |
| O8 | Réduire la rétention mémoire du dock : comprendre les 39 MiB retenus après ouverture/fermeture de fenêtres (`heaptrack`) | dock | cible < 150 MiB après une heure | À caractériser d'abord |

## 4. Protocole de mesure (à réutiliser)

1. Compositeur isolé : `kwin_wayland --virtual`, bus privé, config temporaire (`TEST_STRATEGY.md` §4).
2. Première image : `QSG_RENDER_TIMING=1` + `QT_LOGGING_TO_CONSOLE=1`, une ligne « time in renderer » par image — **compter uniquement ces lignes** (cinq lignes sont émises par image).
3. **Au moins 3 échantillons par composant**, en alternant les arbres comparés : l'écart observé est de ±50 ms entre deux lancements d'un même binaire ; une comparaison à un seul échantillon peut tromper de 80 ms.
4. Mémoire : `/proc/<pid>/smaps_rollup` (PSS), jamais RSS.
5. Vidage de tube : rediriger la sortie des lancements isolés vers un **fichier**, pas vers un tube — des services activés sur le bus privé héritent du descripteur et empêchent la fin de lecture.

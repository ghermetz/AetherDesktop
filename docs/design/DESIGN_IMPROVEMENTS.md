# Améliorations de design — réalisé et restant

**Date :** 2026-11-30 · Constats : `VISUAL_AUDIT.md` · Référence des tokens : `DESIGN_SYSTEM.md`.
Captures avant/après (même résolution 1920×1080, même procédure, compositeur isolé) : `img/compare/`.

## 1. Réalisé pendant cette mission

| # | Constat (audit) | Correction | Preuve |
| :-: | :--- | :--- | :--- |
| D1 | **V9** — icônes = emoji et caractères Unicode dans le panneau de contrôle, dont un glyphe manquant (Bluetooth) | Jeu de 16 glyphes SVG embarqué (`AetherIcon`), tracé sur une grille 24 px, rendu en une seule couleur ; tuiles et rail du panneau mis à jour | [control-panel-dark-before-after](img/compare/control-panel-dark-before-after.jpg) · [light](img/compare/control-panel-light-before-after.jpg) |
| D2 | **U8** — tuiles invisibles en clair | Tuiles en `bgSurface` + `borderSubtle` au lieu de blanc alpha 4 % | même image, moitié claire |
| D3 | **V10** — libellés de tuiles à 11 px | `bodySize` (13 px) pour les libellés et le titre de section | idem |
| D4 | **U5** — blanc sur accent 3,68:1, au survol 2,54:1 | Accent sombre `#2563EB`, survol `#1D4ED8`, danger `#DC2626` (5,17 / 6,70 / 4,83:1) ; contraste élevé : texte noir sur accent clair | [settings-dark-before-after](img/compare/settings-dark-before-after.jpg) ; test automatisé des contrastes |
| D5 | **T03** — déconnexion, redémarrage, extinction, veille en un clic | `AetherConfirmDialog` devant les 8 actions (panneau, menu alimentation du lanceur, Paramètres) ; focus initial sur Annuler | test Quick Test du comportement |
| D6 | **V1/U7 (partiel)** — rien n'indiquait l'appartenance des fenêtres | `setDesktopFileName()` : `app_id` Wayland correct, portails et KWin identifient les fenêtres | journal : `App info not found for ''` → `…for 'aether-dock'` |
| D7 | **F3** — locale et clavier imposés | français = valeur par défaut seulement ; horloges en `Qt.locale()` | 5 occurrences remplacées |

Captures complètes après correction : `img/after/` (7 vues). Aucune régression d'exécution : 0 message d'exécution sur les 10 scénarios vérifiés.

### Ce que les images montrent

- **Panneau de contrôle (sombre)** : avant, trois styles d'icônes (emoji couleur, glyphes monochromes, rectangle vide) ; après, un seul jeu monochrome bleu (tuiles) et blanc (rail), chaque glyphe identifiable.
- **Panneau de contrôle (clair)** : avant, tuiles et bordures invisibles sur fond pastel ; après, cartes blanches soulignées, icônes et rail en noir.
- **Paramètres (sombre)** : le bouton Principal et l'interrupteur passent d'un bleu clair à un bleu plus profond, identique au thème clair.

## 2. Non réalisé — par ordre de rapport bénéfice/risque

| # | Constat | Correction proposée | Effort | Risque |
| :-: | :--- | :--- | :--- | :--- |
| P1 | **V14/U2** — 6 curseurs, 1 case à cocher, 12 info-bulles, 2 menus, 1 vue défilante en style Basic | `AetherSlider`, `AetherCheckBox`, `AetherToolTip`, `AetherMenu` sur `QtQuick.Templates`, puis remplacement dans Paramètres et le dock. `AetherToolTip` ferme en même temps le constat « info-bulles du dock en texte riche » (`POST_AUDIT_REVIEW.md`) | Moyen | Faible (visuel) |
| P2 | **U3** — polices d'identité absentes | Décision : dépendre de `rsms-inter-fonts` + `jetbrains-mono-fonts` (paquets Fedora 45), ou basculer les tokens vers Noto Sans | Faible | Décision |
| P3 | **V15** — champ de fond d'écran sans étiquette ni sélecteur | libellé, `FolderDialog` via portail, aperçus | Moyen | Faible |
| P4 | **V16** — fenêtre des Paramètres de hauteur fixe | hauteur liée à l'écran + pages défilantes | Faible | Faible |
| P5 | **V17** — thème non propagé | écrire le schéma de couleurs KDE / `kdeglobals` lors du changement de thème, ou décoration propre | Moyen | Moyen |
| P6 | **V20/U4** — textes de 9–10 px (logithèque, dock, calendrier) | passer à 11–13 px | Faible | Faible (mise en page) |
| P7 | **V22** — 27 couleurs en dur dans la logithèque | déplacer les 19 couleurs de marque dans les données du catalogue ; tokens pour les dégradés | Faible | Faible |
| P8 | **V5–V8** — rail du lanceur hétérogène, recherche sans espace réservé, onglet sélectionné peu visible en clair | utiliser `AetherIcon`, `placeholderText`, état sélectionné plein | Faible | Faible |
| P9 | **U1 (suite)** — luminosité inégale des icônes de la barre latérale des Paramètres et des icônes de la zone système | remplacer les `MultiEffect` de colorisation par `AetherIcon` / le suffixe de couleur du fournisseur (la colorisation `MultiEffect` conserve la luminance de l'icône) | Faible | Faible |
| P10 | **V4** — sémantique de couleur de la zone système, bande vide au centre de la barre | décider les états (actif / coupé / muet) et les coder en tokens ; masquer la liste des fenêtres vide | Faible | Faible |
| P11 | **U11** (arrivé après l'audit) — zone de notification : fond blanc à 7 % et tailles codés en dur, `var`, ni nom accessible ni focus clavier | fond et états par tokens (`bgElevated`, `bgHover`), tailles des tokens, `Accessible.name` = titre de l'élément. Les icônes restent fournies par les applications | Faible | Faible |

## 3. Non évalué

États de survol, appui, focus ; menus et info-bulles sur surface layer-shell ; fluidité des animations ; miniatures de fenêtres ; notifications affichées ; lisibilité du verre sur un fond chargé ; multi-écran. Ces points demandent une session interactive ou une injection d'entrée.

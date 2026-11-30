# Audit visuel et UX — Aether Desktop (état de référence)

**Date :** 2026-11-30 · **Commit :** `3db8288` · **Par qui :** revue par un auditeur « design d'interface », appuyée sur des captures et des mesures.
**Nature des preuves :** ce document ne contient que des constats **observés sur des captures** ou **mesurés** (contrastes, tailles de police lues dans le code). Ce qui n'a pas pu être observé est listé en §6.

---

## 1. Méthode

- **Environnement isolé** : `kwin_wayland --virtual` (framebuffer virtuel, aucune fenêtre sur le bureau de l'utilisateur), bus D-Bus privé, `XDG_CONFIG_HOME`/`XDG_CACHE_HOME` temporaires, binaires du build de référence (`build-audit-baseline/bin`). La session live n'a pas été touchée (vérifié avant et après : 1 dock, 1 KWin).
- **36 captures** 1920×1080 : thème sombre (bureau, lanceur, 7 pages du panneau, dispositions, 12 pages des Paramètres, logithèque, galerie), thème clair (6), contraste élevé (3), échelle 150 % (2). Captures réalisées avec `spectacle -b -n -f -i`, 5 à 7 s après le lancement, sans aucune interaction.
- **Revues** : 15 vues d'ensemble à 50 %, 4 recadrages à 100 % (lanceur, panneau de contrôle, zone système, carte « Apparence »).
- **Contrastes** calculés depuis les valeurs de `ThemeColors.qml` (formule WCAG 2.x).

### Limites de cette revue

Pas d'interaction souris/clavier (états de survol, appuyé, focus, menus contextuels, animations, fluidité : **non évalués**). Fond d'écran procédural par défaut uniquement. Aucune fenêtre d'application ouverte (pas de miniatures, pas de liste de fenêtres, pas de zone de notification remplie). La décoration des fenêtres (barre de titre) est celle de KWin avec la configuration par défaut, fausse de schéma de couleurs KDE.

---

## 2. Galerie de référence

Les images sont dans `docs/design/img/baseline/` (JPEG 1280×720).

| Vue | Sombre | Clair | Contraste élevé | 150 % |
| :--- | :--- | :--- | :--- | :--- |
| Bureau + barre des tâches | [dark-desktop-dock](img/baseline/dark-desktop-dock.jpg) | [light-desktop-dock](img/baseline/light-desktop-dock.jpg) | [hc-desktop-dock](img/baseline/hc-desktop-dock.jpg) | [hidpi150-desktop-dock](img/baseline/hidpi150-desktop-dock.jpg) |
| Menu démarreur | [dark-launcher](img/baseline/dark-launcher.jpg) | [light-launcher](img/baseline/light-launcher.jpg) | [hc-launcher](img/baseline/hc-launcher.jpg) | — |
| Panneau latéral (Navigation) | [dark-control-panel](img/baseline/dark-control-panel.jpg) | [light-control-panel](img/baseline/light-control-panel.jpg) | — | — |
| Panneau latéral (Réseau) | [dark-control-panel-network](img/baseline/dark-control-panel-network.jpg) | — | — | — |
| Dispositions de fenêtres | [dark-snap-layouts](img/baseline/dark-snap-layouts.jpg) | — | — | — |
| Paramètres — Apparence | [dark-settings-appearance](img/baseline/dark-settings-appearance.jpg) | [light-settings](img/baseline/light-settings.jpg) | [hc-settings](img/baseline/hc-settings.jpg) | [hidpi150-settings](img/baseline/hidpi150-settings.jpg) |
| Paramètres — Écrans | [dark-settings-displays](img/baseline/dark-settings-displays.jpg) | — | — | — |
| Logithèque | [dark-store](img/baseline/dark-store.jpg) | [light-store](img/baseline/light-store.jpg) | — | — |
| Galerie du design system | [dark-gallery](img/baseline/dark-gallery.jpg) | — | — | — |

---

## 3. Impression d'ensemble

Aether dispose déjà d'une **identité reconnaissable** : surfaces sombres translucides sur un fond d'écran calme en dégradé, un seul accent bleu, rayons cohérents, boutons personnalisés homogènes, thème à contraste élevé réellement opaque. La structure de l'information est claire (lanceur en deux volets, Paramètres en liste latérale, panneau latéral à rail).

L'écart avec un rendu « premium » ne vient pas de la structure mais de **l'exécution des détails** : des icônes hétérogènes (emoji, glyphes manquants), des contrôles génériques non stylés au milieu de contrôles personnalisés, une typographie très petite et une police d'identité non appliquée, des libellés et champs sans contexte, et des contrastes insuffisants sur les actions principales.

---

## 4. Constats par composant

### 4.1 Bureau et barre des tâches (`aether-dock`)

**Points forts.** Barre flottante pleine largeur à rayons arrondis et fine bordure, cohérente avec le verre du lanceur ; icônes d'application nettes (thème d'icônes du système) ; zone système regroupée en pilule ; horloge lisible sur deux lignes.

**Problèmes observés**

| ID | Sévérité | Constat | Preuve |
| :-: | :-: | :--- | :--- |
| V1 | P3 | **Bande plus claire vide au centre de la barre** (conteneur de la liste des fenêtres lorsqu'aucune fenêtre n'est ouverte) : se lit comme un élément d'interface sans fonction | `dark-desktop-dock`, `hidpi150-desktop-dock` (x ≈ 640–1530 px) |
| V2 | P3 | **Sémantique de couleur implicite** dans la zone système : réseau, alimentation et cloche en blanc, Bluetooth et volume en bleu (accent) — la signification (actif ? coupé ?) n'est pas expliquée | recadrage `dock-tray` |
| V3 | P3 | Icônes de la zone système petites (≈ 16 px) à côté d'icônes d'application de 40–48 px : déséquilibre d'échelle | `dark-desktop-dock` |
| V4 | P3 | Trait vertical clair à l'extrémité droite de la barre (poignée ? indicateur ?) : élément sans fonction apparente | `dock-tray`, x ≈ 1900 px |

### 4.2 Menu démarreur (`aether-launcher`)

**Points forts.** Deux volets lisibles (recherche + liste, favoris en grille) ; champ de recherche avec anneau de focus net ; grille de favoris régulière (tuiles 92 px, icônes 40 px, libellés centrés) ; indication « Échap » ; contraste élevé exemplaire (noir pur, bordure blanche).

**Problèmes observés**

| ID | Sévérité | Constat | Preuve |
| :-: | :-: | :--- | :--- |
| V5 | P3 | **Rail latéral hétérogène** : une icône d'application colorée (dossier jaune) entre des glyphes monochromes (terminal, alimentation) | `dark-launcher`, x ≈ 44 px |
| V6 | P3 | Champ de recherche **sans espace réservé ni icône** : vide lorsqu'il n'est pas focalisé | recadrage `launcher` |
| V7 | P3 | Onglets « Toutes / Waydroid » : sélection **pleine bleue** en sombre mais **seulement contournée** en clair, où les deux onglets se ressemblent presque | `light-launcher` |
| V8 | P3 | La liste ne montre que le nom (pas de description, de catégorie ni de raccourci clavier) et mélange toutes les applications, y compris des entrées sans intérêt de `~/.local/share/applications` | `dark-launcher` |

### 4.3 Panneau de contrôle (`aether-control-panel`)

**Points forts.** Rail + en-tête (horloge grande, date) élégant ; cartes fines ; calendrier correct ; boutons de renvoi vers Paramètres.

**Problèmes observés** — c'est le composant le plus éloigné de la cible.

| ID | Sévérité | Constat | Preuve |
| :-: | :-: | :--- | :--- |
| V9 | **P2** | **Icônes = caractères Unicode** : les 12 tuiles de navigation utilisent des emoji (`👤 🖥 🛍 🎨 🌐 🔊 📷 ⌨`) et `ᛒ` (lettre runique) pour Bluetooth. Rendu en couleurs quelle que soit le thème, tailles incohérentes, et **`ᛒ` s'affiche comme un rectangle vide** (« tofu ») — de même que deux entrées du rail | `ControlPanelWindow.qml:290-301` ; recadrage `control-panel` ; `light-control-panel` |
| V10 | **P2** | **Typographie très petite** : libellés de tuiles ≈ 11 px, jours du calendrier ≈ 9 px, libellés de sliders ≈ 9 px | `dark-control-panel`, `dark-control-panel-network` |
| V11 | P2 | Tuiles de navigation **inégalement réparties** (grand vide entre les rangées 1–2 et 2–3) ; en clair, tuiles et bordures **quasi invisibles** (blanc sur blanc) | `light-control-panel` |
| V12 | P2 | Page Réseau : l'interrupteur « Activer le Wi-Fi » est placé **dans la carte de la connexion filaire** ; le reste de la page est vide, sans état « aucun réseau » | `dark-control-panel-network` |
| V13 | P3 | Les deux sliders du bas (luminosité, volume) n'ont pas de libellé et partagent une rangée avec quatre micro-icônes ; libellés par emoji | `dark-control-panel` |

### 4.4 Dispositions de fenêtres (`aether-snap-layouts`)

**Points forts.** Carte unique, cinq aperçus schématiques lisibles, rappel des touches dans le titre, bouton de fermeture. **Aucun problème visuel constaté.**

### 4.5 Paramètres (`aether-settings`)

**Points forts.** Liste latérale claire avec sélection en pilule ; cartes à bordure fine ; boutons de thème (Sombre / Clair / Contraste élevé) cohérents ; interrupteur personnalisé soigné ; aucun littéral de couleur en dur dans ce fichier.

**Problèmes observés**

| ID | Sévérité | Constat | Preuve |
| :-: | :-: | :--- | :--- |
| V14 | **P2** | **Contrôles génériques non stylés** : 6 curseurs `Controls.Slider` et 1 `Controls.CheckBox` rendus dans le style Basic de Qt (piste blanche, poignée blanche) ; la case à cocher ressemble à un **bouton radio** | `SettingsWindow.qml:283, 434, 452, 470, 813, 1256, 1308` ; recadrage `settings-appearance` |
| V15 | **P2** | **Champ sans étiquette ni espace réservé** (chemin du fond d'écran) : rectangle vide au-dessus des boutons « Appliquer / Défaut » ; aucun sélecteur de fichier | `SettingsWindow.qml:313-332` |
| V16 | P2 | **Fenêtre de hauteur fixe** : à 150 %, elle touche le haut de l'écran et son bas arrive au contact de la barre ; aucune page ne défile | `hidpi150-settings` |
| V17 | P2 | **Barre de titre claire sur fenêtre sombre** : la décoration suit le schéma de couleurs de KDE, pas le thème Aether (le réglage du thème n'est pas propagé) | `dark-settings-*`, `dark-store` |
| V18 | P3 | **Luminosité inégale des icônes de la liste latérale** : « Écrans & Fenêtres », « Clavier & Raccourcis », « Applications », « À propos » sont grises, les autres blanches | `dark-settings-appearance`, `hidpi150-settings` |
| V19 | P3 | Page Écrans : textes d'information en gris faible (« Glissez-déposez… ») et alignements irréguliers | `dark-settings-displays` |

### 4.6 Logithèque (`aether-store`)

**Points forts.** Bannière attractive, grille de cartes régulière, compteurs de catégories, distinction « Obtenir / Ouvrir ».

**Problèmes observés**

| ID | Sévérité | Constat | Preuve |
| :-: | :-: | :--- | :--- |
| V20 | P2 | **Descriptions illisibles** : ≈ 9 px, gris sur translucide, tronquées ; libellés de boutons en capitales (`OBTENIR`, `OUVRIR`) à ≈ 9 px | `dark-store` |
| V21 | P3 | En sombre, « Obtenir » (contour bleu) et « Ouvrir » (contour gris) se distinguent à peine | `dark-store` |
| V22 | P3 | **27 couleurs en dur** dans ce fichier (le seul avec autant hors du design system) | `StoreWindow.qml` (lint amont) |

### 4.7 Galerie du design system (`aether-gallery`)

Utile mais incomplète : boutons, interrupteur, curseur, case à cocher, quatre couleurs. N'expose ni `AetherCard`, ni `AetherGlassSurface`, ni `AetherTextField`, ni `AetherDialog` (bouton présent), ni les tailles typographiques.

---

## 5. Évaluation transversale

| Dimension | Constat | Sévérité |
| :--- | :--- | :-: |
| **Typographie** | Les tokens désignent `Inter` et `JetBrains Mono`, **non installées** : tout est rendu en Noto Sans (`fc-match Inter` → Noto Sans). Rendu correct, mais l'identité typographique visée n'est appliquée nulle part. Échelle réduite à 5 tailles (28/20/16/13/11) et contournée : 9 et 10 px dans la logithèque et le panneau. Aucune graisse au-delà de DemiBold. | **P2** |
| **Icônes** | Trois systèmes coexistent : icônes du thème (dock, barre latérale des Paramètres — bien), emoji Unicode (panneau de contrôle), glyphes isolés (`>_`, `▬`, `⊞`). Aucune taille d'icône tokenisée (16/20/24/32/40/42/48 px employés). Aucun jeu « symbolique » propre à Aether. | **P2** |
| **Couleurs** | Palette sémantique propre et complète (3 modes). Contraste du texte courant excellent (17,1:1 et 8,0:1 en sombre ; 16,4:1 et 6,3:1 en clair). | — |
| **Contraste des actions** | Blanc sur accent : **3,68:1** (bouton Principal, sombre), **2,54:1** au survol, 2,28:1 (succès), 2,15:1 (avertissement) — sous le seuil 4,5:1 pour du texte de 13 px. | **P2** |
| **Espacement et grille** | Grille 4/8 respectée dans les composants partagés et Paramètres ; le panneau de contrôle s'écarte (répartition inégale). Valeurs ad hoc dans la logithèque. | P3 |
| **Rayons** | Cohérents (8 boutons, 12 cartes, 16 surfaces) ; toutefois `pill: 9999` est rangé dans `spacing` et `cornerRadius: 16` est répété en dur. | P3 |
| **Ombres et élévation** | Aucun token d'ombre ni de niveau d'élévation (le document de design en annonçait). La profondeur repose uniquement sur la translucidité et le flou du compositeur. | P3 |
| **Transparence et flou** | Teinte par défaut à **26 %** d'opacité, bordure à 28 % de blanc : surfaces très transparentes, lisibles sur le fond d'écran par défaut grâce au flou KWin, **non vérifiées sur un fond chargé ou clair**. Aucune différenciation par rôle (dock, cartes, menus ont la même teinte). | P2 |
| **Animations** | Non évaluées (captures statiques). Durées tokenisées (120/220/340 ms) et mouvement réduit respecté dans le code. | — |
| **Thème clair** | Fonctionnel et lisible ; faiblesses : sélection d'onglet peu visible, tuiles du panneau invisibles, surcouches blanches (`rgba(255,255,255,…)`) sans effet. | P2 |
| **Contraste élevé** | Réussi : opaque, bordures nettes, contrastes de texte de 21:1. | — |
| **HiDPI** | Aucun composant rogné à 150 % ; seuls la fenêtre des Paramètres (hauteur fixe) est à l'étroit et la barre des tâches garde une hauteur logique fixe. | P2 |
| **Cohérence des contrôles** | Boutons, interrupteur, champ de texte : très bons. Curseurs, case à cocher, popups, menus, info-bulles, vues défilantes : style Basic de Qt. | **P2** |
| **Accessibilité clavier** | Non évaluable sur capture ; le code montre que le lanceur, le panneau, la barre latérale des Paramètres, le dock et la barre ne sont pas utilisables au clavier (voir `TECHNICAL_DEBT.md`). | **P1** |

---

## 6. Non évalué (à faire en session interactive ou avec injection d'entrée)

États de survol, appui, focus et désactivé ; menus contextuels du lanceur et info-bulles sur surface layer-shell ; fluidité et durée réelle des animations ; miniatures de fenêtres du dock ; notifications affichées ; lisibilité du verre sur un fond d'écran chargé ou très clair ; comportement multi-écran ; navigation clavier complète ; rendu au-delà de 150 %.

---

## 7. Synthèse

Le design system pose de bonnes fondations (palette, rayons, boutons) mais **une partie importante de l'interface ne l'utilise pas** : le panneau de contrôle (icônes, tailles), la logithèque (couleurs, typographie) et tous les contrôles génériques. Les améliorations à plus fort effet visuel pour le moindre risque sont, dans l'ordre : remplacer les emoji par des icônes symboliques du thème, créer `AetherSlider`/`AetherCheckBox`/`AetherMenu`, appliquer une échelle typographique minimale de 12 px, corriger les contrastes de l'accent, donner un libellé et un sélecteur au champ de fond d'écran, et différencier l'opacité des surfaces par rôle. Le détail et la priorisation sont dans `DESIGN_IMPROVEMENTS.md`.

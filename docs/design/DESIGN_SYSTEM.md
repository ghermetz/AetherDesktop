# Design system — Aether Desktop (référence)

**Date :** 2026-11-30 · **Branche :** `audit/professionalization` (commit `0b0c73f` et suivants). Ce document décrit le design system **tel qu'il est dans le code** ; il remplace `docs/DESIGN_SYSTEM.md` (conservé pour historique, il décrivait des tokens et composants qui n'existaient pas).

---

## 1. Structure

| Couche | Emplacement | Contenu |
| :--- | :--- | :--- |
| Tokens | `libraries/design-system/` (`Aether.DesignSystem`) | `Theme` (singleton d'accès), `ThemeColors`, `ThemeTypography`, `ThemeSpacing`, `ThemeRadius`, `ThemeMotion`, `AetherSettings` |
| Composants | `libraries/components/` (`Aether.Components`) | 8 contrôles + le jeu d'icônes du shell + `ThemeIconProvider` |
| Jeu d'icônes | `libraries/components/icons/*.svg` | 16 glyphes embarqués en ressource (`qrc:/aether/icons/`) |

Accès dans QML : `import Aether.DesignSystem` puis `Theme.colors.*`, `Theme.spacing.*`, `Theme.radius.*`, `Theme.motion.*`, `Theme.typography.*`.

## 2. Tokens

### Couleurs (rôles, `ThemeColors.qml`)

| Rôle | Sombre | Clair | Contraste élevé | Usage |
| :--- | :--- | :--- | :--- | :--- |
| `bgCanvas` | `#0F1117` | `#F4F6FA` | `#000000` | fond derrière tout |
| `bgSurface` | `rgba(24,28,36,0.52)` | `rgba(255,255,255,0.72)` | `#0A0A0A` | cartes, tuiles |
| `bgElevated` | `rgba(34,40,52,0.62)` | `rgba(249,250,252,0.82)` | `#141414` | menus, boutons secondaires |
| `bgHover` / `bgPressed` | blanc 8 % / 14 % | noir 6 % / 12 % | blanc 16 % / 25 % | états |
| `borderSubtle` | blanc 9 % | noir 10 % | blanc 65 % | séparateurs, contours |
| `textPrimary` | `#F2F4F8` | `#141820` | `#FFFFFF` | texte courant — 17,1:1 / 16,4:1 |
| `textSecondary` | `#A0AAB8` | `#525C6B` | `#E0E0E0` | texte secondaire — 8,0:1 / 6,3:1 |
| `textOnAccent` | `#FFFFFF` | `#FFFFFF` | `#0A0A0A` | texte sur accent |
| `accentPrimary` | `#2563EB` **(modifié)** | `#2563EB` | `#60A5FA` | actions principales, focus |
| `accentHover` | `#1D4ED8` **(modifié)** | `#1D4ED8` | `#93C5FD` | survol de l'action principale |
| `statusSuccess` | `#22C55E` | `#16A34A` | `#4ADE80` | indicateur |
| `statusWarning` | `#F59E0B` | `#D97706` | `#FBBF24` | indicateur |
| `statusDanger` | `#DC2626` **(modifié)** | `#DC2626` | `#F87171` | action destructive |
| `glassTint` | `rgba(14,18,26, glassOpacity)` | `rgba(246,248,252, glassOpacity+0.18)` | `#0A0A0A` | teinte du verre |
| `glassBorder` | blanc 28 % | blanc 72 % | blanc 75 % | bord du verre |
| `glassHighlight` | blanc 22 % | blanc 65 % | transparent | reflet haut |

**Contrastes garantis par un test** (`tst_design_system.qml`, `test_text_stays_readable_on_accent_and_danger`) : `textOnAccent` sur `accentPrimary`, `accentHover` et `statusDanger` ≥ 4,5:1 dans les trois thèmes. Valeurs actuelles : 5,17:1 / 6,70:1 / 4,83:1 (sombre et clair) ; en contraste élevé le texte est noir sur accents clairs (≥ 8:1).

`glassOpacity` (réglage utilisateur) est borné à la lecture **et** à l'écriture : 0,10 – 1,0, défaut 0,26.

### Typographie (`ThemeTypography.qml`)

| Rôle | Famille | Taille |
| :--- | :--- | :--- |
| `displaySize` | `Inter` | 28 px |
| `titleLargeSize` | `Inter` | 20 px |
| `titleMediumSize` | `Inter` | 16 px |
| `bodySize` | `Inter` | 13 px |
| `captionSize` | `Inter` | 11 px |

> **À savoir :** `Inter` et `JetBrains Mono` ne sont pas installées par défaut sur Fedora. Fontconfig remplace silencieusement par Noto Sans. Décision ouverte (`DESIGN_IMPROVEMENTS.md` §4).

### Espacement, rayons, mouvement

| Jeu | Valeurs |
| :--- | :--- |
| `Theme.spacing` | `xs` 4 · `sm` 8 · `md` 12 · `lg` 18 |
| `Theme.radius` | `xs` 4 · `sm` 8 · `md` 12 · `lg` 16 · `xl` 24 · `xxl` 32 |
| `Theme.motion` | `fast` 120 ms · `normal` 220 ms · `slow` 340 ms (0 si `AetherSettings.reducedMotion`) |

Règle : pas de couleur, de taille de police ni de durée en dur hors de `libraries/design-system`. Les tailles 9 et 10 px restent présentes hors tokens (dock, logithèque, calendrier) — dette connue.

## 3. Composants (`libraries/components`)

| Composant | Rôle | Points clés |
| :--- | :--- | :--- |
| `AetherButton` | bouton | 4 variantes (`Primary`, `Secondary`, `Ghost`, `Danger`), anneau de focus 2 px accent, `Accessible.role/name` |
| `AetherSwitch` | interrupteur | animation de la poignée 120 ms |
| `AetherTextField` | champ de texte | anneau de focus |
| `AetherCard` | carte | fond `bgSurface`, bordure `borderSubtle`, rayon `md` |
| `AetherGlassSurface` | surface de verre | teinte `glassTint`, bordure et reflet ; le flou lui-même est rendu par KWin (`GlassBlur`) |
| `AetherDialog` | dialogue modal | en-tête avec titre, fermeture par `Escape` |
| **`AetherConfirmDialog`** *(nouveau)* | confirmation avant action de session, d'alimentation ou destructrice | API : `confirmAction.confirm(titre, message, fonctionÀExécuter)` ; `destructive` (bouton `Danger` ou `Primary`) ; focus initial sur **Annuler** |
| **`AetherIcon`** *(nouveau)* | glyphe du shell en une couleur | `name`, `color`, `size` ; lit `qrc:/aether/icons/<name>.svg` et le remplit de `color` |

Contrôles Qt Quick Controls **non stylés** (style Basic de Qt) encore utilisés : `Slider` (6 dans Paramètres), `CheckBox` (1), `ToolTip` (12), `Menu` / `MenuItem` (dock), `ScrollView` (logithèque) — voir `DESIGN_IMPROVEMENTS.md`.

Depuis le commit `62d6f0e`, le dock héberge aussi une **zone de notification** (protocole `StatusNotifierItem`). Ses icônes sont fournies par les applications (pixmap ARGB ou nom du thème d'icônes), pas par le jeu du shell.

### Jeu d'icônes du shell

| Nom | Glyphe | Nom | Glyphe |
| :--- | :--- | :--- | :--- |
| `applications` | grille 2×2 | `dock` | barre + flèche |
| `calendar` | calendrier | `camera` | appareil photo |
| `appearance` | cercle à moitié rempli | `layout` | fenêtre découpée |
| `network` | trois arcs + point | `keyboard` | clavier |
| `bluetooth` | rune Bluetooth | `terminal` | fenêtre `>_` |
| `audio` | haut-parleur | `settings` | curseurs |
| `notifications` | cloche | | |
| `user` | buste | | |
| `display` | écran | | |
| `store` | sac | | |

Tracé : grille 24 px, trait 1,75, extrémités et angles arrondis, remplissage blanc (remplacé par la couleur demandée). **Aucune dépendance au thème d'icônes de la machine** : les seize glyphes sont embarqués dans `libaether_components`. Les icônes d'*applications* restent celles du thème (`image://theme/<nom>`).

`image://theme/<chemin ou nom>[@couleur]` — `ThemeIconProvider` accepte un suffixe `#rrggbb` (ou `#aarrggbb`) qui aplatit l'icône dans cette couleur en conservant son masque alpha. Les chemins `qrc:` sont acceptés.

## 4. Thèmes

`Theme.mode` : 0 Sombre (défaut) · 1 Clair · 2 Contraste élevé. Persisté dans `Appearance/themeMode` de `aetherrc`, **borné à la lecture** (0–2), propagé entre processus par `QFileSystemWatcher`. Le changement de thème Aether n'affecte ni les autres applications ni la décoration des fenêtres (KWin suit le schéma de couleurs KDE) — limitation connue.

## 5. Règles

1. Trois couches seulement : primitif → sémantique → composant. Un littéral utilisé trois fois devient un token.
2. Un seul mécanisme de synchronisation `Theme` ↔ `AetherSettings` (reste à appliquer : `Theme.qml` en utilise encore trois).
3. Tout contrôle dérive de `QtQuick.Templates`, pose `Accessible.role` et `Accessible.name`, un anneau de focus et anime avec `Theme.motion.fast`.
4. Icônes du shell : `AetherIcon` ; jamais d'emoji ni de caractère Unicode comme icône.
5. Texte externe (notifications, réseaux, périphériques, sorties de commandes) : `textFormat: Text.PlainText`. Appliqué à 21 `Text` ; **pas encore aux 13 info-bulles** (dont 4 affichent du texte externe) : `ToolTip` n'a pas de `textFormat` dans Qt 6.11.2, d'où le composant `AetherToolTip` à créer.
6. Toute action qui termine la session, éteint ou redémarre la machine, ou supprime quelque chose : `AetherConfirmDialog`.
7. Police minimale : 11 px (`captionSize`), 13 px pour les libellés de tuiles.

## 6. Validation

`ctest -R tst_design_system` : 7 cas (modes de thème, synchronisation des réglages, mouvement réduit, instanciation des composants, **contrastes**, **comportement du dialogue de confirmation**, résolution d'exécutables). Galerie : `aether-gallery` (build tree, compositeur isolé). Captures : `img/baseline/`, `img/after/`, `img/compare/`.

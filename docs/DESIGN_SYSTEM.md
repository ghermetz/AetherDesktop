# Design System — Aether Desktop

Ce document définit l'identité visuelle originale d'Aether Desktop, inspirée de l'élégance vitrée de Deepin, de la clarté fonctionnelle d'UKUI, de la puissance de KDE Plasma 6 et de la sobriété de GNOME moderne, sans copier aucun asset propriétaire.

---

## 1. Principes Fondamentaux
- **Clarté et Profondeur :** Surfaces translucides hiérarchisées par flou d'arrière-plan (`blur`) et ombres douces.
- **Cohérence par Tokens :** Aucune couleur, marge ou durée d'animation codée en dur dans `shell/` ou `apps/`. Tout provient de `Aether.DesignSystem`.
- **Thèmes :** Support natif **Dark**, **Light** et **High Contrast** (WCAG 2.1 AA minimum).
- **Accessibilité & HiDPI :** Grille `4px` / `8px` indépendante de la densité (`wp_fractional_scale_manager_v1`), navigation clavier complète.

---

## 2. Palette de Couleurs (Tokens sémantiques)

| Token | Dark Theme | Light Theme | High Contrast (Dark) | Rôle |
| :--- | :--- | :--- | :--- | :--- |
| `bg.canvas` | `#0F1117` | `#F4F6FA` | `#000000` | Fond d'écran / base fenêtre |
| `bg.surface` | `#181C24` (`92%`) | `#FFFFFF` (`92%`) | `#0A0A0A` (`100%`) | Cartes, fenêtres, panneaux |
| `bg.elevated` | `#222834` (`85%`) | `#F9FAFC` (`96%`) | `#141414` (`100%`) | Menus, popups, dock, launcher |
| `border.subtle` | `rgba(255,255,255,0.08)` | `rgba(0,0,0,0.08)` | `#FFFFFF` (`60%`) | Séparateurs et contours vitrés |
| `text.primary` | `#F2F4F8` | `#141820` | `#FFFFFF` | Texte principal (>= 4.5:1) |
| `text.secondary` | `#A0AAB8` | `#525C6B` | `#E0E0E0` | Sous-titres et métadonnées |
| `accent.primary` | `#3B82F6` | `#2563EB` | `#60A5FA` | Actions principales, focus ring |
| `accent.hover` | `#60A5FA` | `#1D4ED8` | `#93C5FD` | Survol bouton primaire |
| `status.success` | `#22C55E` | `#16A34A` | `#4ADE80` | Succès, connecté |
| `status.warning` | `#F59E0B` | `#D97706` | `#FBBF24` | Avertissement |
| `status.danger` | `#EF4444` | `#DC2626` | `#F87171` | Erreur, suppression |

---

## 3. Typographie

- **Police UI principale :** `Inter` (repli : `Noto Sans`, `Cantarell`).
- **Police Monospace :** `JetBrains Mono` (repli : `Noto Sans Mono`).

| Rôle | Taille (pt/px) | Graisse | Interligne |
| :--- | :--- | :--- | :--- |
| `display` | `28px` | `600` (SemiBold) | `1.2` |
| `title.lg` | `20px` | `600` (SemiBold) | `1.25` |
| `title.md` | `16px` | `600` (SemiBold) | `1.3` |
| `body` | `13px` | `400` (Regular) | `1.4` |
| `caption` | `11px` | `500` (Medium) | `1.35` |

---

## 4. Espacements, Rayons et Élévation

### Grille d'espacement (`spacing`)
- `xs`: `4px` | `sm`: `8px` | `md`: `12px` | `lg`: `16px` | `xl`: `24px` | `2xl`: `32px`

### Rayons d'arrondi (`radius`)
- `xs`: `4px` (badges, focus ring interne)
- `sm`: `8px` (boutons, champs de saisie, items de menu)
- `md`: `12px` (cartes, dialogues)
- `lg`: `18px` (dock flottant, popups du panel)
- `pill`: `9999px` (pilules, indicateurs d'apps actives)

### Ombres & Translucidité (`blur`)
- **Translucidité Shell :** Opacité `0.78`–`0.88` + flou d'arrière-plan KWin (`ext_background_effect_manager_v1` / `MultiEffect` en fallback).
- **Ombres :**
  - `shadow.sm` : `0 2px 8px rgba(0,0,0,0.18)` (cartes, menus)
  - `shadow.lg` : `0 12px 32px rgba(0,0,0,0.35)` (dock, launcher, modales)

---

## 5. Animations (`motion`)

- `duration.fast`: `120ms` (`Easing.OutCubic`) — survol, focus, press.
- `duration.normal`: `220ms` (`Easing.OutCubic`) — ouverture menu, notifications.
- `duration.slow`: `340ms` (`Easing.InOutCubic`) — ouverture launcher, transition workspace.
- **Accessibilité :** Toutes les durées sont multipliées par `0` si `reducedMotion` est activé.

---

## 6. Composants Standards (`libraries/components`)

- **Boutons (`AetherButton`) :** Variantes `Primary`, `Secondary`, `Ghost`, `Danger` ; hauteur `34px`, rayon `radius.sm`, focus ring `2px` `accent.primary`.
- **Menus (`AetherMenu`) :** Fond `bg.elevated` translucide, padding `6px`, items `32px` de hauteur avec raccourci clavier aligné à droite.
- **Cartes (`AetherCard`) :** Fond `bg.surface`, bordure `1px` `border.subtle`, rayon `radius.md`.
- **Dialogues (`AetherDialog`) :** Modale centrée, rayon `radius.md`, ombre `shadow.lg`, fermeture par `Escape`.
- **Panneau supérieur (`aether-panel`) :** Hauteur `32px` (ou `36px`), `exclusiveZone` actif, contenu gauche/centre/droite.
- **Dock (`aether-dock`) :** Flottant (`marginBottom: 8px`), hauteur `56px`, icônes `40px` avec zoom fluide (`scale` GPU-only) et point indicateur `pill` pour les fenêtres actives.
- **Icônes :** Style vectoriel SVG monochrome/bicolore symbolique pour le shell (`16px` / `20px`) et icônes applicatives colorées (`32px` / `48px` / `64px`) conformes au standard Freedesktop Icon Naming.

# 20-checkpoint — État reprendable

**Mis à jour :** 2026-11-30 — fin de l'audit (tous les rapports écrits), avant implémentation.
**Branche :** `audit/professionalization` — baseline `3db8288` ; deux commits de milestone (skills, audit).

## Livrables présents

| Domaine | Fichiers | État |
| :--- | :--- | :--- |
| Skills | `.agents/skills/` (26 : 8 amont `qt-*`, 6 créés, 12 existants dont 8 étendus), `.agents/UPSTREAM_SKILLS.md`, `.agents/rules/AGENTS.md` (§3–5 ajoutés), `AGENTS.md` racine, `docs/audit/SKILLS_INVENTORY.md` | faits, validés (26/26, découverte confirmée) ; déclenchement des 6 créés = `needs-verification` |
| Phase 0 | `docs/audit/FULL_PROJECT_INVENTORY.md`, `ARCHITECTURE_BASELINE.md`, `TECHNICAL_DEBT.md` (P0 : 0 · P1 : 9 · P2 : 62 · P3 : 12 groupes) | faits |
| Visuel | `docs/design/VISUAL_AUDIT.md`, `docs/design/img/baseline/` (19 JPEG) | fait (captures statiques) |
| Qualité de code | `docs/audit/CODE_QUALITY_AUDIT.md` | fait ; `REFACTORING_REPORT.md` à écrire après corrections |
| Performance | `docs/performance/PERFORMANCE_BASELINE.md` | fait ; `OPTIMIZATION` et `COMPARISON` à écrire |
| Architecture | `docs/architecture/ARCHITECTURE_REVIEW.md`, `ARCHITECTURE_IMPROVEMENTS.md` | faits (améliorations : état « proposé ») |
| Sécurité | `docs/security/SECURITY_AUDIT.md`, `RELIABILITY_REVIEW.md` | faits |
| Tests | `docs/testing/TEST_STRATEGY.md`, `TEST_RESULTS.md` | faits (§4 à compléter) |
| Fedora / outils | `docs/fedora/FEDORA_INTEGRATION_AUDIT.md`, `docs/audit/DEVELOPMENT_TOOLS.md` | faits |
| Preuves | `raw-module-audits.md` (registre A–E) | fait |

`docs/design/DESIGN_SYSTEM.md` et `DESIGN_IMPROVEMENTS.md` restent à écrire (après les corrections visuelles).

## Mesures acquises

- Build : 3,38 s + 28,58 s (262 étapes, 0 warning) ; ctest 3/3 (0,28 s) ; `all_qmllint` 1 734 ; linters amont 523/31 (QML), 36/8 (C++).
- Démarrage (compositeur isolé, première image) : fond 0,14 s · galerie 0,20 · lanceur 0,27 · logithèque 0,28 · dock et panneau 0,32 · paramètres 0,36.
- PSS au repos : fond 40–44 · galerie 58 · dock 63–66 · lanceur 65 · panneau 70 · paramètres 75 · logithèque 73 MiB. Rendu au repos : 0 image/2 s (lanceur ≈ 5 : clignotement du curseur).
- Dock live : PSS 184 MiB (27 min) → 202 (64 min) → 197 (66 min), 63–70 threads, `[anon]`+`[heap]` 160 MiB. Au repos isolé : 65,3 → 65,4 MiB sur 5 min. Après 3 cycles de 6 fenêtres : 65 → 104 MiB puis plateau ; notifications sans effet.
- Session live intacte à chaque contrôle (1 dock, 1 KWin ; `~/.config/aether/notifications.json` non modifié).

## Corrections faites à mes propres constats (ne pas répéter les erreurs)

- Zone exclusive du dock : **non** codée en dur (recalculée par `DockController::applyLayerConfig`).
- Curseurs Basic : 6 dans Paramètres (11 = total dépôt) ; page 11 des Paramètres = horloge.
- « Rendu continu du lanceur » : artefact de comptage (5 lignes par image) → clignotement du curseur.
- Chemin de `notifications.json` : via `QStandardPaths` (isolé en mode test).
- `DesktopNames` dans `aether.desktop` : faux positif du validateur.
- 27 couleurs de la logithèque : 19 sont des couleurs de marque (données).

## Prochaine étape

1. Corriger, par commits isolés (faible risque d'abord) : T05 (`setSearchQuery`), `setDesktopFileName`, `Text.PlainText`, motif `pkill` resserré, bornes à la lecture + tests, validation des entrées de la logithèque + test, confirmations (T03), scripts de session (back-off, désinstallation), icônes emoji → icônes du thème, résolution du chemin QML (T01).
2. Vérifier chaque commit : build dans `build-audit-<nom>`, `ctest`, `all_qmllint` ≤ 1 734, lancers amont sans trouvaille nouvelle, capture avant/après.
3. Écrire `REFACTORING_REPORT.md`, `docs/design/DESIGN_SYSTEM.md`, `DESIGN_IMPROVEMENTS.md`, `PERFORMANCE_OPTIMIZATION.md`, `PERFORMANCE_COMPARISON.md`, compléter `TEST_RESULTS.md` §4 et `ARCHITECTURE_IMPROVEMENTS.md` (états).
4. Rapport final.

## Non réalisé / hors portée (à dire au utilisateur)

- Verrouillage d'écran (T02) : nécessite de choisir et de démarrer un économiseur **dans la session réelle** — non testable dans le compositeur isolé ; recommandation écrite, aucune modification.
- Aucune installation d'outil, aucun `cmake --install`, aucune modification de `/usr` ; Rust non créé ; `aether-panel` non supprimé ; polices non installées ; licence non choisie.

## Ordre de reprise

1. Lire ce fichier puis `10-intent.md`.
2. `git -C ~/Projects/AetherDesktop log --oneline -n 12` et `status --short --branch`.
3. Reprendre à « Prochaine étape » en haut de la liste.

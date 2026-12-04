# 20-checkpoint — État reprendre

**Mis à jour :** 2026-12-04 — mission terminée (audit, corrections, re-vérification, documentation).
**Branche :** `audit/professionalization` — tête : le commit de documentation du 04/12, au-dessus de `0b56749` ; baseline `3db8288`. `main` = `origin/main` = `62d6f0e`.

## Livrables présents

| Domaine | Fichiers | État |
| :--- | :--- | :--- |
| Skills | `.agents/skills/` (26), `.agents/UPSTREAM_SKILLS.md`, règles | faits, validés (30/11) |
| Phase 0 | `docs/audit/FULL_PROJECT_INVENTORY.md`, `ARCHITECTURE_BASELINE.md`, `TECHNICAL_DEBT.md` (§3.8 ajoutée le 04/12) | faits |
| Visuel | `docs/design/VISUAL_AUDIT.md`, `DESIGN_SYSTEM.md`, `DESIGN_IMPROVEMENTS.md`, `img/{baseline,after,compare}/` | faits |
| Qualité de code | `docs/audit/CODE_QUALITY_AUDIT.md`, `REFACTORING_REPORT.md` | faits (mesures à `0b0c73f`, ligne ajoutée pour `0b56749`) |
| Performance | `docs/performance/PERFORMANCE_{BASELINE,OPTIMIZATION,COMPARISON}.md` | faits (aucune optimisation volontaire) |
| Architecture | `docs/architecture/ARCHITECTURE_{REVIEW,IMPROVEMENTS}.md`, `ARCHITECTURE.md` racine réécrit (ADR-001 à 007) | faits |
| Sécurité | `docs/security/SECURITY_AUDIT.md`, `RELIABILITY_REVIEW.md` | faits |
| Tests | `docs/testing/TEST_STRATEGY.md`, `TEST_RESULTS.md` (§4 : 30/11, §5 : 04/12) | faits |
| Fedora / outils | `docs/fedora/FEDORA_INTEGRATION_AUDIT.md`, `docs/audit/DEVELOPMENT_TOOLS.md` | faits |
| Code arrivé après l'audit | `docs/audit/POST_AUDIT_REVIEW.md` | faits, constats ouverts sauf S5 |

## État vérifié au 2026-12-04 (commit `0b56749`)

- Arbre commité seul : compilation propre 28,6 s, 0 avertissement ; `ctest` 4/4 (20 cas : 7 QML, 13 C++) ; `qmllint` 1 758 ; linters amont 525 / 29 (QML), 40 / 10 (C++).
- Compositeur isolé (bus privé) : 10/10 scénarios, 0 message d'exécution. Préfixe temporaire sans arbre de compilation : 8/8 binaires.
- Session réelle intacte à chaque contrôle ; `/usr/local` **non** réinstallé depuis le 30/11 22:50 (le dock en service ne contient pas `0b56749`).

## Ce qui n'est pas commité et ne m'appartient pas

`libraries/components/AppLauncher.cpp`, `DesktopAppModel.{h,cpp}`, `tests/tst_shell_controllers.cpp` : correctif « Heroic » (lancement des Flatpak depuis le lanceur), laissé tel quel, lu seulement (`POST_AUDIT_REVIEW.md` §5).

## Non réalisé / hors portée (à rappeler à l'utilisateur)

- Refactorisations structurelles (découpage des fichiers géants, pages dupliquées, objet système unique, clients D-Bus remplaçant les outils en ligne de commande) : décrites, chiffrées, pas faites.
- Optimisations de performance O1–O8 : décrites, pas faites (aucun problème de performance mesurable au repos).
- Info-bulles en texte riche (dock), appels D-Bus bloquants de la zone de notification, verrouillage d'écran (T02), accessibilité clavier (T07), recherche DNF (T06), mot de passe Wi-Fi (T08) : ouverts.
- Aucun paquet installé, aucun `sudo`, aucune modification de `/usr` ni de la session réelle par cette mission.

## Décisions qui appartiennent à l'utilisateur

Rust (voie A / B / C), sort d'`aether-panel`, polices (`rsms-inter-fonts`, `jetbrains-mono-fonts`), sortie des notifications du dock, licence, outils à installer (`libasan` pour des tests sous AddressSanitizer), réinstallation dans `/usr/local`.

## Ordre de reprise

1. Lire `docs/audit/POST_AUDIT_REVIEW.md` puis ce fichier.
2. `git -C ~/Projects/AetherDesktop log --oneline -n 6` et `status --short --branch`.
3. Partir de `TECHNICAL_DEBT.md` §6 (ordre de traitement) et §3.8.

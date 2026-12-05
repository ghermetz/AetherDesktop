# 20-checkpoint — État reprendre

**Mis à jour :** 2026-12-05 — mission terminée : audit, corrections, re-vérification, documentation, installation sur la machine, guide par distribution, publication demandée.
**Branche :** `audit/professionalization` — tête : le commit de documentation du 05/12, au-dessus de `d3d35ab` ; baseline `3db8288`. `main` est avancé sur cette tête pour la publication.

## Livrables

| Domaine | Fichiers | État |
| :--- | :--- | :--- |
| Skills | `.agents/skills/` (26), `.agents/UPSTREAM_SKILLS.md`, règles | faits, validés (30/11) |
| Phase 0 | `docs/audit/FULL_PROJECT_INVENTORY.md`, `ARCHITECTURE_BASELINE.md`, `TECHNICAL_DEBT.md` (§3.8 le 04/12, ligne S5 le 05/12) | faits |
| Visuel | `docs/design/VISUAL_AUDIT.md`, `DESIGN_SYSTEM.md`, `DESIGN_IMPROVEMENTS.md`, `img/{baseline,after,compare}/` | faits |
| Qualité de code | `docs/audit/CODE_QUALITY_AUDIT.md`, `REFACTORING_REPORT.md` | faits (mesures à `0b0c73f`, ligne ajoutée pour `0b56749`) |
| Performance | `docs/performance/PERFORMANCE_{BASELINE,OPTIMIZATION,COMPARISON}.md` | faits (aucune optimisation volontaire) |
| Architecture | `docs/architecture/ARCHITECTURE_{REVIEW,IMPROVEMENTS}.md`, `ARCHITECTURE.md` racine (mis à jour le 05/12) | faits |
| Sécurité | `docs/security/SECURITY_AUDIT.md`, `RELIABILITY_REVIEW.md` | faits |
| Tests | `docs/testing/TEST_STRATEGY.md`, `TEST_RESULTS.md` (§4 : 30/11, §5 : 04/12, §6 : 05/12) | faits |
| Fedora / outils | `docs/fedora/FEDORA_INTEGRATION_AUDIT.md`, `docs/audit/DEVELOPMENT_TOOLS.md` | faits |
| Code arrivé après l'audit, portabilité | `docs/audit/POST_AUDIT_REVIEW.md` (§1 à §9) | faits, limites explicites |
| Installation par distribution | `docs/INSTALLATION.md`, galerie du README (11 captures) | faits vérifiés / non vérifiés distingués |

## État vérifié au 2026-12-05

- **Code** `d3d35ab` (fonctionnellement `e587733`) : compilation propre, 0 avertissement ; `ctest` 4/4 (20 cas, plus `appstreamtest`) ; `qmllint` 1 758 ; linters amont 523 / 29 (QML), 40 / 10 (C++).
- **Fedora 45, machine réelle** : session installée dans `/usr/local` depuis `d3d35ab`, shell rechargé à chaud à 11:55, dock en service = binaire installé. Le `aether-session-init` en cours d'exécution date de l'ouverture de session ; sa nouvelle version s'appliquera à la prochaine ouverture.
- **Conteneurs** (arbre `e587733`) : Ubuntu 26.04.1, Arch Linux, openSUSE Tumbleweed compilent sans avertissement, passent 3/3 tests, s'installent, et leur shell démarre sur un compositeur de test. **Debian 13 ne compile pas** (LayerShellQt 6.3.4 sans `setScreen` ; rien dans `trixie-backports`).
- **Non vérifié** : toute session entière hors de Fedora ; Fedora minimale ou sans KDE ; démarrage depuis une console texte ; logithèque hors Fedora.
- Preuves hors dépôt (arbres de compilation ignorés) : `build-audit-final/clients/` (journaux, captures, scripts de vérification), `build-audit-final/visual-tray-{old,new}/` (S5), `build-audit-baseline/audit-logs/`.

## Commits du 04/12 et du 05/12 (au-dessus de `62d6f0e`)

| Commit | Contenu |
| :--- | :--- |
| `0b56749` | sécurité : tailles des icônes de notification vérifiées (+ `tst_components`) |
| `ca0c3fa` | documents (architecture, revue du code d'après-audit) |
| `eef0b78` | lanceur : applications Flatpak (correctif de l'utilisateur, commité tel quel) |
| `99f3c55` | tests autonomes |
| `79f48bc` | greffons QML : second nom `lib<nom>.so` |
| `e587733`, `d3d35ab` | scripts de session et d'installation portables |
| commit de documentation du 05/12 | guide d'installation, captures, revue, résultats de tests, changelog |

## Non réalisé / hors portée (à rappeler à l'utilisateur)

- Refactorisations structurelles (découpage des fichiers géants, pages dupliquées, objet système unique, clients D-Bus remplaçant les outils en ligne de commande) : décrites, chiffrées, pas faites.
- Optimisations de performance O1–O8 : décrites, pas faites (aucun problème de performance mesurable au repos).
- Info-bulles en texte riche (dock), appels D-Bus bloquants de la zone de notification, verrouillage d'écran (T02), accessibilité clavier (T07), recherche DNF (T06), mot de passe Wi-Fi (T08) : ouverts.
- Compatibilité Debian 13 : non traitée (dépend d'une LayerShellQt plus récente).
- Outil de reproduction de S5 : à réécrire si l'on veut un test rejouable.

## Ce que cette mission a fait sur la machine (accord de l'utilisateur du 04/12)

- Deux réinstallations dans `/usr/local` (04/12, 05/12), chacune précédée d'une sauvegarde (`~/aether-desktop-backups/`), et un rechargement à chaud du shell.
- Rien d'autre : aucun paquet installé, aucune modification de `/usr/lib`, `/usr/share` (hormis `/usr/share/wayland-sessions/aether.desktop`), de Plasma, du gestionnaire de connexion ni de SELinux.
- Images de conteneurs tirées pour la vérification (`debian:trixie-slim`, `archlinux:base`, `ubuntu:latest`, `opensuse/tumbleweed:latest`) : retirées une fois la vérification terminée ; les deux images déjà présentes (`fedora:44`, `node:22-alpine`) n'ont pas été touchées.

## Décisions qui appartiennent à l'utilisateur

Rust (voie A / B / C), sort d'`aether-panel`, polices (`rsms-inter-fonts`, `jetbrains-mono-fonts`), sortie des notifications du dock, licence, outils à installer (`libasan` pour des tests sous AddressSanitizer), compatibilité Debian, captures du README avec de vraies applications.

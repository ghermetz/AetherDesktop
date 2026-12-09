# 20-checkpoint — État reprendre

**Mis à jour :** 2026-12-07 — deux correctifs demandés par l'utilisateur après la mission (barre des tâches le 05/12 au soir, écran des fenêtres à la demande le 07/12).
**Branche :** `audit/professionalization` — tête : les commits du 07/12, au-dessus de `6d5dcfb` et de `0a814eb` ; baseline `3db8288`. `main` et `origin/main` sont sur `0a814eb` : `6d5dcfb` et tout ce qui suit ne sont pas publiés.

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
| Tests | `docs/testing/TEST_STRATEGY.md` (§4 : recette sûre du 07/12), `TEST_RESULTS.md` (§4 : 30/11, §5 : 04/12, §6 : 05/12, §8 : 07/12) | faits |
| Fedora / outils | `docs/fedora/FEDORA_INTEGRATION_AUDIT.md`, `docs/audit/DEVELOPMENT_TOOLS.md` | faits |
| Code arrivé après l'audit, portabilité, incidents | `docs/audit/POST_AUDIT_REVIEW.md` (§1 à §10) | faits, limites explicites |
| Installation par distribution | `docs/INSTALLATION.md`, galerie du README (11 captures) | faits vérifiés / non vérifiés distingués |

## État vérifié au 2026-12-07

- **Code** `82adf9e` : compilation propre, 0 avertissement ; `ctest` 4/4 (24 cas, plus `appstreamtest`) ; scénario à deux écrans dans un compositeur isolé : 14/14, cinq passages (`docs/testing/TEST_RESULTS.md` §8).
- **Fedora 45, machine réelle** : session installée dans `/usr/local` depuis `6d5dcfb` (05/12 au soir), redémarrée le 07/12 à 18:39 depuis le gestionnaire de connexion ; le dock en service est le binaire installé. Le correctif `82adf9e` n'y est **pas** installé tant que l'utilisateur ne l'a pas demandé.
- **Copie de travail du dépôt** : vingt chemins de travail non commité d'un autre outil (05/12, 19h03), ni modifiés ni compilés ni installés ; sauvegardés dans `~/aether-desktop-backups/travail-non-committe-2026-12-07.{patch,tar.gz}`.
- **Prêt à installer, non installé** : clone propre de `0bd7f6c` dans `build-audit-screens/src/` (code identique à `82adf9e`), compilé dans son sous-répertoire `build` (0 avertissement, 4/4, scénario 14/14). L'installation remplacerait 26 fichiers de `/usr/local` et ne toucherait à aucun fichier de session ; la commande privilégiée attend la décision de l'utilisateur.
- **Conteneurs** (arbre `e587733`) : Ubuntu 26.04.1, Arch Linux, openSUSE Tumbleweed compilent sans avertissement, passent 3/3 tests, s'installent, et leur shell démarre sur un compositeur de test. **Debian 13 ne compile pas** (LayerShellQt 6.3.4 sans `setScreen` ; rien dans `trixie-backports`). Les deux correctifs du 05/12 et du 07/12 n'ont pas été recompilés dans les conteneurs.
- **Non vérifié** : toute session entière hors Fedora ; Fedora minimale ou sans KDE ; démarrage depuis une console texte ; logithèque hors Fedora ; clic réel sur la barre du deuxième écran (le scénario simule la barre par un pilote).
- Preuves hors dépôt (arbres de compilation ignorés) : `build-audit-final/clients/` (journaux, captures, scripts de vérification), `build-audit-final/visual-tray-{old,new}/` (S5), `build-audit-baseline/audit-logs/`, `build-audit-screens/` (scénario à deux écrans, journaux, captures).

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
| `6d5dcfb` | dock : chaque application sous sa propre entrée de la barre des tâches (+ `PinnedAppMatch.h`, 2 tests) |
| `82adf9e` | menu, panneau de configuration et sélecteur de disposition sur l'écran demandé (+ `WindowScreen.h`, 2 tests) |

## Non réalisé / hors portée (à rappeler à l'utilisateur)

- Publier `6d5dcfb` et la suite sur `main` : demande sa décision (`origin/main` est sur `0a814eb`).
- Une fenêtre ouverte au clavier ne désigne pas d'écran (l'entrée `.desktop` est lancée sans argument) : elle se ferme au premier clic sur une autre barre. Le faire passer par le dock (activation D-Bus de l'entrée) serait un changement plus grand.
- Le scénario à deux écrans n'est pas versionné ni dans `ctest` ; le pilote de barre est un jetable.
- Refactorisations structurelles (découpage des fichiers géants, pages dupliquées, objet système unique, clients D-Bus remplaçant les outils en ligne de commande) : décrites, chiffrées, pas faites.
- Optimisations de performance O1–O8 : décrites, pas faites (aucun problème de performance mesurable au repos).
- Info-bulles en texte riche (dock), appels D-Bus bloquants de la zone de notification, verrouillage d'écran (T02), accessibilité clavier (T07), recherche DNF (T06), mot de passe Wi-Fi (T08) : ouverts.
- Compatibilité Debian 13 : non traitée (dépend d'une LayerShellQt plus récente).
- Outil de reproduction de S5 : à réécrire si l'on veut un test rejouable.

## Ce que cette mission a fait sur la machine (accord de l'utilisateur du 04/12)

- Trois réinstallations dans `/usr/local` (04/12, 05/12 à 11h53, 05/12 au soir avec `6d5dcfb`), chacune précédée d'une sauvegarde (`~/aether-desktop-backups/`), et un rechargement à chaud du shell.
- **Incident du 05/12, causé par mes essais en compositeur isolé** : le montage du portail de documents de la session a disparu, les applications Flatpak ne démarraient plus. `xdg-document-portal.service` (service utilisateur) relancé avec l'accord de l'utilisateur ; recette changée le 07/12 (`docs/audit/POST_AUDIT_REVIEW.md` §9, incident 8).
- Une fenêtre Discover à moitié hors écran a été maximisée par un script KWin, avec l'accord de l'utilisateur.
- Aucun paquet installé, aucune modification de `/usr/lib`, `/usr/share` (hormis `/usr/share/wayland-sessions/aether.desktop`), de Plasma, du gestionnaire de connexion ni de SELinux.
- Le 07/12 : essais en compositeur isolé (espaces de noms privés, aucun effet sur la session) et sauvegarde du travail non commité de la copie de travail ; rien d'autre.
- Images de conteneurs tirées pour la vérification (`debian:trixie-slim`, `archlinux:base`, `ubuntu:latest`, `opensuse/tumbleweed:latest`) : retirées une fois la vérification terminée ; les deux images déjà présentes (`fedora:44`, `node:22-alpine`) n'ont pas été touchées.

## Décisions qui appartiennent à l'utilisateur

Rust (voie A / B / C), sort d'`aether-panel`, polices (`rsms-inter-fonts`, `jetbrains-mono-fonts`), sortie des notifications du dock, licence, outils à installer (`libasan` pour des tests sous AddressSanitizer), compatibilité Debian, captures du README avec de vraies applications.

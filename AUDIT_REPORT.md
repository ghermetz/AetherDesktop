# Rapport d'audit — Aether Desktop

Branche `audit/professionalization`, état au 2026-12-09. Ce fichier est l'index ; le détail est dans `docs/`.

## Résultat

- Revue complète du diff non commité (42 fichiers) : défauts corrigés, listés dans
  [`CHANGELOG.md`](CHANGELOG.md) (sections Sécurité, Corrigé, Modifié).
- Tests : 4 suites (`tst_components`, `tst_shell_controllers`, `tst_design_system`, `appstreamtest`)
  réussies hors écran. Détail et méthode : [`docs/testing/TEST_RESULTS.md`](docs/testing/TEST_RESULTS.md).
- Non vérifié en session graphique : voir [`KNOWN_ISSUES.md`](KNOWN_ISSUES.md).

## Où trouver quoi

| Sujet | Document |
| :--- | :--- |
| Inventaire, dette technique, qualité du code | `docs/audit/` |
| Architecture | [`ARCHITECTURE.md`](ARCHITECTURE.md), `docs/architecture/` |
| Sécurité et fiabilité | `docs/security/` |
| Design system et audit visuel | `docs/design/`, `docs/DESIGN_SYSTEM.md` |
| Intégration Fedora | `docs/fedora/`, `docs/AUDIT_FEDORA.md` |
| Performance | `docs/performance/` |
| Tests | `docs/testing/` |
| Améliorations | [`IMPROVEMENTS.md`](IMPROVEMENTS.md), `docs/architecture/ARCHITECTURE_IMPROVEMENTS.md`, `docs/design/DESIGN_IMPROVEMENTS.md` |
| Rapport de tests | [`TEST_REPORT.md`](TEST_REPORT.md) |
| Feuille de route | [`docs/ROADMAP.md`](docs/ROADMAP.md) |

## Correctifs de cette passe

- Bouton Démarrer : course entre le lanceur qui se ferme seul et un `pgrep` lent ; remplacé par une lecture de `/proc`.
- Menu des icônes de la zone de notification : coordonnées d'écran au lieu de coordonnées de surface.
- Injection de texte enrichi : infobulles du dock et noms des icônes du bureau en texte brut.
- Lanceurs du bureau exécutés seulement s'ils sont exécutables ; nom de dossier assaini.
- Vérification des mises à jour : l'état ne reste plus bloqué si le programme ne démarre pas ou se fige.
- Langue : noms `.desktop` localisés selon la langue de la session, plus de français codé en dur.
- Centre de contrôle : `kscreen-doctor` borné dans le temps, nom d'écran validé, échelle bornée.

## Procédure d'installation

Rien n'a été installé. Voir [`docs/INSTALLATION.md`](docs/INSTALLATION.md) ; l'installation exige `sudo`
et une sauvegarde préalable de `/usr/local/bin`.

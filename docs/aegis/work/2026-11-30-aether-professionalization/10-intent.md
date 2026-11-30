# 10-intent — Professionalisation d'Aether Desktop (audit, refactorisation, optimisation)

- **Date** : 2026-11-30
- **Branche de travail** : `audit/professionalization` (créée depuis `main`)
- **Point de contrôle Git (baseline)** : `3db8288fdd40b3f8df2a2fac346a00045a48fe06`
  (= `origin/main`, arbre de travail propre au démarrage, aucun stash)
- **Autorité parente** : brief utilisateur « AETHER DESKTOP — ULTIMATE ENGINEERING,
  SKILLS INSTALLATION, AUDIT & OPTIMIZATION » (session ZCode du 2026-11-30).
  Ce dossier n'est **pas** un plan propriétaire : il conserve l'intention, l'état et les
  preuves pour pouvoir reprendre le travail après une compaction de contexte ou une
  nouvelle session.

## Résultat demandé

Transformer l'implémentation existante (déjà fonctionnelle) en bureau Linux poli, efficace,
maintenable et stable — sans réécriture, sans perte de fonctionnalité — sur les 20 dimensions
du brief (visuel, UX, QML, C++, Rust, réduction de code, doublons, CPU, RAM, GPU, démarrage,
animations, Wayland, intégration système, sécurité, stabilité, accessibilité, build,
Fedora, documentation). Tout le reporting final est rédigé en français.

## Périmètre

- Inspection et audit complets du dépôt `~/Projects/AetherDesktop`.
- Skills : 15 skills requis (réutiliser les 12 existants lorsqu'ils sont compatibles,
  créer uniquement les manquants, éviter les doublons), mise à jour de
  `.agents/rules/AGENTS.md`, `docs/audit/SKILLS_INVENTORY.md`.
- Livrables documentaires : `docs/audit/`, `docs/design/`, `docs/performance/`,
  `docs/architecture/`, `docs/security/`, `docs/testing/`, `docs/fedora/`.
- Implémentation contrôlée **après** présentation des améliorations priorisées (P0→P3),
  par commits isolés et vérifiables.

## Hors périmètre (non-goals)

- Aucune réécriture depuis zéro ; aucun remplacement d'une architecture fonctionnelle sans
  justification technique.
- Aucune commande privilégiée (`sudo`), aucune installation de paquet, aucune modification
  de `/usr`, `/usr/local`, `/etc`, de la session de connexion active ou d'unités systemd
  sans autorisation explicite de l'utilisateur.
- Aucune désinstallation ni modification de KDE Plasma, du gestionnaire de connexion, de
  SELinux, de la configuration système ou de `~/.config/plasma*`.
- Aucune modification de l'arbre `build/` de l'utilisateur et aucun `cmake --install` :
  la session Aether **courante** s'exécute depuis `/usr/local` (install du 2026-11-30 19:10).
- Pas de raffinements cosmétiques tant que des problèmes P0/P1 restent ouverts.
- La réduction du nombre de lignes n'est pas un objectif en soi ; la cible est la
  réduction de complexité, de doublons et de coût de maintenance.

## Contraintes d'environnement vérifiées (2026-11-30)

- **Session active** : `XDG_CURRENT_DESKTOP=Aether:KDE`, `XDG_SESSION_TYPE=wayland`,
  `kwin_wayland --xwayland --exit-with-session=/usr/local/bin/aether-session-init`.
  Processus vivants relevés : `aether-dock --exclusive`, `aether-wallpaper`.
- **Aucun code Rust** dans le dépôt (`services/*` ne contiennent que `.gitkeep`, aucun
  `Cargo.toml`/`.rs`), alors que `ARCHITECTURE.md` (ADR-002) décrit quatre daemons Rust.
  L'audit Rust doit therefore constater l'absence, pas inventer du code.
- Les 12 skills projet de `.agents/skills/` **ne sont pas découverts** dans cette session
  ZCode : le workspace est `/home/ghermetz`, pas le dépôt (découverte = cwd → racine du dépôt).
- Outils **absents** : `clang`/`clang-tidy`, `heaptrack`, `cargo-audit`, `cargo-deny`,
  `cargo-flamegraph`, `semgrep`, `trivy`, `renderdoc`, `radeontop`.
  Outils **présents** : cmake 4.3.0, ninja 1.13.2, ccache, g++ 16.2.1, rustc/cargo/clippy
  1.99.1, perf, valgrind, sysprof, `qmllint-qt6`, `qmlprofiler-qt6`, `qmltestrunner-qt6`,
  rpmlint/rpmbuild, `kwin_wayland`, `weston`, `wayland-info`, gdb, busctl/gdbus.
- Les outils Qt sont installés sous leur nom Fedora suffixé `-qt6` (`qmllint-qt6`, etc.) ;
  la forme courte `qmllint` n'existe pas sur cette machine.

## Preuves de succès

- Build propre réussi, `ctest` réussi, aucun avertissement nouveau (C++ comme QML),
  aucune régression fonctionnelle.
- Rapports d'audit complets en français, distinguant explicitement : fait vérifié /
  mesure / estimation / recommandation / point non résolu.
- Améliorations mesurées avant/après là où une mesure est possible ; aucun gain visuel ou
  performance affirmé sans preuve.
- Coexistence Fedora/Plasma préservée ; aucune affirmation de « prêt pour la production »
  sans preuve suffisante.

## États d'arrêt

`done` (mission complète) · `blocked` (autorisation système ou décision utilisateur
requise) · `needs-verification` · `scope-exceeded`

## Risques

- **R1** — Toucher par erreur à la session live. Mitigation : builds dans `build-audit-*`
  (ignorés par `.gitignore`), jamais d'install, captures visuelles uniquement dans un
  `kwin_wayland` imbriqué isolé.
- **R2** — Divergence documentation/réalité (couche Rust inexistante). Mitigation : corriger
  la documentation pour qu'elle reflète le code, signaler l'écart comme décision utilisateur.
- **R3** — Saturation du contexte sur une mission longue. Mitigation : ce dossier et ses
  checkpoints.
- **R4** — Mesures faussées par la charge de la session live. Mitigation : relever la
  baseline runtime *avant* tout build, répéter les mesures.

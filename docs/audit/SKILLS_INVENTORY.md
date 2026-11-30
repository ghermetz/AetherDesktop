# Inventaire des compétences (skills) — Aether Desktop

**Date :** 2026-11-30 · **Commit de référence :** `3db8288` · **Branche :** `audit/professionalization`
**Emplacement :** `.agents/skills/<nom>/SKILL.md` (périmètre projet, versionné avec le dépôt)
**Seule source de vérité sur l'origine des skills tiers :** `.agents/UPSTREAM_SKILLS.md`

> Cet inventaire remplace `docs/SKILLS_INVENTORY.md` (inventaire Antigravity du 2026-11-29, conservé pour historique).

---

## 1. Environnement d'agent inspecté (fait vérifié)

| Point | Résultat |
| :--- | :--- |
| Plateforme | ZCode (client desktop). Les skills Antigravity ne sont pas chargeurs ici ; leurs **fichiers** sont en revanche au format standard et ont été réutilisés tels quels. |
| Format supporté | Un répertoire + un `SKILL.md`. Frontmatter `---` en paires plates `clé: valeur` ; clés reconnues : `name`, `description` (≤ 1 024 caractères, tronquée à ~250 pour le déclenchement), `when_to_use`, `license`, `metadata`. Une clé inconnue est ignorée ; `name` ou `description` manquant fait échouer le chargement. |
| Emplacements de découverte (ordre de priorité) | racines configurées explicitement → `~/.zcode/skills` → `~/.agents/skills` → `<dépôt>/.zcode/skills` → `<dépôt>/.agents/skills` → plugins. À nom identique, le premier gagne. |
| Instructions | `<dépôt>/AGENTS.md` (recherché depuis le répertoire courant) et `~/.zcode/AGENTS.md`. Le fichier `.agents/rules/AGENTS.md` du projet **n'est pas** un emplacement chargé automatiquement par ZCode → un `AGENTS.md` racine de 14 lignes renvoie désormais aux règles. |
| Commande d'installation | Aucune dans ZCode : « installer » = copier un répertoire sous une racine de découverte, ou ajouter un marketplace de plugins. |
| Configuration utilisateur | `~/.zcode/cli/config.json` ne contient que `hooks` et `mcp` (aucune racine ni désactivation de skill). |
| Skills préexistants hors projet | Une quarantaine (pack de méthode Aegis, plugins officiels, skills personnels de design, orientés web). Aucun ne couvre Qt/QML, C++, Rust, Wayland/KWin, le packaging Fedora, l'audit sécurité, les tests, le profilage, la refactorisation ou l'accessibilité bureau. Réutilisés par référence : `writing-skills` (méthode de rédaction), `design-system` (architecture de tokens en trois couches), `zcode-guide` (format et découverte). |
| Limitation de session | Au démarrage, l'espace de travail était `/home/ghermetz` : les skills du projet n'étaient pas découverts. Depuis que le répertoire de travail est le dépôt, ils le sont (testé, voir §5). |

---

## 2. Recherche de skills amont de confiance

| Source | Vérification | Décision |
| :--- | :--- | :--- |
| [TheQtCompanyRnD/agent-skills](https://github.com/TheQtCompanyRnD/agent-skills) | Dépôt officiel de The Qt Company Ltd. (organisation `TheQtCompanyRnD`), licence `LicenseRef-Qt-Commercial OR BSD-3-Clause`, 85 commits, confirmé par l'article qt.io du 11/05/2026 de Peter Schneider. Commit épinglé `dce029506599e3a01bd628d106b005b37c17f525` (24/11/2026, plugin 1.8.2). | **8 skills installés** (copie intégrale non modifiée) |
| [Article qt.io « Introducing the QML Coding Skill »](https://www.qt.io/blog/introducing-the-qml-coding-skill-for-agentic-workflows) | Confirme le dépôt et le plugin `qt-development` ; périmètre « Qt 6, Quick 2D ». | Source de vérification |
| [timsonner/agent-skills](https://github.com/timsonner/agent-skills) | Skill GNOME/RDP en conteneur : hors sujet. | Non installé |
| [isac322/kwin-mcp](https://github.com/isac322/kwin-mcp) | Automatisation kiosk : ce n'est pas un skill d'audit ni de développement. | Non installé |
| Répertoires communautaires (AtlasRepo, TokensAnd, LobeHub) | Mainteneur non vérifiable ou simple reconditionnement des skills Qt officiels. | Non installé |
| Marketplace Antigravity | Inaccessible depuis ZCode. L'inventaire du 29/11 indiquait « aucun skill officiel tiers » : **inexact**, le dépôt officiel Qt existe. | Corrigé par le présent inventaire |

Aucun skill officiel n'existe pour Wayland/KWin, le packaging Fedora, la sécurité, l'accessibilité bureau ou la refactorisation : les skills projet sont conservés ou créés pour ces domaines.

---

## 3. Correspondance avec les 15 skills requis par le brief

Principe appliqué (§3.3 du brief) : réutiliser l'existant, installer un skill amont vérifié lorsqu'il existe, ne créer que ce qui n'est couvert nulle part, ne créer aucun doublon. Sept des noms demandés n'ont donc **pas** de répertoire homonyme : leur domaine est possédé par un skill amont ou par un skill projet existant.

| # | Skill requis | Statut | Propriétaire(s) installé(s) | Version |
| :-: | :--- | :--- | :--- | :--- |
| 1 | `qt6-qml-expert` | **INSTALLÉ (amont) + RÉUTILISÉ** | `qt-qml` (règles QML générales) · `qt6-qml-development` (conventions Aether, étendu) | 1.3 · 1.0.0 |
| 2 | `qml-performance-optimization` | **INSTALLÉ (amont) + RÉUTILISÉ/ÉTENDU** | `qt-qml` (section performance), `qt-qml-profiler`, `qt-qml-review` · `desktop-performance` (points chauds Aether, étendu), `qml-animation-design` | 1.3 · 1.1 · 2.0 |
| 3 | `cpp-modernization` | **CRÉÉ + INSTALLÉ** | `cpp-modernization` · revue : `qt-cpp-review` | 1.0 · 3.1 |
| 4 | `rust-performance-engineering` | **RÉUTILISÉ (ÉTENDU)** | `rust-system-services` | 1.0.0 |
| 5 | `wayland-kwin-expert` | **RÉUTILISÉ** | `wayland-development` · `kwin-integration` | 1.0.0 |
| 6 | `linux-desktop-architecture` | **RÉUTILISÉ (ÉTENDU)** | `linux-dbus-system` · `desktop-shell-design` · `kde-frameworks` | 1.0.0 |
| 7 | `premium-ui-ux-design` | **CRÉÉ + INSTALLÉ** | `premium-ui-ux-design` · `qt-ui-design` | 1.0 · 1.1 |
| 8 | `glassmorphism-design-system` | **CRÉÉ** | `glassmorphism-design-system` | 1.0 |
| 9 | `design-system-engineering` | **CRÉÉ** | `design-system-engineering` | 1.0 |
| 10 | `fedora-linux-packaging` | **RÉUTILISÉ (ÉTENDU) + INSTALLÉ** | `fedora-packaging` · `qt-cmake-project` (build CMake/Qt) | 1.0.0 · 1.0.1 |
| 11 | `software-security-audit` | **RÉUTILISÉ (ÉTENDU)** | `desktop-security-testing` | 1.0.0 |
| 12 | `software-quality-testing` | **CRÉÉ + INSTALLÉ** | `software-quality-testing` · `qt-qml-test`, `qt-qml-test-run` | 1.0 · 1.0 |
| 13 | `linux-performance-profiling` | **RÉUTILISÉ (ÉTENDU) + INSTALLÉ** | `desktop-performance` (protocole perf/PSS/valgrind/strace) · `qt-qml-profiler` | — · 1.1 |
| 14 | `software-refactoring-expert` | **CRÉÉ** | `software-refactoring-expert` | 1.0 |
| 15 | `accessibility-desktop` | **RÉUTILISÉ (ÉTENDU) + INSTALLÉ** | `linux-desktop-ux` (mécanique a11y, contrastes mesurés) · `qt-ui-design` (WCAG 2.2) | 1.0.0 · 1.1 |

**Bilan :** 26 skills dans `.agents/skills/` — **8 installés** depuis le dépôt amont officiel, **6 créés**, **12 réutilisés** (dont 8 étendus avec des faits vérifiés du projet), **0 doublon créé**.

---

## 4. Inventaire complet

### 4.1 Installés depuis l'amont (non modifiés)

| Skill | Version | Chemin | Compatibilité ZCode | Validation |
| :--- | :-: | :--- | :--- | :--- |
| `qt-qml` | 1.3 | `.agents/skills/qt-qml/` | Charge (clés `compatibility`, `disable-model-invocation`, `metadata` : ignorées ou reconnues) | Chargé par le Skill tool ; 3 fichiers identiques au clone |
| `qt-qml-review` | 2.0 | `.agents/skills/qt-qml-review/` | Charge | Linter exécuté sur le code : 523 trouvailles / 31 règles |
| `qt-cpp-review` | 3.1 | `.agents/skills/qt-cpp-review/` | Charge (`argument-hint` ignorée) | Linter exécuté : 36 trouvailles / 8 règles ; `clang-tidy`/`clazy` absents sur l'hôte |
| `qt-qml-profiler` | 1.1 | `.agents/skills/qt-qml-profiler/` | Charge | Fichiers vérifiés ; exécution à faire en `kwin_wayland` imbriqué |
| `qt-qml-test` | 1.0 | `.agents/skills/qt-qml-test/` | Charge | Fichiers vérifiés ; non exercé |
| `qt-qml-test-run` | 1.0 | `.agents/skills/qt-qml-test-run/` | Charge | Fichiers vérifiés ; non exercé |
| `qt-ui-design` | 1.1 | `.agents/skills/qt-ui-design/` | Charge | Fichiers vérifiés ; non exercé |
| `qt-cmake-project` | 1.0.1 | `.agents/skills/qt-cmake-project/` | Charge | Fichiers vérifiés ; non exercé |

### 4.2 Créés pour le projet

| Skill | Version | Chemin | Contenu spécifique | Validation |
| :--- | :-: | :--- | :--- | :--- |
| `cpp-modernization` | 1.0 | `.agents/skills/cpp-modernization/` | Contraintes de compilation réelles (`-fno-exceptions`, `QT_NO_KEYWORDS`, `QT_NO_CAST_FROM_ASCII`…), idiome de propriété, règles `QProcess`, travail bloquant, API QML | Chargé par le Skill tool ; chaque règle appuyée par une ligne de code du projet |
| `premium-ui-ux-design` | 1.0 | `.agents/skills/premium-ui-ux-design/` | Identité Aether, 7 règles produit, règles des surfaces layer-shell, protocole de revue, anti-patterns constatés | Structure validée ; déclenchement **à vérifier** (§6) |
| `glassmorphism-design-system` | 1.0 | `.agents/skills/glassmorphism-design-system/` | Fonctionnement réel du flou (KWin via `GlassBlur`), opacités cibles par rôle, coût GPU, modèle de couches | Structure validée ; valeurs d'opacité **à valider visuellement** |
| `design-system-engineering` | 1.0 | `.agents/skills/design-system-engineering/` | État réel des tokens, 8 règles, style Quick Controls non configuré, polices absentes, procédure d'ajout de token | Structure validée |
| `software-quality-testing` | 1.0 | `.agents/skills/software-quality-testing/` | Enveloppe de sécurité (session live), baseline chiffrée, pyramide de tests, recette `kwin_wayland` imbriqué (options vérifiées par `--help`) | Structure validée ; capture d'écran **à confirmer** lors de l'audit visuel |
| `software-refactoring-expert` | 1.0 | `.agents/skills/software-refactoring-expert/` | Clôture de compatibilité (contrats publics), duplications et code mort vérifiés, méthode en 7 étapes, mesures | Structure validée |

### 4.3 Réutilisés (skills projet du 29/11)

| Skill | Version | Étendu le 30/11 | Apports vérifiés |
| :--- | :-: | :--- | :--- |
| `qt6-qml-development` | 1.0.0 | oui | Lint via la cible de build, propriétés de contexte, style Controls, chemin QML chargé, `TypeError` de `setSearchQuery()` |
| `desktop-performance` | 1.0.0 | oui | Tableau de mesures (CPU, PSS, perf, massif, QSG, strace, GPU), baseline live, 6 points chauds du code |
| `linux-desktop-ux` | 1.0.0 | oui | État a11y mesuré, item cliquable en 3 parties, interactivité clavier, contraste calculé (3,68:1 / 2,54:1), `orca` présent |
| `desktop-security-testing` | 1.0.0 | oui | 8 règles de sécurité des sous-processus + liste de contrôle |
| `rust-system-services` | 1.0.0 | oui | Constat « aucun code Rust », `cargo clippy` non fonctionnel, allocations, paniques, hygiène async, cycle de vie |
| `linux-dbus-system` | 1.0.0 | oui | Lien `zbus` mort corrigé |
| `fedora-packaging` | 1.0.0 | oui | Faits de packaging : rien de empaqueté, binaires dépendants de l'arbre de build, jeu de fichiers, parité install/désinstall |
| `desktop-shell-design` | 1.0.0 | oui | État réel : le dock possède les notifications, tray et `org.aether.Shell` ; `aether-panel` inutilisé |
| `wayland-development` | 1.0.0 | non | — (voir §6) |
| `kwin-integration` | 1.0.0 | non | — (voir §6) |
| `qml-animation-design` | 1.0.0 | non | — (voir §6) |
| `kde-frameworks` | 1.0.0 | non | Référence ; Kirigami/KConfig/KIO ne sont pas utilisés par le code actuel |

---

## 5. Validation (résultats)

| Contrôle | Méthode | Résultat |
| :--- | :--- | :--- |
| Frontmatter des 26 skills | Script Python reproduisant les règles ZCode (`name` = répertoire, `description` présente et ≤ 1 024 caractères) | **26/26 valides** (descriptions de 139 à 477 caractères) |
| Découverte réelle | Skill tool sur `qt-qml` (amont) puis `cpp-modernization` (créé) | **Chargés tous deux** depuis `<dépôt>/.agents/skills/` |
| Intégrité des copies amont | `diff -r` clone ↔ copie, puis empreinte d'arbre par skill | **8/8 identiques** (empreintes dans `.agents/UPSTREAM_SKILLS.md`) |
| Sécurité des scripts amont | Revue de chaque `SKILL.md` (en-tête, sommaire) et balayage des scripts (réseau, exec dynamique, écriture) | Aucun accès réseau, aucune écriture ; sous-processus limités à `git`, `qtpaths`/`qmllint`, `clang-tidy`/`clazy` |
| Usage réel des outils amont | Linters QML et C++ exécutés depuis leur emplacement installé sur 22 fichiers QML et 33 fichiers C++ | QML : 523 trouvailles / 31 règles ; C++ : 36 / 8 ; 1 défaut fonctionnel révélé (`SettingsWindow.qml:1468`) |
| Liens officiels | Requête HTTP sur 35 URL citées | 31 OK ; **4 mortes corrigées** (3 dans les skills créés, 1 citée par deux skills existants) |
| Cohérence | Recherche des liens morts restants dans `.agents/` | Aucune |

Commande de revalidation du frontmatter : voir `docs/audit/SKILLS_INVENTORY.md` (§7, bloc reproductible).

---

## 6. Limites et points non résolus

1. **Déclenchement des 6 skills créés : `needs-verification`.** La structure, le chargement et la découverte sont prouvés ; le comportement (le skill est-il invoqué pour une demande positive, et non pour une demande voisine négative ?) n'a pas été testé sur des scénarios représentatifs. Test proposé, dans une session ouverte sur le dépôt : (a) « ajoute un curseur dans les paramètres » → doit charger `design-system-engineering` ou `premium-ui-ux-design` ; (b) « corrige ce warning C++ » → `cpp-modernization` ; (c) « explique ce qu'est un layer-shell » (question sans code) → aucun skill projet.
2. **Trois skills non étendus** contiennent des affirmations propres à un matériel donné (`HDMI-A-1` et `HDMI-A-2`, « 1920×1080 ») qui ne correspondent pas à l'état actuel du poste (sortie `HDMI-A-2` seule active) : `wayland-development`, `kwin-integration`, `qml-animation-design`. À vérifier avant usage.
3. **`cargo clippy` non fonctionnel** sur l'hôte (`cargo-clippy` absent de la chaîne par défaut) alors que `docs/DEPENDENCIES.md` et le skill Rust le déclarent installé. Correction proposée : `rustup component add clippy` (action utilisateur).
4. **Polices de tokens absentes** (`Inter`, `JetBrains Mono` non installées ; paquets `rsms-inter-fonts` et `jetbrains-mono-fonts` disponibles) — décision design à prendre avec l'audit visuel.
5. **Quatre skills amont non exercés** (`qt-qml-profiler`, `qt-qml-test`, `qt-qml-test-run`, `qt-ui-design`, `qt-cmake-project`) : installés et vérifiés statiquement, leur exécution interviendra dans les phases performance et tests.
6. Les skills amont supposent un environnement de développement quelconque : les règles du projet (jamais contre la session live, builds dans `build-audit-*`) priment et sont rappelées dans `.agents/UPSTREAM_SKILLS.md`.

---

## 7. Reproduire les vérifications

```bash
# Frontmatter de tous les skills (règles ZCode)
python3 - <<'PY'
import os, re
root = '.agents/skills'; bad = 0
for d in sorted(os.listdir(root)):
    p = f'{root}/{d}/SKILL.md'
    if not os.path.isfile(p): print('MISSING', d); bad += 1; continue
    t = open(p, encoding='utf-8').read()
    fm = t[3:t.find('\n---', 3)]
    name = re.search(r'^name:\s*(\S+)', fm, re.M)
    desc = re.search(r'^description:\s*>-?\n((?:[ \t]+.*\n?)+)', fm, re.M)
    n = name.group(1) if name else ''
    dl = len(' '.join(l.strip() for l in desc.group(1).splitlines())) if desc else 0
    ok = n == d and 0 < dl <= 1024
    bad += 0 if ok else 1
    print(f'{d:28} {"ok" if ok else "INVALID":8} desc={dl}')
print('RESULT:', 'ALL VALID' if not bad else f'{bad} PROBLEM(S)')
PY

# Intégrité des copies amont (à comparer aux empreintes de .agents/UPSTREAM_SKILLS.md)
for s in qt-qml qt-qml-review qt-cpp-review qt-qml-profiler qt-qml-test qt-qml-test-run qt-ui-design qt-cmake-project; do
  find ".agents/skills/$s" -type f -printf '%P\0' | sort -z | xargs -0 -I{} sha256sum ".agents/skills/$s/{}" | sha256sum | cut -c1-16 | sed "s/^/$s /"
done

# Linters amont
git ls-files -- '*.qml' | xargs python3 .agents/skills/qt-qml-review/references/lint-scripts/qt_qml_lint.py --summary \
    --qmllint=/usr/sbin/qmllint-qt6 --qmllint-args="-I $PWD/build-audit-<nom>/qml"
git ls-files -- '*.cpp' '*.h' | xargs python3 .agents/skills/qt-cpp-review/references/lint-scripts/qt_review_lint.py --summary
```

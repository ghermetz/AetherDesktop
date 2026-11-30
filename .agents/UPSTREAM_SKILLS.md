# Compétences (skills) tierces vendored — provenance et licence

Ce fichier documente les skills copiés tels quels depuis un dépôt tiers dans
`.agents/skills/`. Il est la seule source de vérité sur leur origine ; ne pas le
supprimer tant que ces répertoires existent.

## Source

| Champ | Valeur |
|:---|:---|
| Dépôt amont | <https://github.com/TheQtCompanyRnD/agent-skills> |
| Organisation | TheQtCompanyRnD (The Qt Company Ltd.) — dépôt officiel, confirmé par l'article <https://www.qt.io/blog/introducing-the-qml-coding-skill-for-agentic-workflows> |
| Commit épinglé | `dce029506599e3a01bd628d106b005b37c17f525` (2026-11-24, « Bump plugin version to 1.8.2 ») |
| Licence amont | `LicenseRef-Qt-Commercial OR BSD-3-Clause`, Copyright (c) 2026, The Qt Company Ltd. (texte intégral ci-dessous) |
| Date d'installation | 2026-11-30 |
| Méthode | Copie intégrale et **non modifiée** de `skills/<nom>/` (méthode « manual install » documentée par l'amont pour un périmètre projet), vérifiée par `diff -r` contre le clone |

## Skills installés

| Skill | Version amont | Catégorie | Rôle |
|:---|:-:|:---|:---|
| `qt-qml` | 1.3 | conceptual | Bonnes pratiques QML (écriture, correction, refactorisation, performance) |
| `qt-qml-review` | 2.0 | review | Revue QML en lecture seule : linter déterministe (48+ règles) puis analyse |
| `qt-cpp-review` | 3.1 | review | Revue C++/Qt en lecture seule : linter (60+ règles), clang-tidy/clazy si présents |
| `qt-qml-profiler` | 1.1 | tool | Profilage `qmlprofiler` et analyse des hotspots |
| `qt-qml-test` | 1.0 | process | Génération de cas de test Qt Quick Test |
| `qt-qml-test-run` | 1.0 | tool | Construction/exécution des tests Quick Test et rapport |
| `qt-ui-design` | 1.1 | conceptual | Conception et audit d'interfaces Qt/QML, accessibilité WCAG 2.2 |
| `qt-cmake-project` | 1.0.1 | conceptual | Projets Qt 6 / CMake, modules QML, ressources |

Empreinte de chaque arbre (sha256 calculé sur la liste triée des sha256 des
fichiers du répertoire) — permet de détecter toute dérive par rapport à l'amont :

```
qt-qml               a8e0aa69625a47c0
qt-qml-review        eb7f3400ca036963
qt-cpp-review        edcc7256719f9add
qt-qml-profiler      96d8c47e9779f86c
qt-qml-test          6cf03bf40a1a1748
qt-qml-test-run      e9577ba668a8964e
qt-ui-design         946b6c2747ec0bdc
qt-cmake-project     ce2fb8a7cdbb6413
```

Recalcul : `find .agents/skills/<nom> -type f -printf '%P\0' | sort -z | xargs -0 -I{} sha256sum .agents/skills/<nom>/{} | sha256sum`

## Vérifications effectuées avant installation

- Format : répertoire + `SKILL.md`, frontmatter `name`/`description` (standard Agent Skills) ;
  compatible avec la découverte ZCode (clés `compatibility`, `disable-model-invocation`,
  `argument-hint` non reconnues et donc ignorées).
- Contenu : lecture des en-têtes, sommaire et scripts de chaque skill. Aucun accès réseau,
  aucune exécution dynamique, aucune écriture de fichier. Les seuls sous-processus invoqués
  sont `git`, les outils Qt (`qtpaths`, `qmllint`) et `clang-tidy`/`clazy` lorsqu'ils sont installés.

## Règles d'usage dans Aether

- Ces skills sont génériques : ils supposent un environnement de développement quelconque.
  Les règles du projet (`.agents/rules/AGENTS.md`) priment — en particulier ne jamais lancer
  de binaire Aether contre la session live, et construire uniquement dans des répertoires
  `build-audit-*`.
- Sur Fedora, les outils Qt sont suffixés (`qmllint-qt6`, `qmlprofiler-qt6`) ; vérifier le
  chemin utilisé par un script avant de conclure à un outil « absent ».
- Ne pas modifier ces répertoires. Pour mettre à jour : épingler un nouveau commit amont,
  refaire la revue des fichiers, recopier, mettre à jour ce tableau.

## Licence amont (texte intégral de `LICENSE`)

```
LicenseRef-Qt-Commercial OR BSD-3-Clause

Copyright (c) 2026, The Qt Company Ltd.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

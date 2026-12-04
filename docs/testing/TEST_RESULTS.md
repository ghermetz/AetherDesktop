# Résultats de tests — Aether Desktop

**Date :** 2026-11-30 · Stratégie : `TEST_STRATEGY.md`. Règle : aucun test désactivé, aucun avertissement masqué.

---

## 1. État de référence (commit `3db8288`, build propre dans `build-audit-baseline/`)

| Test | Résultat | Durée | Détail |
| :--- | :--- | ---: | :--- |
| `appstreamtest` | Réussi | 0,01 s | passe trivialement : aucun fichier metainfo à vérifier |
| `tst_design_system` (Qt Quick Test) | Réussi | 0,15 s | 5 cas : modes de thème, synchronisation des réglages, mouvement réduit, instanciation de 4 contrôles, résolution d'exécutables |
| `tst_shell_controllers` (Qt Test) | Réussi | 0,11 s | 6 cas : persistance et bornage, logo du dock, résolution d'exécutables, filtrage du modèle, script KWin, 3 parseurs |
| **`ctest` (total)** | **3/3 — 100 %** | **0,28 s** | 0 échec |

| Contrôle statique | Résultat |
| :--- | :--- |
| Compilation (Release, sans ccache) | 0 avertissement |
| `ninja all_qmllint` | 1 734 avertissements, 0 erreur (n'appartient pas à la cible `all`) |
| Linter amont QML (`qt-qml-review`) | 523 trouvailles / 31 règles, 0 erreur |
| Linter amont C++ (`qt-cpp-review`) | 36 trouvailles / 8 règles, 0 erreur |
| `desktop-file-validate` | 4 fichiers : 3 OK ; `aether.desktop` : faux positif sur `DesktopNames` (clé utilisée par `plasma.desktop`) |

## 2. Démarrage de chaque binaire dans le compositeur isolé (non couvert par `ctest`)

| Binaire | Démarré | Avertissement QML / `TypeError` sur stderr | Première image |
| :--- | :--- | :--- | ---: |
| `aether-wallpaper` | oui | aucun | 0,14 s |
| `aether-dock --exclusive` | oui | aucun (hors message du portail : `app_id` vide) | 0,32 s |
| `aether-launcher` | oui | aucun | 0,27 s |
| `aether-control-panel` (7 pages) | oui | aucun | 0,32 s |
| `aether-snap-layouts` | oui | aucun | — |
| `aether-settings` (12 pages) | oui | aucun | 0,36 s |
| `aether-store` | oui | aucun | 0,28 s |
| `aether-gallery` | oui | aucun | 0,20 s |

36 captures (sombre, clair, contraste élevé, 150 %) produites sans incident ; aucun processus résiduel après chaque passe ; session live intacte.

## 3. Défauts détectés par l'outillage, non couverts par un test

| Défaut | Détecté par | Test de non-régression à ajouter |
| :--- | :--- | :--- |
| `SettingsWindow.qml:1468` appelle une méthode inexistante | qmllint (`missing-property`) | cas Quick Test : saisir dans la recherche des Paramètres |
| Recherche DNF sans résultat | lecture du code | test unitaire du parseur sur une sortie réelle de `dnf5` |
| `Hidden=true` utilisateur ignoré | lecture du code | test unitaire avec deux fichiers `.desktop` de même identifiant |
| Applications épinglées : premier jeton d'`Exec` seulement | lecture du code | test unitaire de l'analyseur `.desktop` |

## 4. Résultats après correction (commit `0b0c73f`, 30/11)

**Build :** 0 avertissement. **`ctest` : 3/3 — 17 cas** (11 à la référence). `ninja all_qmllint` : 1 750 (les 16 de plus sont des types du projet non résolus par le linter, voir `REFACTORING_REPORT.md`). Linter amont QML : 521 (−2 ; le chiffre noté le 30/11, 519, avait été pris avant les deux dernières retouches). Linter amont C++ : 39 (+3, tous dans les ajouts).

| Test | Ajouté pour | Résultat |
| :--- | :--- | :--- |
| `TestShellControllers::testUtilityProcessPatternMatchesOnlyTheUtility` | motif `pkill` ancré (S2) | Réussi |
| `TestShellControllers::testSettingsBoundValuesReadFromTheFile` | bornes à la lecture (S6) | Réussi |
| `TestShellControllers::testStoreBackendValidatesRepositoryInput` | validation des dépôts (S3) | Réussi |
| `TestShellControllers::testThemeIconProviderFlattensToTheRequestedColor` | icônes monochromes | Réussi |
| `DesignSystemTests.test_text_stays_readable_on_accent_and_danger` | contrastes ≥ 4,5:1 dans les 3 thèmes | Réussi |
| `DesignSystemTests.test_confirm_dialog_opens_and_runs_the_action_only_when_confirmed` | dialogue de confirmation (T03) | Réussi |

**Tests hors `ctest` menés pour cette passe :**

| Vérification | Résultat |
| :--- | :--- |
| Relocalisation : build dans un arbre temporaire, install sous `/tmp/aether-prefix-test`, arbre de build renommé, lancement des 8 binaires installés dans le compositeur isolé | **8/8 démarrent et rendent** (1re image 0,15–0,45 s, 0 erreur de chargement). Avant la correction : 0/8 |
| Boucle de supervision isolée avec un faux dock qui meurt immédiatement | relances à 0,51 / 1,52 / 3,53 / 7,54 s (attendu : 0,5 / 1,5 / 3,5 / 7,5) |
| 10 scénarios de lancement (thème sombre, clair, contraste élevé) sur l'arbre corrigé | 10/10 captures, **0 message d'exécution** (ni avertissement QML, ni `TypeError`) |
| `bash -n` sur les 5 scripts ; `desktop-file-validate` sur les 6 fichiers `.desktop` | OK (1 indication facultative de catégorie sur la logithèque) |
| Session live après chaque passe | 1 compositeur, 1 dock, `~/.config/aether/` non modifié |

**Échecs rencontrés et corrigés pendant le développement** (aucun ne subsiste) : `Text.implicitWidth` en lecture seule dans le dialogue ; `QStringLiteral` sur un littéral de caractère ; `QImage::fill` sans surcharge de rectangle ; ressource d'icônes non résolue (`qrc:` → `:/`) ; double `#` dans l'URL du fournisseur d'icônes ; chemin d'installation `Aether.Dock` au lieu de `Aether/Dock`.

---

## 5. Re-vérification du 2026-12-04 (commit `0b56749`)

Arbre commité seul (dépôt de travail temporaire, sans les modifications non commitées) et arbre de travail : mêmes résultats.

| Vérification | Résultat |
| :--- | :--- |
| Configuration et compilation propres (Release, sans `ccache`, 16 threads) | 28,6 s · **0 avertissement**, 0 erreur |
| `ctest` | **4/4** — `appstreamtest`, `tst_design_system` (7 cas), `tst_shell_controllers` (10 cas), **`tst_components` (3 cas, nouveau)** |
| `ninja all_qmllint` | 1 758 (+8 depuis `0b0c73f`, tous dans la zone de notification du dock, ajoutée après l'audit) |
| Linter amont QML | 525 / 29 règles (+4, même origine) |
| Linter amont C++ | 40 / 10 règles (+1 : liste d'éléments de notification non bornée, même origine) |
| Dix scénarios de lancement (sombre, clair, contraste élevé), compositeur isolé, bus de session privé | 10/10 captures, **0 message d'exécution** |
| Installation dans un préfixe temporaire, arbre de compilation renommé | **8/8 binaires** démarrent et rendent (1re image 0,14–0,45 s) |

**Incident de procédure.** La première passe des dix scénarios s'est faite sans bus de session privé : les instances de test ont utilisé le bus de la session réelle, contrairement au protocole de `TEST_STRATEGY.md` §4. Vérifié après coup : aucun effet observé — le dock réel a conservé ses noms D-Bus, aucune capture ni demande d'autorisation dans le journal du compositeur réel, configuration restée dans les répertoires temporaires ; au démarrage ces instances ne font que des lectures sur le bus. La passe a été refaite avec `dbus-run-session` (détail : `docs/audit/POST_AUDIT_REVIEW.md` §7).

---

## 6. Ce que la suite ne couvre pas

Intégration compositeur, D-Bus, interface : aucun test automatisé n'existe à la référence ; seuls les lancements manuels en compositeur isolé (§2) les approchent. `SystemTrayBackend`, `WindowTrackerModel` et `SystemInfoHelper` (≈ 1 500 lignes) n'ont aucun test.

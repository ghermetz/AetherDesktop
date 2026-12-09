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

## 6. Vérification du 2026-12-05 (commit `e587733`)

### 6.1 Machine de développement (Fedora 45)

| Vérification | Résultat |
| :--- | :--- |
| Arbre commité seul, arbre de compilation neuf (Release, pendant une compilation en conteneur) | 33,9 s · **0 avertissement**, 0 erreur |
| `ctest` | **4/4** — les 20 cas du 04/12, plus `appstreamtest` |
| `ninja all_qmllint` | 1 758 (inchangé) |
| Linter amont QML | 523 / 29 (−2 : deux `var` de moins dans le test modifié) |
| Linter amont C++ | 40 / 10 (inchangé) |
| Boucle de reprise du script de session, sans `awk` dans `PATH` (dock factice qui s'arrête avec le code 3) | nouveau script : 7 lancements en 30 s, intervalles 0,51 · 1,0 · 2,0 · 4,0 · 8,0 · 8,0 s ; script de `eef0b78` : **528 relances en 3 s** |
| Dock qui se termine par le code 0, puis par le code 143 | une seule exécution dans chaque cas, la boucle se termine sans relance |
| Fanion de rechargement présent | relance immédiate et sans message, délai remis à 0,5 s (intervalles alternés 0,0 · 0,5 s) |
| Icône de notification forgée (S5) | dock de `62d6f0e` : absent de la capture prise 7 s après son lancement ; dock corrigé : affiché, avec l'icône de repli (`docs/audit/POST_AUDIT_REVIEW.md` §3) |

La boucle de reprise a été exercée sur une copie du script dont tous les chemins étaient redirigés vers un répertoire temporaire, avec pour seuls programmes accessibles le shell et quatre outils GNU.

### 6.2 Autres distributions (conteneurs, arbre `e587733` exporté par `git archive`)

| Distribution | Qt · ECM · KF6 WindowSystem · KWin (développement) · LayerShellQt | Compilation | `ctest` | Installation dans un préfixe | Shell lancé sur un KWin de test |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Ubuntu 26.04.1 LTS | 6.10.2 · 6.24.0 · 6.24.0 · 6.6.7 · 6.6.4 | 0 avertissement | **3/3** | `lib`, 10 `qmldir`, 2 liens de greffons conservés | fond d'écran, dock et lanceur en exécution, 0 erreur de chargement |
| Arch Linux (05/12/2026) | 6.12.1 · 6.32.0 · 6.32.0 · 6.8.3 · 6.8.3 | 0 avertissement | **3/3** | `lib`, idem | idem |
| openSUSE Tumbleweed (05/12/2026) | 6.12.1 · 6.32.0 · 6.32.0 · 6.8.3 · 6.8.3 | 0 avertissement | **3/3** | `lib64`, idem | idem |
| Debian 13 | 6.8.2 · 6.13.0 · 6.13.0 · 6.3.6 · 6.3.4 | **échoue** : `LayerShellQt::Window::setScreen` absent (3 erreurs, 116 avertissements) | 1/3 | — | — |

- **« Shell lancé »** : les binaires et leurs bibliothèques sont ceux de la distribution (compilés dans son image officielle) ; le compositeur est celui de la machine de test (KWin 6.8.3, sortie virtuelle, bus de session privé), atteint par son connecteur Wayland. Sans GPU dans le conteneur, le rendu est logiciel : 7 images du dock en 11 s, 31 à 33 pour le lanceur. Une capture par distribution, les journaux des conteneurs et les scripts de vérification sont conservés hors dépôt, dans les arbres de compilation ignorés (`build-audit-final/clients/`, `build-audit-baseline/audit-logs/`).
- **3 tests et non 4** : `appstreamtest` n'est créé que là où AppStream est installé.
- Paquets, commandes d'installation, programmes que la session appelle et ce qui n'a pas été testé : `docs/INSTALLATION.md`.

---

## 7. Ce que la suite ne couvre pas

Intégration compositeur, D-Bus, interface : aucun test automatisé n'existe à la référence ; seuls les lancements manuels en compositeur isolé (§2, §6, §8) les approchent. Aucun test ne démarre une session depuis un gestionnaire de connexion : hors de la machine Fedora, cela n'a pas été vérifié. `SystemTrayBackend`, `WindowTrackerModel` et `SystemInfoHelper` (≈ 1 500 lignes) n'ont aucun test. Le comportement à deux écrans (§8.2) n'est couvert que par un scénario hors `ctest`, où le clic n'est pas simulé : la barre y est un pilote qui appelle le contrôleur.

---

## 8. Vérification du 2026-12-07 (commits `6d5dcfb`, `82adf9e`)

### 8.1 Arbre committé seul

Le correctif a été écrit, compilé et testé dans un clone temporaire de `6d5dcfb`, puis appliqué à l'index et à la copie de travail du dépôt : l'arbre du commit `82adf9e` a le même identifiant que celui qui a été compilé. (La copie de travail contient vingt chemins de travail non commité d'un autre outil ; ils n'ont été ni compilés ni installés.)

| Vérification | Résultat |
| :--- | :--- |
| Release (Ninja), arborescence de compilation neuve | **0 avertissement**, 0 erreur |
| `ctest` | **4/4** ; `tst_shell_controllers` : 12 fonctions, dont les 2 nouvelles |
| Linter amont C++ (les 6 fichiers modifiés) | 8 constats, tous antérieurs (6 `qBound`, 1 `length()`, 1 URL `http` d'un test) ; **aucun nouveau** |

L'arbre qui servira à l'installation est conservé : `build-audit-screens/src/` (clone propre de `0bd7f6c`, code identique à `82adf9e`), compilé dans son sous-répertoire `build` — l'emplacement que le script d'installation attend par défaut. Compilé et testé de nouveau là : 0 avertissement, 4/4, puis le scénario du §8.2 à 14/14. Les exécutables gardent en dernier repli le chemin de compilation : c'est pourquoi l'installation ne part pas d'un arbre de `/tmp`.

### 8.2 Deux écrans dans un compositeur isolé

**Défaut signalé par l'utilisateur :** le bouton Démarrer de l'écran secondaire ouvrait le menu sur l'écran principal. **Cause :** ni le lanceur, ni le panneau de configuration, ni le sélecteur de disposition ne désignaient leur écran, et une surface layer-shell qui n'en désigne pas va sur l'écran principal.

**Méthode.** KWin 6.8 virtuel à deux sorties (`Virtual-0` et `Virtual-1`, 1920 × 1080 chacune) dans la recette du §4 de `TEST_STRATEGY.md`. Le dock et les utilitaires viennent d'une installation provisoire de l'arbre testé (`cmake --install --prefix <répertoire>`). Un pilote compilé hors dépôt, placé à côté d'eux, joue le rôle d'une barre : il construit le vrai `DockController` sur un écran nommé et appelle le même point d'entrée que `DockWindow.qml`. Le placement est lu dans le compositeur (script KWin), les arguments des processus par `pgrep -a`.

| # | Action | Attendu, et observé |
| :-: | :--- | :--- |
| 1 | Bouton Démarrer de l'écran 2 | processus `--screen Virtual-1`, fenêtre sur `Virtual-1` |
| 2 | Même bouton, menu ouvert | fermé |
| 3 | Bouton Démarrer de l'écran 1 | processus `--screen Virtual-0`, fenêtre sur `Virtual-0` |
| 4 | Menu ouvert sur l'écran 1, bouton Démarrer de l'écran 2 | l'ancien est fermé, le menu s'ouvre sur `Virtual-1` |
| 5 | Lancé sans argument, comme un raccourci clavier | ouvert sur l'écran actif de KWin (`Virtual-1` à ce moment) |
| 6 | … puis bouton Démarrer de l'écran qui le montre | fermé |
| 7 | … puis bouton Démarrer de l'autre écran | fermé, comme avant le correctif |
| 7b | … puis le même bouton une seconde fois | ouvert sur cet écran |
| 8 | `toggleLauncher()` du dock par D-Bus (`Meta` seule), écran actif `Virtual-0` | processus `--screen Virtual-0`, fenêtre sur `Virtual-0` |
| 9 | Même appel | fermé |
| 10 | Panneau de configuration demandé depuis l'écran 2 (page 2) | processus `--page=2 --screen Virtual-1`, fenêtre sur `Virtual-1` |
| 11 | Même bouton | fermé |
| 12 | Sélecteur de disposition demandé depuis l'écran 2 | processus `--screen Virtual-1`, fenêtre sur `Virtual-1` |
| 13 | Même bouton | fermé |

**Résultat : 14/14, cinq passages** : trois depuis le premier arbre de vérification (le dernier sur les sources définitives), deux depuis l'arbre conservé pour l'installation. Deux captures regardées : menu en bas à gauche du deuxième écran, panneau à droite du deuxième écran, rien sur le premier. Avant et après chaque passage : même dock et même KWin dans la session réelle, montage du portail de documents présent, aucun processus ni connecteur de test restant.

**Sonde — arrêt d'un processus.** Un `pkill -f` par motif, lancé juste avant une nouvelle instance du même programme, tue cette instance : 6 fois sur 6. Le signal envoyé au seul identifiant connu la laisse vivre : 6 fois sur 6. D'où l'arrêt par identifiant dans le dock.

**Ce que ce scénario a attrapé avant le commit.** Deux défauts du correctif lui-même, que les tests unitaires ne voyaient pas. La lecture de `--screen` sautait le premier élément de la liste : convention correcte pour une ligne de commande complète, fausse pour les arguments que le dock transmet, si bien que le menu ouvert sur l'autre écran était fermé au lieu d'être déplacé (le panneau, dont un autre argument précède, était épargné) — d'où le test « ce qu'une barre demande se relit ». Et l'arrêt par motif rattrapait la nouvelle instance.

## 9. Bouton Démarrer et menu des icônes de notification (2026-12-09)

Exécuté, `QT_QPA_PLATFORM=offscreen`, `build-audit-resume/` : 4 suites sur 4 réussies, dont 4 cas nouveaux dans `tst_shell_controllers` (basculement avec exécutable factice, course « le lanceur se ferme avant le relâchement », appui consommé une fois, ancrage du menu). Mutation : sans le correctif, deux cas échouent.

**Non exécuté** : le clic réel sur le bouton Démarrer et l'ouverture du menu d'une icône de notification dans un compositeur (pas d'injection d'entrées disponible ici). À vérifier sur la session.

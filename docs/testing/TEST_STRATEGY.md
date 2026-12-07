# Stratégie de tests — Aether Desktop

**Date :** 2026-11-30 · Remplace `docs/TESTING_STRATEGY.md` (conservé pour historique).
**Principe :** mesurer, ne jamais masquer. Un test échoué, un avertissement nouveau ou un lint ignoré se rapporte tel quel — jamais désactivé pour obtenir un rapport vert.

---

## 1. Enveloppe de sécurité (absolue)

Le poste de développement exécute **la session Aether elle-même** depuis `/usr/local/bin/aether-*`, dont les binaires chargent leur QML depuis le répertoire `build/qml` du développeur.

1. Ne jamais exécuter `/usr/local/bin/aether-*`, `build/bin/aether-*`, ni `cmake --install`. Ne jamais construire dans `build/`.
2. Construire et exécuter uniquement depuis `build-audit-<nom>/bin/` (ignoré par `.gitignore`).
3. Ne jamais lancer un binaire de shell contre l'affichage Wayland de l'utilisateur : tests unitaires avec `-platform offscreen`, vérification visuelle dans un `kwin_wayland` virtuel (§4).
4. `QStandardPaths::setTestModeEnabled(true)` avant toute instance de `AetherSettings`, pour ne jamais toucher `~/.config/aether/aetherrc`.
5. Aucune installation de paquet, aucune commande privilégiée, aucune modification de `/usr`, `/etc`, de la session de connexion ou de SELinux sans autorisation explicite.

---

## 2. Pyramide de tests

| Niveau | Outil | Ce qu'il prouve | État |
| :-: | :--- | :--- | :--- |
| 1 Statique | avertissements GCC (jeu ECM), `ninja all_qmllint`, linters amont | le code respecte les règles | en place ; lint non rattaché au build par défaut |
| 2 Unitaires | Qt Test (`QTEST_MAIN`) | logique pure : parseurs, générateur de script, bornage, analyse d'`Exec` | 6 cas ; 3 fichiers non couverts |
| 3 Composants | Qt Quick Test (`TestCase`) | instanciation, tokens, interactions `mouseClick`/`keyClick` | 5 cas ; couvre 4 contrôles sur 6 |
| 4 Intégration hors écran | `QT_QPA_PLATFORM=offscreen` | chaque binaire démarre, stderr vide | **absent** |
| 5 Intégration compositeur | `kwin_wayland --virtual` + captures | rendu réel, layer-shell, avertissements d'exécution, temps de première image | mis en place pour cet audit (harnais) |
| 6 D-Bus | `dbus-run-session` | interfaces sur un bus privé | **absent** |

---

## 3. Unitaires et composants

- **Organisation** : `tests/tst_<sujet>.cpp` (`QTEST_MAIN`) ou `.qml` (`TestCase`), enregistré par `add_test(NAME tst_<sujet> COMMAND tst_<sujet> -platform offscreen)`.
- **Lier la production par une cible CMake**, jamais en recompilant les sources : `tests/CMakeLists.txt` recompile aujourd'hui six fichiers pour `tst_shell_controllers` ; les construire en bibliothèque OBJECT ou STATIC partagée avec les binaires supprime la double compilation et toute dérive.
- **Tester la logique sans processus** : les fonctions `static` pures (`StoreBackend::parseDnfUpdates`, `SnapController::generateKWinScript`) sont le bon modèle ; tout nouveau code d'intégration sépare *construction des arguments* et *analyse de la sortie* de l'exécution.
- **Flaky** : `ctest --repeat until-fail:20 -R tst_`.

Commandes :

```bash
cmake -S . -B build-audit-<nom> -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-audit-<nom> -j
ctest --test-dir build-audit-<nom> --output-on-failure
ninja -C build-audit-<nom> all_qmllint
qmltestrunner-qt6 -input tests -import build-audit-<nom>/qml
valgrind --leak-check=full --show-leak-kinds=all build-audit-<nom>/tests/tst_shell_controllers -platform offscreen
python3 .agents/skills/qt-qml-review/references/lint-scripts/qt_qml_lint.py --summary --qmllint=/usr/sbin/qmllint-qt6 $(git ls-files -- '*.qml')
python3 .agents/skills/qt-cpp-review/references/lint-scripts/qt_review_lint.py --summary $(git ls-files -- '*.cpp' '*.h')
```

---

## 4. Compositeur isolé (recette du 2026-11-30, rendue sûre le 2026-12-07)

**À ne plus utiliser :** `dbus-run-session` seul. Son bus est bien privé, mais il garde les répertoires de services : chaque lancement du compositeur y démarrait des instances privées des portails et, sans espace de noms de montage, le portail de documents de la session réelle a perdu son montage — les applications Flatpak ne démarraient plus (`docs/audit/POST_AUDIT_REVIEW.md` §9, incident 8). La recette garde ce bus privé et ajoute deux protections indépendantes : **un espace de noms de montage à propagation privée** (rien de monté ou démonté ici n'atteint la session) et **un bus sans répertoire de services** (rien ne peut y être démarré).

```bash
#!/bin/bash
# Compositeur isolé à deux écrans : s'invoque lui-même dans des espaces de noms privés.
# $BUILD : répertoire des binaires à vérifier ; $T : répertoire de travail (temporaire par défaut).
T=${T:-$(mktemp -d)}
if [[ -z ${AETHER_ISOLE:-} ]]; then
    export T
    exec unshare --user --map-root-user --mount --propagation private -- env AETHER_ISOLE=1 bash "$0" "$@"
fi
mkdir -p "$T"/{config,cache,data,state,bus}

# 1. Bus de session sans répertoire de services : rien ne peut y être démarré, ni portail ni démon.
cat > "$T/bus.conf" <<EOF
<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-BUS Bus Configuration 1.0//EN" "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=$T/bus</listen>
  <policy context="default">
    <allow send_destination="*"/><allow receive_sender="*"/><allow own="*"/>
  </policy>
</busconfig>
EOF
coproc BUS { dbus-daemon --config-file="$T/bus.conf" --print-address; }
IFS= read -r DBUS_SESSION_BUS_ADDRESS <&"${BUS[0]}"
export DBUS_SESSION_BUS_ADDRESS
trap 'kill "$BUS_PID" 2>/dev/null' EXIT
busctl --user call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus ListActivatableNames   # attendu : org.freedesktop.DBus seul

# 2. Configuration, caches, données et état temporaires : rien de la session n'est écrit.
export XDG_CONFIG_HOME="$T/config" XDG_CACHE_HOME="$T/cache" XDG_DATA_HOME="$T/data" XDG_STATE_HOME="$T/state"
export XDG_SESSION_TYPE=wayland QT_QPA_PLATFORM=wayland QT_LOGGING_TO_CONSOLE=1
unset DISPLAY WAYLAND_DISPLAY

# 3. KWin virtuel : framebuffer virtuel, aucune fenêtre sur le bureau de l'utilisateur ; deux sorties.
kwin_wayland --virtual --no-lockscreen --no-kactivities --socket wayland-aether-test \
    --width 1920 --height 1080 --output-count 2 &
KWIN=$!
until [[ -S $XDG_RUNTIME_DIR/wayland-aether-test ]]; do sleep 0.1; done; sleep 1
export WAYLAND_DISPLAY=wayland-aether-test

# 4. Composants à vérifier : attendre, interroger, capturer.
"$BUILD"/aether-dock --exclusive &
DOCK=$!
trap 'kill "$DOCK" "$KWIN" "$BUS_PID" 2>/dev/null' EXIT
sleep 4
spectacle -b -n -f -o "$T/capture.png" -i
echo "capture : $T/capture.png"
```

Points vérifiés le 07/12, recette exécutée telle quelle : `ListActivatableNames` ne renvoie que `org.freedesktop.DBus` ; `org.freedesktop.portal.Desktop` est injoignable depuis l'intérieur ; `--virtual` rend dans un framebuffer (pas de fenêtre hôte) et `--output-count 2` crée deux sorties (`Virtual-0`, `Virtual-1`, côte à côte) ; `spectacle -b -n -f -o <fichier> -i` capture les deux écrans (code de retour 0) ; en sortie, plus aucun processus de test ni connecteur, et la session live est intacte (même dock, même KWin, montage `/run/user/<uid>/doc` toujours présent). L'utilisateur est ramené à root *à l'intérieur* des espaces de noms seulement : sans cette correspondance, l'espace de montage perd ses capacités dès le lancement du shell.

**Lire le compositeur.** Un script KWin fait la passerelle : `org.kde.KWin /Scripting org.kde.kwin.Scripting.loadScript(chemin, nom)` renvoie un identifiant, `/Scripting/Script<identifiant> org.kde.kwin.Script.run` l'exécute, et le script rend son résultat par `callDBus("org.aether.Diag", "/Report", "org.aether.Diag", "Send", texte)` à un récepteur tenu par le harnais sur le bus privé. `workspace.windowList()` donne chaque fenêtre avec `resourceClass`, `output.name`, `frameGeometry` et `active`.

**Piège** : par défaut, Qt envoie `qWarning()`/`qCDebug()` à **journald** dès que stderr n'est pas un terminal. Pour capturer stderr (avertissements QML, `TypeError`, `QSG_RENDER_TIMING`), définir `QT_LOGGING_TO_CONSOLE=1`. Sinon, lire le journal : `journalctl -o cat _COMM=aether-dock`.

Métriques utiles : `QSG_INFO=1 QSG_RENDER_TIMING=1 QT_LOGGING_RULES="qt.scenegraph.time.*=true"` (lignes « time in renderer » = une par image rendue ; aucune ligne au repos = aucun rendu continu), `QT_LOGGING_RULES="qt.qml.binding.removal.info=true"` (chaque assignation impérative qui détruit une liaison), `/proc/<pid>/smaps_rollup` (PSS), `top -b -n 4 -d 3 -p <pid>` (échantillons 2 à 4 = CPU instantané).

**Harnais.** `build-audit-baseline/audit-logs/nested_harness.py` (non versionné, audit du 30/11) lançait `dbus-run-session` lui-même : il refuse depuis le 07/12 de s'exécuter hors de la recette ci-dessus, et ses mesures restent à refaire dans celle-ci. Le scénario de deux écrans du 07/12 (pilote de barre, récepteur D-Bus, 14 contrôles) est conservé hors dépôt, ignoré par git, dans `build-audit-screens/nested/` — `run.sh` à lancer, `scenario.py`, `driver/` — avec ses journaux et ses captures dans `build-audit-screens/evidence/` ; il attend une installation provisoire de l'arbre à vérifier dans `build-audit-screens/stage/` (`cmake --install <compilation> --prefix`).

---

## 5. Lacunes par risque (ordre de traitement)

1. **Analyse et lancement des `.desktop`** (`AppLauncher`, `DesktopAppModel`) : surface d'injection et défauts fonctionnels connus (`Hidden`, `OnlyShowIn`, `TryExec`, premier jeton d'`Exec`).
2. **Construction des arguments de sous-processus** (`SystemTrayBackend`) : injecter un exécutant factice et tester chaque argument construit.
3. **Parseurs au-delà de leur ligne d'exemple** (`StoreBackend::parse*`, sortie `dnf search`) : sortie vide, en-têtes localisés, CRLF, format réel de dnf5.
4. **`AetherSettings`** : rechargement inter-processus, valeurs invalides (`themeMode` hors bornes), écriture unique par modification.
5. **Composants QML** : `AetherCard`, `AetherGlassSurface`, `AetherTextField`, `AetherDialog`, puis chaque nouveau contrôle.
6. **Chaque défaut corrigé** reçoit d'abord un test qui échoue, puis la correction.

---

## 6. Critères d'acceptation d'un changement

| Critère | Seuil |
| :--- | :--- |
| Compilation | 0 avertissement nouveau (baseline 0) |
| `ctest` | tous les tests passent, anciens comme nouveaux |
| `all_qmllint` | nombre d'avertissements ≤ baseline (1 734) |
| Linters amont | aucune trouvaille nouvelle |
| Exécution isolée | stderr sans `TypeError`, sans avertissement QML |
| Visuel | capture avant/après de chaque surface touchée, même taille, même thème |
| Rapport | résultats consignés dans `docs/testing/TEST_RESULTS.md`, échecs cités textuellement |

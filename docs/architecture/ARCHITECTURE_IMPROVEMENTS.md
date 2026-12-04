# Améliorations d'architecture — plan et état

**Date :** 2026-11-30 · Évaluation : `ARCHITECTURE_REVIEW.md`. Chaque amélioration est la **plus petite correction** qui lève une limite, sans réécriture.
**État :** *proposé* (à faire) · *réalisé* (implémenté et vérifié pendant cette mission) · *partiel* · *décision* (appartient à l'utilisateur).

---

## 1. Propriétaire unique de l'intégration système

| # | Limite | Action | Effort | Risque | État |
| :-: | :--- | :--- | :--- | :--- | :--- |
| I1 | A2, A3, R1 | **Un utilitaire `run(program, args, délai)`** asynchrone, avec code de sortie, stderr et journalisation, remplaçant les ~25 sites de `QProcess` | Faible | Faible | *proposé* |
| I2 | A2 | **Un objet `SystemBackend` par processus** (et non par fenêtre) : réseau, Bluetooth, son, médias, notifications, exposé en `Q_PROPERTY`/signaux ; les fenêtres ne portent que la présentation | Moyen | Moyen | *proposé* |
| I3 | A3 | **Clients D-Bus asynchrones** pour NetworkManager et BlueZ dans `libraries/dbus` (remplace `nmcli` et `bluetoothctl`, supprime le sondage de 5 s) ; PipeWire via WirePlumber D-Bus ; KScreen via D-Bus | Moyen | Moyen | *proposé* |
| I4 | M1 | **Pages QML partagées** (`WifiPage`, `BluetoothPage`, `AudioDevicesPage`, `NotificationList`, `SessionActionBar`) dans un module commun ; le panneau et Paramètres deviennent des assemblages de pages | Moyen | Moyen (visuel) | *proposé* |
| I5 | M8 | **Un seul analyseur `.desktop`** (`DesktopEntry`) : `Hidden`, `OnlyShowIn`, `TryExec`, codes de champs, `%%`, `Terminal` ; utilisé par le modèle, le lanceur et l'épinglage | Faible | Faible | *proposé* |
| I6 | A8 | Séparer *construire* et *analyser* du *exécutuer*, avec tests unitaires sur les deux premiers | Faible | Faible | *proposé* |

## 2. Shell

| # | Limite | Action | Effort | Risque | État |
| :-: | :--- | :--- | :--- | :--- | :--- |
| I7 | M2 | **`libraries/shell`** : `configureLayerSurface(QWindow*, LayerSurfaceConfig)` et `PerScreenWindows` ; les 6 `main.cpp` perdent ~120 lignes | Faible | Faible | *proposé* |
| I8 | A4 (T01) | **Résolution des modules QML relative à l'exécutable** (`<binaire>/../lib64/qml`), le chemin de build n'étant utilisé que s'il existe ; installation des 9 modules ; RPATH relatif | Faible | Faible | **réalisé** (test de relocalisation) |
| I9 | A9 | Suivre le PID des utilitaires lancés (ou bascule D-Bus) au lieu de `pgrep -f`/`pkill -f` | Faible | Faible | *partiel* : motif ancré au chemin exact (test unitaire) ; suivi de PID à faire |
| I10 | A7 | **Unités systemd utilisateur** pour le dock et le fond d'écran (`Restart=on-failure`, `RestartSec`) ; la boucle `bash` ne garde que le démarrage | Faible | Moyen (session) | *partiel* : la boucle applique désormais un délai croissant et journalise ; unités systemd = *décision* |
| I11 | A1 | Extraire les notifications dans un binaire `aether-notifications` (comme prévu en M2) | Moyen | Moyen | *décision* |
| I12 | A10 | Déplacer les applications épinglées par défaut hors du design system ; `Theme.qml` en liaisons à sens unique + fonctions de réglage | Faible | Faible | *proposé* |
| I13 | A11 | Remplacer les 5 propriétés de contexte par un objet d'état initial typé | Faible | Faible | *proposé* |

## 3. Observabilité et configuration

| # | Limite | Action | Effort | Risque | État |
| :-: | :--- | :--- | :--- | :--- | :--- |
| I14 | A5 | `QLoggingCategory("aether.<module>")` dans chaque module ; journalisation de tout échec ; `setDesktopFileName()` dans les 8 points d'entrée | Faible | Faible | *partiel* : `setDesktopFileName()` réalisé ; journalisation à faire |
| I15 | S6 | Validation à la lecture dans `AetherSettings` (bornes, `themeMode`), écriture atomique de `notifications.json` (`QSaveFile`) | Faible | Faible | *partiel* : bornes à la lecture réalisées (test) ; `QSaveFile` à faire |
| I16 | P3 | Persistance de `aetherrc` au relâchement des curseurs (et non à chaque valeur) | Faible | Faible | *proposé* |
| I17 | M5 | Les sources testées construites en bibliothèque OBJECT partagée entre binaires et tests | Faible | Faible | *proposé* |

## 4. Documentation

| # | Limite | Action | État |
| :-: | :--- | :--- | :--- |
| I18 | A13 | Réécrire `ARCHITECTURE.md` à partir de `ARCHITECTURE_BASELINE.md` ; amender ADR-001 et ADR-002 ; consigner ADR-003 à 007 | **réalisé** (04/12) |
| I19 | F6–F8 | Aligner `docs/DESIGN_SYSTEM.md` sur `docs/design/DESIGN_SYSTEM.md` ; mettre à jour `DEPENDENCIES.md`, `TESTING_STRATEGY.md`, `CHANGELOG.md` ; ajouter une `LICENSE` | *partiel* : `CHANGELOG.md` à jour, nouvelle référence de design system et nouvelle stratégie de tests écrites ; anciens documents et `DEPENDENCIES.md` à aligner ; licence : *décision* |
| I20 | A12 | Carte des répertoires dans le README (quel répertoire est quoi) ; sort d'`aether-panel` | *décision* |
| I21 | S5, T04 (suite), R3 (suite), R13 | Hôte `StatusNotifierItem` du dock (ajouté après l'audit) : lecture asynchrone des propriétés des éléments, résultat de `registerService` journalisé, borne au nombre d'éléments, rafraîchissement limité à l'élément changé | *proposé* |

## 5. Décisions à prendre par l'utilisateur

1. **Rust** : rester en C++ et factoriser (voie A, recommandée), créer les daemons de l'ADR-002 (voie B), ou un seul service hybride (voie C).
2. **`aether-panel`** : supprimer le binaire orphelin, ou le raccorder au shell.
3. **Polices** : dépendre de `rsms-inter-fonts` et `jetbrains-mono-fonts`, ou basculer les tokens vers les polices présentes.
4. **Notifications** : sortir du dock maintenant, plus tard, ou jamais.
5. **Licence** du projet (aucun fichier `LICENSE`).
6. **Outils à installer** (voir `docs/audit/DEVELOPMENT_TOOLS.md` §10) : aucun ne l'a été.

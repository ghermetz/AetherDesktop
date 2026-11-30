# Revue d'architecture — Aether Desktop

**Date :** 2026-11-30 · **Commit :** `3db8288`. État des lieux : `docs/audit/ARCHITECTURE_BASELINE.md`. Plan d'amélioration : `ARCHITECTURE_IMPROVEMENTS.md`.
Règle appliquée : **ne pas remplacer une architecture fonctionnelle sans justification**. Chaque limite ci-dessous est accompagnée de la plus petite correction qui la lève.

---

## 1. Critères

Isolation des défaillances · propriétaire unique par domaine · testabilité · observabilité · couplage build/install · coût multi-écran · cohérence entre documentation et code.

---

## 2. Ce qui tient

- **Sept exécutables, deux bibliothèques** : un plantage du lanceur, du panneau ou d'une application ne touche ni le compositeur ni la barre.
- **Un module QML par exécutable** (`qt_add_qml_module`) : encapsulation claire, types C++ enregistrés par `QML_ELEMENT`, pas de `setContextProperty` pour les objets métier.
- **Modèle multi-fenêtres par écran natif** (`screenAdded`/`screenRemoved`) pour le dock et le fond d'écran.
- **Protocoles natifs** : layer-shell pour les surfaces, `org_kde_plasma_window_management` pour les fenêtres, flou KWin pour le verre — aucun contournement X11.
- **Miniatures de fenêtres correctement asynchrones** : fournisseur d'images `Image` avec `ForceAsynchronousImageLoading`, appel D-Bus bloquant sur un thread de travail.
- **Modèle de fenêtres incrémental** (`beginInsertRows`, `dataChanged`) plutôt qu'à réinitialisation complète.
- **Configuration par défaut injectée par `XDG_CONFIG_DIRS`** : aucun fichier utilisateur Plasma n'est écrit.
- **Zéro avertissement** sous le jeu de flags strict d'ECM, `-fno-exceptions`, `QT_NO_KEYWORDS`, `QT_NO_CAST_FROM_ASCII`.

---

## 3. Limites

| ID | Sév. | Limite | Conséquence | Plus petite correction |
| :-: | :-: | :--- | :--- | :--- |
| A1 | P2 | **Le dock est un point unique de défaillance** : barre des tâches, zone système, démon `org.freedesktop.Notifications` et service `org.aether.Shell` dans un même processus (PSS ≈ 200 MiB après usage). Contredit la rationale d'ADR-001. | Un défaut dans le chemin des notifications fait disparaître la barre ; inversement, redémarrer la barre coupe les notifications. | À court terme : documenter le choix et fiabiliser (délais, journalisation). À moyen terme : extraire les notifications dans leur propre binaire, comme prévu en M2. |
| A2 | P2 | **Pas de propriétaire unique par domaine** : réseau, Bluetooth, son et notifications sont implémentés dans `SystemTrayBackend` (711 lignes, dans le module de composants d'interface) **et** les pages qui l'utilisent sont écrites deux fois (panneau et Paramètres) ; deux instances du backend tournent dans deux processus. | Toute correction doit être faite deux à quatre fois ; états divergents entre fenêtres. | Un module `Aether.System` (C++ async) + des pages QML partagées ; `libraries/dbus` est vide et attend exactement cela. |
| A3 | P2 | **Intégration système par outils en ligne de commande** (`nmcli`, `wpctl`, `bluetoothctl`, `kscreen-doctor`, `dnf`, `flatpak`, `snap`, `pkexec`, `loginctl`, `systemctl`) au lieu des API D-Bus/WirePlumber/KScreen. | Dépendance à ~10 exécutables et à **leur format de sortie texte** (deux parseurs déjà cassés : `dnf search`, SSID avec `:`) ; pas de notifications de changement → polling ; blocages du thread GUI ; aucune erreur remontée. | Remplacer progressivement par D-Bus asynchrone pour NetworkManager et BlueZ (les deux domaines où le polling et les blocages coûtent le plus) ; en attendant, un unique utilitaire `run()` avec délai et journalisation. |
| A4 | **P1** | **Chemin QML compilé en dur** (`AETHER_QML_IMPORT_DIR` = chemin absolu de l'arbre de build) et 7 modules sur 9 non installés. | La session live charge le QML du dossier `build/` ; les binaires installés ne fonctionnent nulle part ailleurs ; un RPM est impossible. | Résoudre le chemin relativement à l'exécutable (repli sur le chemin de build uniquement s'il existe) et installer tous les modules. |
| A5 | P2 | **Aucune observabilité** : 2 `qWarning` dans le projet ; aucune catégorie de journalisation ; `app_id` vide. | Un comportement anormal (gel, liste vide, raccourci mort) ne laisse aucune trace exploitable. | `QLoggingCategory("aether.<module>")` + `setDesktopFileName()` dans chaque point d'entrée. |
| A6 | P2 | **Coût multi-écran** : chaque écran instancie un `DockWindow` complet (modèle de fenêtres, backend système, deux sous-processus toutes les 5 s, démon de notifications). | Sur deux écrans, deux abonnements aux fenêtres, deux sondages réseau ; `org.aether.Shell` et les notifications appartiennent au premier écran only. | Un objet système **par processus** (pas par fenêtre) exposé aux fenêtres ; les fenêtres ne portent que la présentation. |
| A7 | P2 | **Supervision par boucle `bash`** au lieu d'unités systemd utilisateur. | Redémarrage à 0,5 s sans limite ; `SIGTERM` sur le dock = fin de session ; pas de journal par unité. | `aether-dock.service`, `aether-wallpaper.service` avec `Restart=on-failure` et `RestartSec` ; la cible `aether-session.target` existe déjà. |
| A8 | P2 | **Logique non testable sans processus** : les constructions d'arguments et l'analyse de sorties sont mélangées à l'exécution, sauf trois parseurs `static`. | 11 cas de test au total ; aucun sur les 1 500 lignes d'intégration système. | Séparer *construire* / *analyser* (fonctions `static` pures) et *exécuter* (un seul utilitaire). |
| A9 | P2 | **Lancement des utilitaires par existence de processus** (`pgrep -f` / `pkill -f`). | Tue tout processus dont la ligne de commande contient le motif ; état fondé sur une course. | Suivre le PID lancé, ou une bascule D-Bus propre à l'utilitaire. |
| A10 | P3 | **Inversion de couche** : `AetherSettings` (configuration) vit dans le design system et porte les applications épinglées par défaut du dock, avec des libellés français ; `Theme.qml` synchronise par trois mécanismes. | La couche de tokens connaît le métier du dock. | Déplacer les défauts du dock vers le dock ; liaisons à sens unique + fonctions de réglage. |
| A11 | P3 | **Cinq propriétés de contexte non typées** (`initialReserveSpace`, `initialFullWidth`, `initialUseDistroLogo`, `initialPanelPage`, `initialSettingsPage`). | Aveugles pour `qmllint` et `qmlsc` ; source de 5 avertissements d'accès non qualifié. | Objet d'état initial `QML_ELEMENT`, ou arguments nommés exposés par le contrôleur. |
| A12 | P3 | **Nommage trompeur** : `apps/control-center` est l'application *Paramètres*, `shell/control-panel` est le *panneau latéral* ; `apps/launcher/` existe (vide) alors que le lanceur est dans `shell/launcher/` ; `shell/panel/` est un binaire orphelin. | Hésitation lors de toute navigation dans le code. | Documenter la carte des répertoires ; décider du sort d'`aether-panel`. |
| A13 | P2 | **La documentation décrit un autre système** : ADR-002 (daemons Rust), `libraries/dbus`, `aether-notifications`, `ext_background_effect_manager_v1`. | Un contributeur cherche du code qui n'existe pas. | Réécrire `ARCHITECTURE.md` sur la base de `ARCHITECTURE_BASELINE.md`. |

---

## 4. La question Rust

Le brief liste Rust parmi les technologies principales et l'ADR-002 prévoit quatre daemons Rust. **Le dépôt ne contient aucune ligne de Rust** ; `services/*` sont vides ; l'intégration système est en C++. Trois voies :

| Voie | Coût | Bénéfice | Risque |
| :--- | :--- | :--- | :--- |
| **A. Rester en C++ et factoriser** (recommandé à court terme) | Faible : déplacements de code, un utilitaire `run()`, clients D-Bus asynchrones | Propriétaire unique, testable, sans nouveau processus | Perd le gain de sûreté mémoire promis par Rust |
| B. Créer les daemons Rust de l'ADR-002 | Élevé : nouveau workspace, quatre services, unités systemd, tests D-Bus, puis **supprimer** le C++ équivalent | Faible empreinte, sûreté, isolation réelle | Double implémentation pendant la transition ; contredit « ne pas dupliquer » tant que le C++ reste |
| C. Hybride : un seul service système (réseau + Bluetooth + audio) | Moyen | Modèle évolutif | N'a de sens que si A est fait d'abord (A définit l'interface) |

**Recommandation : A maintenant, B seulement si un besoin réel apparaît** (par exemple isoler un pilote PipeWire ou NetworkManager instable). Dans tous les cas, `ARCHITECTURE.md` doit décrire le présent et marquer Rust comme *planifié*. C'est une décision qui appartient à l'utilisateur : elle est posée dans la liste des améliorations priorisées.

---

## 5. Décisions d'architecture à consigner (ADR)

| ADR | Décision | État |
| :--- | :--- | :--- |
| ADR-001 | Shell multi-processus | **à amender** : les notifications sont dans le dock |
| ADR-002 | Rust pour les démons | **à amender** : planifié, non réalisé ; C++ en attendant |
| ADR-003 | Compatibilité jeu et Waydroid | Conforme |
| ADR-004 (nouveau) | Résolution des modules QML relative à l'exécutable | proposée |
| ADR-005 (nouveau) | Un objet système par processus, exposé aux fenêtres ; pages QML partagées | proposée |
| ADR-006 (nouveau) | Interface utilisateur exclusivement en `qsTr()`, locale jamais imposée | proposée |

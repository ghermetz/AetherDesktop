# Règles Permanentes du Projet — Aether Desktop (`AGENTS.md`)

Ce fichier définit les règles d'ingénierie, d'architecture et de sécurité obligatoires pour tout agent et contributeur travaillant sur **Aether Desktop**.

---

## 1. Principes de Développement

- **Inspecter avant d'éditer :** Toujours lire et comprendre le code existant avant toute modification.
- **Architecture modulaire :** Séparer strictement l'interface (`shell/`, `apps/`), les composants partagés (`libraries/`), et les services système (`services/`).
- **Composants QML réutilisables :** Utiliser les tokens et composants de `libraries/design-system` et `libraries/components`. Ne jamais dupliquer de styles ou de valeurs magiques.
- **C++ pour la performance Qt :** Implémenter les modèles (`QAbstractListModel`), le rendu bas niveau, et l'intégration Wayland/KWin critique en C++20.
- **Rust pour les services système :** Développer les daemons indépendants (`settings`, `system-info`, `network`, `device-manager`) en Rust asynchrone (`tokio`, `zbus`).
- **API Linux natives :** S'appuyer sur D-Bus, Wayland, PipeWire, NetworkManager, UDisks2, UPower et systemd.
- **Conventions Fedora :** Respecter la hiérarchie FHS, les macros RPM Fedora et les politiques SELinux.
- **Standards Wayland :** Respecter l'isolation Wayland (`zwlr_layer_shell_v1`, `xdg-shell`, `xdg-desktop-portal`). Aucun hack X11.
- **Décisions documentées :** Documenter les choix d'architecture significatifs dans `ARCHITECTURE.md` ou `docs/`.
- **Compilation & Tests :** Compiler après chaque changement significatif (`cmake --build`, `cargo check`) et exécuter les tests (`ctest`, `cargo test`, `qmllint-qt6`).
- **Respect de l'existant :** Ne jamais réécrire un module fonctionnel sans justification technique claire.

---

## 2. Sécurité et Intégrité Système (STRICT)

Les règles suivantes sont **non négociables** :

- **Ne JAMAIS désinstaller KDE Plasma** ni ses dépendances critiques.
- **Ne JAMAIS remplacer le gestionnaire d'affichage** (`plasmalogin.service` / SDDM / GDM) sans autorisation explicite.
- **Ne JAMAIS modifier la session de connexion active** de l'utilisateur.
- **Ne JAMAIS désactiver ou affaiblir SELinux** (doit rester `Enforcing`).
- **Ne JAMAIS écraser la configuration système** (`/etc/`, `~/.config/plasma*`).
- **Ne JAMAIS modifier `/usr/lib` ou `/usr/share` manuellement** durant le développement.
- **Ne JAMAIS exécuter de commandes destructrices** (`rm -rf` hors build local, `dd`, `mkfs`, etc.) sans approbation explicite.
- **Ne JAMAIS utiliser `sudo` automatiquement** dans un script ou une commande d'agent.
- **Ne JAMAIS modifier les services système de production** sans autorisation explicite.

### Protocole pour toute modification système
Toute proposition de changement au niveau système (installation de paquets, services systemd système, fichiers de session) doit obligatoirement fournir :
1. **Explication :** Pourquoi ce changement est nécessaire.
2. **Stratégie de sauvegarde :** Comment préserver l'état actuel.
3. **Procédure de rollback :** Comment revenir exactement à l'état initial.
4. **Autorisation explicite :** Validation de l'utilisateur avant exécution.

---

## 3. Environnement de Développement (session live)

Le poste de développement exécute souvent **la session Aether elle-même** depuis `/usr/local/bin/aether-*`, dont les binaires chargent leur QML depuis le répertoire `build/qml` du développeur.

- **Construire uniquement dans `build-audit-<nom>/`** (ignoré par `.gitignore`). Ne jamais construire dans `build/`, ne jamais exécuter `cmake --install`.
- **Ne jamais exécuter un binaire Aether contre l'affichage Wayland de l'utilisateur.** Tests unitaires avec `-platform offscreen` ; vérification visuelle dans un `kwin_wayland` imbriqué (voir `software-quality-testing`).
- **Ne jamais installer de paquet système sans approbation** (y compris composants `rustup`, outils `cargo`, polices).
- **Mesurer avant et après** toute optimisation ; consigner les chiffres dans `docs/performance/`.
- **Ne jamais masquer un échec** : ne pas désactiver un test, abaisser un niveau d'avertissement ou ignorer un lint pour obtenir un rapport vert.
- **Ne jamais modifier un comportement visible sans le documenter.**
- **Documentation et rapports en français** ; le code, les identifiants et les skills restent en anglais.

## 4. Compétences (skills)

Les skills de `.agents/skills/` sont obligatoires pour le domaine qu'ils couvrent. Les skills `qt-*` proviennent du dépôt officiel TheQtCompanyRnD/agent-skills (voir `.agents/UPSTREAM_SKILLS.md`) : **ne pas les modifier**.

| Besoin | Skill(s) |
| :--- | :--- |
| Écrire ou corriger du QML | `qt-qml` (amont), `qt6-qml-development` (conventions Aether) |
| Auditer du QML, mesurer les performances QML | `qt-qml-review`, `qt-qml-profiler` (amont), `desktop-performance`, `qml-animation-design` |
| Modifier du C++ | `cpp-modernization`, revue avec `qt-cpp-review` (amont) |
| Services Rust | `rust-system-services` |
| Wayland, KWin | `wayland-development`, `kwin-integration` |
| D-Bus, systemd, architecture du shell | `linux-dbus-system`, `desktop-shell-design`, `kde-frameworks` |
| Design d'interface, glassmorphism, tokens | `premium-ui-ux-design`, `qt-ui-design` (amont), `glassmorphism-design-system`, `design-system-engineering` |
| Packaging Fedora, build CMake | `fedora-packaging`, `qt-cmake-project` (amont) |
| Sécurité | `desktop-security-testing` |
| Tests | `software-quality-testing`, `qt-qml-test`, `qt-qml-test-run` (amont) |
| Refactorisation | `software-refactoring-expert` |
| Accessibilité | `linux-desktop-ux` |

## 5. Contrats publics à préserver

Ne rien renommer sans migration décidée par l'utilisateur : les URI de modules QML, les propriétés et signaux des types `QML_ELEMENT`, les services D-Bus `org.aether.Shell` et `org.freedesktop.Notifications`, les clés de `aetherrc`, les options en ligne de commande des binaires, les noms de binaires, les identifiants de fournisseurs d'images (`image://theme`, `image://winthumb`) et les noms de fichiers `.desktop`.

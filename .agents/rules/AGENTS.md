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

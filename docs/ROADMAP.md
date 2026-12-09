# Feuille de Route (Roadmap) — Aether Desktop

---

## M0 : Audit Fedora et Préparation (Actuel — Complété)
- **Objectifs :** Auditer Fedora 45, vérifier les dépendances, préparer les skills/règles Antigravity et la structure du monorepo.
- **Dépendances :** Aucune.
- **Tâches :** Audit matériel/OS (`AUDIT_FEDORA.md`), matrice des dépendances (`DEPENDENCIES.md`), script d'installation (`install-development-dependencies.sh`), 12 skills, règles `AGENTS.md`, architecture, design system, stratégie de tests.
- **Risques :** Dérive de noms de paquets sur Fedora 45 (atténué par vérification `dnf repoquery`).
- **Tests :** Exécution `--dry-run` du script de dépendances, validation `cmake -B build`.
- **Critères d'acceptation :** Tous les documents M0 créés, arbre projet propre, aucune modification système non autorisée.

---

## M1 : Design System (`libraries/design-system`, `libraries/components`)
- **Objectifs :** Implémenter les tokens QML/C++ (couleurs, typo, spacing, motion) et les composants UI de base (Button, Card, Menu, Dialog) avec thèmes Dark/Light/High-Contrast.
- **Dépendances :** M0, installation des paquets `-devel` Qt6/KF6.
- **Tâches :** Module QML `Aether.DesignSystem`, module `Aether.Components`, galerie de prévisualisation (`aether-gallery`).
- **Risques :** Incohérence HiDPI ou contraste insuffisant.
- **Tests :** `qmllint-qt6`, `QtQuickTest` sur les composants, test visuel à 100 % et 150 % de mise à l'échelle.
- **Critères d'acceptation :** Galerie fonctionnelle en Dark/Light/High-Contrast, 0 avertissement `qmllint-qt6`.

---

## M2 : Aether Shell Basique (`shell/panel`, `shell/notifications`)
- **Objectifs :** Créer la barre supérieure (`aether-panel`) et le daemon de notifications (`aether-notifications`) sous Wayland via `layer-shell-qt`.
- **Dépendances :** M1, `layer-shell-qt-devel`, `wayland-protocols-devel`.
- **Tâches :** Surface Top Layer avec `exclusiveZone`, horloge, indicateurs système, serveur D-Bus `org.freedesktop.Notifications`.
- **Risques :** Conflits d'ancrage multi-écran.
- **Tests :** Tests sous Weston et KWin actif sur `HDMI-A-1` et `HDMI-A-2`, test `notify-send`.
- **Critères d'acceptation :** Panneau ancré sans chevaucher les fenêtres maximisées ; notifications affichées et fermées proprement.

---

## M3 : Dock et Lanceur d'Applications (`shell/dock`, `shell/launcher`)
- **Objectifs :** Développer le dock animé (`aether-dock`) avec suivi des fenêtres ouvertes et le lanceur moderne (`aether-launcher`).
- **Dépendances :** M2, `kwayland-devel`, `kf6-kglobalaccel-devel`.
- **Tâches :** Client `org_kde_plasma_window_management`, lecture des `.desktop` Freedesktop, recherche instantanée au clavier, animations GPU 60 FPS.
- **Risques :** Perte de focus clavier ou saccades d'animation.
- **Tests :** `QSG_RENDER_TIMING=1` (60 FPS constants), tests navigation clavier complète.
- **Critères d'acceptation :** Lancement/bascule d'applications fonctionnel depuis le dock et le launcher.

---

## M4 : Intégration Système (`services/*`, `libraries/dbus`)
- **Objectifs :** Implémenter les services Rust (`settings`, `system-info`, `network`, `device-manager`) exposés sur D-Bus (`org.aetherdesktop.*`).
- **Dépendances :** M1, `pipewire-devel`, `NetworkManager-libnm-devel`, `sdbus-cpp-devel`.
- **Tâches :** Workspace Cargo `services/`, interfaces `zbus`, intégration PipeWire/NetworkManager/UPower/UDisks2, ponts C++ dans `libraries/dbus`.
- **Risques :** Appels bloquants ou fuite mémoire.
- **Tests :** `cargo clippy`, `cargo test`, tests d'intégration `busctl` sur session bus isolée.
- **Critères d'acceptation :** Services démarrant en < 50 ms, consommation RAM < 20 Mo par service, 0 erreur `clippy`.

---

## M5 : Centre de Contrôle (`apps/control-center`)
- **Objectifs :** Fournir une application unifiée de paramètres (Apparence/Thème, Écrans, Réseau, Audio, Énergie, À propos).
- **Dépendances :** M1, M4.
- **Tâches :** Pages modulaires connectées aux services D-Bus M4 et à `KConfig`.
- **Risques :** Désynchronisation entre paramètres appliqués et état réel.
- **Tests :** Tests UI et persistance `KConfig` en mode test.
- **Critères d'acceptation :** Changement de thème Dark/Light et réglages audio/réseau appliqués en temps réel.

---

## M6 : Applications Natives (`apps/files`, `apps/system-monitor`, `apps/store`)
- **Objectifs :** Développer les applications natives cœur (Gestionnaire de fichiers via KIO, Moniteur système avec télémétrie GPU AMD, Logithèque Flatpak/DNF).
- **Dépendances :** M1, M4, `kf6-kio-devel`.
- **Tâches :** UI unifiée Aether, opérations fichiers asynchrones KIO, graphes CPU/RAM/VRAM RX 7600 XT.
- **Risques :** Opérations I/O bloquant l'interface.
- **Tests :** Tests unitaires modèles C++, tests de charge sur répertoires volumineux.
- **Critères d'acceptation :** Navigation fichiers fluide et métriques GPU AMD affichées avec précision.

---

## M7 : Intégration Gaming et Waydroid
- **Objectifs :** Optimiser l'expérience jeu (GameMode, MangoHud, VRR/tearing control KWin) et intégrer Waydroid dans le launcher et le dock.
- **Dépendances :** M3, M4, `gamemode`, `mangohud`, `waydroid`.
- **Tâches :** Détection automatique des apps Waydroid (`.desktop` Android), profils de performance GPU AMD, contrôles rapides Gaming dans le panel.
- **Risques :** Conflits de fenêtrage multi-fenêtres Waydroid sous Wayland.
- **Tests :** Lancement d'un jeu Vulkan/Steam et d'une app Waydroid 1.6.3 avec vérification frametimes.
- **Critères d'acceptation :** Jeux plein écran sans perte de FPS, apps Waydroid intégrées au dock et au launcher.

---

## M8 : Session Desktop Indépendante (`packaging/session`)
- **Objectifs :** Assembler la session complète `Aether Desktop` sélectionnable au démarrage (`plasmalogin.service`).
- **Dépendances :** M2, M3, M4, M5.
- **Tâches :** Script `startaether-wayland`, cibles `systemd --user` (`aether-session.target`), configuration `kwin_wayland` dédiée, écran de verrouillage/session, fichier `/usr/share/wayland-sessions/aether.desktop`.
- **Risques :** Échec de démarrage laissant l'utilisateur sans shell.
- **Tests :** Validation complète en **VM Fedora 45** (jamais sur l'hôte avant validation VM).
- **Critères d'acceptation :** Connexion/déconnexion propre dans `plasmalogin`, redémarrage automatique des composants shell en cas de crash.

---

## M9 : Packaging RPM et Distribution (`packaging/rpm`)
- **Objectifs :** Produire des paquets RPM conformes aux Fedora Packaging Guidelines.
- **Dépendances :** M8.
- **Tâches :** Fichiers `.spec` (`aether-libs`, `aether-shell`, `aether-services`, `aether-apps`, `aether-session`), validation `rpmlint`, builds `mock` Fedora 45.
- **Risques :** Conflits de fichiers avec Plasma ou erreurs SELinux.
- **Tests :** `rpmlint` (0 erreur), `mock -r fedora-45-x86_64`, installation propre sur VM Fedora 45 avec SELinux `Enforcing`.
- **Critères d'acceptation :** Paquets RPM installables et désinstallables proprement sans affecter Plasma.

---

## Suites de la passe d'audit (2026-12-09)
- Masquer le dock aussi devant une fenêtre plein écran sans focus : exposer l'état plein écran par écran dans `WindowTrackerModel`.
- Appels D-Bus restants synchrones : lecture du processus d'un service (`servicePid`), commandes `kscreen-doctor` du centre de contrôle.
- Vérifier avec des clics réels (injection d'entrée dans le compositeur isolé) : bouton Démarrer, menu de la zone de notification, boutons des paramètres.
- Remplacer les propriétés de contexte non typées du dock (`initialFullWidth`, …) par des arguments exposés par le contrôleur.

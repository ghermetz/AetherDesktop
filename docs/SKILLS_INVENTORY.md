# Inventaire des Skills Antigravity — Aether Desktop

> [!IMPORTANT]
> Inventaire historique (2026-11-29). L'inventaire de référence est désormais [`docs/audit/SKILLS_INVENTORY.md`](audit/SKILLS_INVENTORY.md) : 26 skills (8 installés depuis le dépôt officiel Qt, 6 créés, 12 réutilisés). La note ci-dessous sur l'absence de skill officiel tiers est obsolète : le dépôt `TheQtCompanyRnD/agent-skills` existe et a été vérifié.

**Date de vérification :** 2026-11-29  
**Emplacement :** `.agents/skills/<nom>/SKILL.md`  
**Système de découverte :** Conforme à la spécification Antigravity (`.agents/skills/` à la racine du workspace, frontmatter YAML `name` + `description`).

> [!NOTE]
> Une recherche dans l'Agent Marketplace (`search_marketplace`) pour `qt6`, `wayland`, `rust`, `kde`, `fedora`, `linux` n'ayant retourné aucun skill officiel tiers préexistant, les 12 skills spécialisés ont été créés sur mesure pour ce projet en s'appuyant sur les documentations officielles (Qt 6.11, KF 6.32, KWin 6.8, Wayland 1.26, Rust 1.99, Fedora 45).

---

## Inventaire des 12 Skills Requis

| # | Nom du Skill | Statut | Source | Version cible | Rôle | Vérification |
| :-: | :--- | :--- | :--- | :--- | :--- | :--- |
| 1 | `qt6-qml-development` | Créé (local) | Projet (doc Qt 6) | `1.0.0` (Qt 6.11.2) | Développement Qt 6, QML, Qt Quick, `qt_add_qml_module`, `qmllint` | `.agents/skills/qt6-qml-development/SKILL.md` |
| 2 | `kde-frameworks` | Créé (local) | Projet (doc KF6) | `1.0.0` (KF 6.32.0) | Intégration Kirigami, KConfig, KIO, KWindowSystem, KNotifications | `.agents/skills/kde-frameworks/SKILL.md` |
| 3 | `wayland-development` | Créé (local) | Projet (doc Wayland) | `1.0.0` (Wayland 1.26) | Architecture Wayland, `zwlr_layer_shell_v1`, `layer-shell-qt`, multi-écran | `.agents/skills/wayland-development/SKILL.md` |
| 4 | `kwin-integration` | Créé (local) | Projet (doc KWin) | `1.0.0` (KWin 6.8.3) | Gestion des fenêtres, `plasma-window-management`, effets et scripting KWin | `.agents/skills/kwin-integration/SKILL.md` |
| 5 | `desktop-shell-design` | Créé (local) | Projet (specs Freedesktop) | `1.0.0` | Architecture du shell (dock, panel, launcher, notifications, dashboard) | `.agents/skills/desktop-shell-design/SKILL.md` |
| 6 | `linux-dbus-system` | Créé (local) | Projet (specs D-Bus) | `1.0.0` (dbus-broker 37) | Services D-Bus, NetworkManager, PipeWire, UDisks2, UPower, Portals | `.agents/skills/linux-dbus-system/SKILL.md` |
| 7 | `rust-system-services` | Créé (local) | Projet (doc Rust/`zbus`) | `1.0.0` (Rust 1.99.1) | Daemons asynchrones Rust (`tokio`, `zbus`, `systemd --user`) | `.agents/skills/rust-system-services/SKILL.md` |
| 8 | `linux-desktop-ux` | Créé (local) | Projet (Qt A11y/WCAG) | `1.0.0` | UX desktop, accessibilité (`Accessible`), navigation clavier, HiDPI | `.agents/skills/linux-desktop-ux/SKILL.md` |
| 9 | `qml-animation-design` | Créé (local) | Projet (doc Qt Quick) | `1.0.0` (Qt 6.11.2) | Animations GPU-friendly, `MultiEffect`, shaders RHI (`qsb`) | `.agents/skills/qml-animation-design/SKILL.md` |
| 10 | `fedora-packaging` | Créé (local) | Projet (Fedora Guidelines) | `1.0.0` (Fedora 45) | Packaging RPM, fichiers `.spec`, `rpmlint`, `mock`, sessions Wayland | `.agents/skills/fedora-packaging/SKILL.md` |
| 11 | `desktop-performance` | Créé (local) | Projet (Qt/Valgrind/Mesa) | `1.0.0` | Profilage CPU, RAM, VRAM, RHI (`QSG_RENDER_TIMING`), AMD Radeon | `.agents/skills/desktop-performance/SKILL.md` |
| 12 | `desktop-security-testing` | Créé (local) | Projet (SELinux/Polkit) | `1.0.0` | Sécurité SELinux, Polkit, isolation Wayland/Weston, `ctest`/`cargo test` | `.agents/skills/desktop-security-testing/SKILL.md` |

---

## Vérification
Tous les fichiers `SKILL.md` sont présents dans `.agents/skills/`, contiennent le frontmatter YAML requis (`name`, `description`) et couvrent : périmètre, compatibilité de versions, connaissances techniques, workflow, commandes recommandées, bonnes pratiques, procédures de test, erreurs courantes, sécurité et références officielles.

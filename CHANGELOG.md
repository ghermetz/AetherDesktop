# Changelog — Aether Desktop

## [Non publié] — 2026-11-30 → 2026-12-04 (branche `audit/professionalization`)

### Audit
- Inventaire complet du projet, architecture, dette technique priorisée (0 P0, 9 P1, 62 P2), sécurité, fiabilité, visuel, tests, intégration Fedora, outils, performance : `docs/`.
- 26 skills d'agent dans `.agents/skills/` (8 officiels Qt, 6 créés, 12 étendus) et règles mises à jour (`AGENTS.md`, `.agents/rules/AGENTS.md`).
- Revue du code arrivé après l'audit et second passage de vérification : `docs/audit/POST_AUDIT_REVIEW.md`.

### Ajouté
- Zone de notification dans le dock (protocole `StatusNotifierItem`) : icônes des applications en arrière-plan, activation et menu contextuel.
- Installation sur une Fedora sans autre bureau : dépendances d'exécution dans le script d'installation, session démarrable sans `plasma-dbus-run-session-if-needed`.

### Corrigé
- Les binaires installés ne dépendent plus de l'arbre de build : modules QML résolus relativement à l'exécutable et les 10 modules QML installés ; bibliothèques trouvées par RUNPATH relatif.
- La recherche de l'application Paramètres filtre à nouveau la liste.
- Les valeurs de `aetherrc` sont bornées aussi à la lecture.
- Les fenêtres Aether ont un `app_id` Wayland ; entrées `.desktop` pour Paramètres, la logithèque, le dock et le fond d'écran.
- La désinstallation retire tout ce que l'installation déploie ; `restorecon` ne concerne que les fichiers du projet.

### Sécurité
- Déconnexion, veille, redémarrage et extinction demandent une confirmation (panneau, lanceur, Paramètres).
- Les 21 textes du panneau de contrôle, des Paramètres et de la logithèque qui affichent du contenu venant d'autres programmes sont rendus en texte brut. Les info-bulles du dock ne le sont pas encore.
- Les tailles des icônes de notification envoyées par les autres programmes sont vérifiées avant conversion : un dépassement d'entier permettait d'écrire au-delà d'un tampon du dock.
- La bascule lanceur/panneau ne peut plus arrêter un processus étranger (`pkill -f` ancré au chemin exact).
- Les champs de la page Dépôts de la logithèque sont validés avant d'atteindre une commande (dont une exécutée en root) ; seules les URL `https` sont acceptées.

### Modifié
- Le shell passe à un jeu de 16 icônes SVG embarqué, monochrome, indépendant du thème d'icônes de la machine (fin des emoji et des glyphes manquants dans le panneau de contrôle).
- Couleurs d'accent et de danger conformes à WCAG AA pour le texte blanc ; texte noir sur accent en contraste élevé.
- La session ne force plus la locale ni la disposition clavier choisies à l'identification (français par défaut).
- La reprise sur plantage du dock attend 0,5 s, puis 1, 2, 4, 8 s (au lieu de 0,5 s en boucle) et laisse une trace dans le journal.

### Tests
- 20 cas (7 QML, 13 C++) au lieu de 11 ; test de relocalisation de l'installation.

## [0.1.0-m0] - 2026-11-29
### Ajouté
- Audit complet de Fedora 45 (`docs/AUDIT_FEDORA.md`).
- Matrice des dépendances vérifiée (`docs/DEPENDENCIES.md`) et script d'installation sécurisé (`scripts/install-development-dependencies.sh`).
- 12 skills Antigravity spécialisés dans `.agents/skills/` et inventaire (`docs/SKILLS_INVENTORY.md`).
- Règles permanentes du projet (`.agents/rules/AGENTS.md`).
- Structure complète du monorepo et squelette `CMakeLists.txt`.
- Fondations du Design System (`docs/DESIGN_SYSTEM.md`), stratégie de tests (`docs/TESTING_STRATEGY.md`) et feuille de route (`docs/ROADMAP.md`).

# Changelog — Aether Desktop

## [Non publié] — 2026-11-30 → 2026-12-07 (branche `audit/professionalization`)

### Audit
- Inventaire complet du projet, architecture, dette technique priorisée (0 P0, 9 P1, 62 P2), sécurité, fiabilité, visuel, tests, intégration Fedora, outils, performance : `docs/`.
- 26 skills d'agent dans `.agents/skills/` (8 officiels Qt, 6 créés, 12 étendus) et règles mises à jour (`AGENTS.md`, `.agents/rules/AGENTS.md`).
- Revue du code arrivé après l'audit et second passage de vérification : `docs/audit/POST_AUDIT_REVIEW.md`.

### Ajouté
- Zone de notification dans le dock (protocole `StatusNotifierItem`) : icônes des applications en arrière-plan, activation et menu contextuel.
- Installation sur une Fedora sans autre bureau : dépendances d'exécution dans le script d'installation, session démarrable sans `plasma-dbus-run-session-if-needed`.
- Guide d'installation par distribution (`docs/INSTALLATION.md`) : Fedora, Ubuntu, Debian, Arch Linux, openSUSE, avec l'état vérifié de chacune et ce qui ne l'est pas.
- Galerie du README en thèmes sombre et clair (11 images, faites dans un compositeur isolé ; icônes de notification et applications du lanceur d'exemple).
- Le script d'installation accepte un autre répertoire de compilation (`AETHER_BUILD_DIR`).

### Corrigé

- Paramètres : **disposition du clavier** (page Clavier) : dispositions en usage, passage immédiat de l'une à l'autre par `org.kde.keyboard`, ajout par recherche dans le registre xkb (4 dispositions au plus, accents et casse ignorés) et retrait. La liste est écrite dans `kxkbrc [Layout]` au format déjà utilisé par la session (`fr(oss)`), et seule une disposition connue du registre est acceptée. Les libellés viennent du registre xkb (anglais). **Non vérifié :** l'ajout et le retrait sur une vraie session (KWin relit `kxkbrc` à la notification) ; la lecture et le rendu le sont, dans un compositeur isolé. La liste de raccourcis est maintenant dans une page défilante.

- Paramètres : **Applications par défaut** liste maintenant les applications réellement installées, pour 8 types de fichiers (navigateur, gestionnaire de fichiers, éditeur de texte, courriel, vidéos, musique, images, PDF), au lieu de 7 boutons écrits en dur (Zen, Firefox, Chromium, PCManFM-Qt, Dolphin, KWrite, Kate). Le type de fichier est limité à cette liste et l'application doit être installée et déclarer ce type avant d'être passée à `xdg-mime`.
- Paramètres : **fond d'écran** : sélecteur de fichier, aperçu, et vérification que le fichier est une image (JPEG, PNG, WebP, BMP, 100 Mo au plus) à la place du champ de chemin sans contrôle. Le chemin est aussi encodé correctement dans l'URL de l'image (un nom contenant `#` ou `%` n'était pas chargé).
- Paramètres : **Wi-Fi** : un réseau dont le nom contient « : » n'est plus tronqué (lecture correcte de la sortie de `nmcli`) ; un réseau vu par plusieurs bornes n'apparaît qu'une fois, avec son meilleur signal ; le réseau connecté est en tête ; limite portée de 12 à 30 réseaux.

- Paramètres : tout le réseau tient sur **une seule page défilante**, « Réseau, Wi-Fi & VPN » : état et Wi-Fi, réseaux à proximité (phrase secrète), connexions avec l'éditeur d'adresse IP, DNS, IPv6 et VPN, import d'un VPN, interfaces. L'entrée « Connexions & VPN » de la barre latérale disparaît ; `--page=17` ouvre la page réseau. **Changement visible.** Rendu vérifié dans un compositeur isolé avec une connexion ouverte ; clics non testés.

- Paramètres : **nouvelle page « Connexions & VPN »** (NetworkManager par `nmcli`) : liste des profils Ethernet, Wi-Fi, OpenVPN et WireGuard ; adresse IPv4 automatique (DHCP) ou fixe (adresse, préfixe, passerelle), serveurs DNS (IPv4 et IPv6, 3 au plus), ignorer les DNS du DHCP, IPv6 automatique ou désactivé, connexion automatique ; connecter, déconnecter, supprimer ; import d'un fichier `.ovpn` ou `.conf`. Valeurs vérifiées avant d'être données à `nmcli` (`NetworkConfig.h`, testé). **Wi-Fi** : un réseau protégé neuf demande sa phrase secrète, transmise par un fichier 0600 et non sur la ligne de commande. Lecture et rendu vérifiés sur le vrai NetworkManager en lecture seule ; **aucune modification n'a été appliquée à un réseau réel pendant les tests**.
- Paramètres : le changement de curseur envoie maintenant à KWin la notification de changement (`org.kde.KGlobalSettings.notifyChange`, type curseur) : écrire le fichier seul n'était pris en compte qu'à la connexion suivante. Les applications déjà ouvertes gardent leur curseur tant qu'elles ne sont pas relancées.

- Paramètres : audit complet (`docs/audit/SETTINGS_AUDIT.md`). **Souris et pavé tactile** : les réglages sont appliqués en direct par `org.kde.KWin.InputDevice` et enregistrés dans le groupe par appareil `[Libinput][vendeur][produit][nom]` ; ils étaient écrits dans `[Mouse]`, que KWin Wayland ne lit pas. **Texte indicatif** des champs de saisie (`AetherTextField` n'en dessinait aucun). **Autostart** : noms de fichier validés (une suppression pouvait sortir du dossier). **Recherche** sans accents. **Date, Heure & Région** : langue, format et fuseau lus depuis la session au lieu d'un texte français figé. **Raccourcis** : liste alignée sur la configuration réelle. Dépendance ajoutée : `KF6::ConfigCore`.
- Paramètres : nouvelles options. Curseur de la souris (thème et taille, appliqués en direct par KWin) et lumière nocturne (interrupteur et température) dans la page Apparence, qui défile maintenant. Non vérifié sur une vraie session : effet sur un pointeur, lumière nocturne et curseur en direct.

- Menu Démarrer : le menu flottait environ 80 px trop haut au-dessus du dock. Cause : sa zone exclusive valait 0, donc KWin le plaçait à partir de la zone réservée par le dock et la marge s'y ajoutait une seconde fois. Elle vaut maintenant -1 (position comptée depuis le bord de l'écran), et l'écart au dock est de 6 px, comme celui du dock au bord. Mesuré dans un compositeur isolé : 7 px entre le menu et la pilule, et entre le menu et la barre complète.

- Dock pilule : le contenu est recentré. L'heure avait une marge propre à droite en plus de celle de la pilule, ce qui décalait le contenu de 8 px (marges intérieures mesurées sur capture : 24 px à gauche, 34 px à droite ; après correction 24 et 26). Les marges haute et basse sont égales (12 px), la pilule est centrée sur l'écran au pixel près, et l'écart sous la pilule (10 px) est égal à celui entre le bas des fenêtres et la pilule (environ 11 px). Mesuré dans un compositeur isolé, sans fenêtre ouverte.

- Dock : après un passage de la barre complète à la pilule depuis les paramètres, une fenêtre maximisée passait derrière le dock (la zone réservée était perdue). Cause : la pilule suit la largeur de son contenu et chaque changement de largeur masquait puis réaffichait la surface ; plusieurs de ces cycles rapprochés faisaient perdre à KWin la zone réservée. Un simple changement de largeur est maintenant un redimensionnement, sans masquage. Mesuré dans un compositeur isolé avec une fenêtre maximisée : pilule, barre, pilule, barre, la fenêtre s'arrête à chaque fois au-dessus du dock (995 puis 1011 px sur 1080 ; avant : 1079 après la bascule vers la pilule). Les fenêtres plein écran ne sont pas testées.

- Dock : après plusieurs bascules entre pilule et barre complète, les icônes des applications s'étalaient sur toute la barre (reproduit sur deux écrans virtuels). Cause : deux ancrages horizontaux en conflit (`left` et `horizontalCenter`) pendant le changement de mode laissaient une largeur fixée qui subsistait après leur retrait. La rangée est maintenant placée par `x` et `width`. Après correction, la même séquence de cinq bascules garde les icônes groupées sur les deux écrans.

- Dock : `--pill` et `--distro-logo` ne fixent plus que l'état de départ ; le premier changement fait dans les paramètres reprend la main sur tous les écrans (un dock lancé avec `--pill` ignorait la fenêtre de paramètres toute la session). Les options en ligne de commande restent inchangées. Vérifié sur deux écrans virtuels (dock lancé avec `--pill`, réglage passé à la barre complète : les deux écrans suivent) ; le clic dans la fenêtre de paramètres n'est pas testé.

- Dock : le bouton « Barre » de la pilule passe par le réglage `AetherSettings.dockFullWidth` au lieu d'affecter directement `controller.fullWidth`. L'affectation directe supprimait la liaison avec les réglages sur l'écran cliqué seulement : cet écran ne suivait plus la fenêtre de paramètres ni l'autre écran. Vérifié sur deux écrans virtuels que les deux docks suivent le changement de réglage (pilule vers barre) ; le clic sur « Barre » n'est pas testé.

- Dock : les icônes des applications (épinglées et ouvertes seules) sont centrées verticalement dans la barre ; elles étaient accrochées en haut et se retrouvaient 1,5 à 3 px au-dessus du bouton Démarrer et de la zone de notification. Non vérifié visuellement.

- Dock : le cache d'identité des applications expire après 5 minutes et l'index des fichiers `.desktop` est alors relu ; un `.desktop` modifié ou supprimé pendant la session est pris en compte (nouvelle méthode `AppIdentityIndex::refresh()`, test `testAppIdentityRefreshPicksUpEditedEntries`). L'expiration elle-même (5 min) n'est pas testée.

- Barre système : les lecteurs MPRIS sont interrogés par `GetAll` avec une limite de 300 ms, sans introspection (un lecteur figé bloquait l'interface jusqu'à 25 s) ; les requêtes des icônes de la zone de notification partent en parallèle (attente de 300 ms au plus au lieu de la somme). Couvert par la compilation et les tests hors écran seulement, pas par un test avec un lecteur figé.

- Centre de contrôle : les commandes `kscreen-doctor` n'attendent plus indéfiniment (limite de 8 s au lieu de `QProcess::execute`), refusent un nom d'écran inconnu et bornent l'échelle entre 0,5 et 4. Non vérifié graphiquement.
- Les binaires installés ne dépendent plus de l'arbre de build : modules QML résolus relativement à l'exécutable et les 10 modules QML installés ; bibliothèques trouvées par RUNPATH relatif.
- La recherche de l'application Paramètres filtre à nouveau la liste.
- Les valeurs de `aetherrc` sont bornées aussi à la lecture.
- Les fenêtres Aether ont un `app_id` Wayland ; entrées `.desktop` pour Paramètres, la logithèque, le dock et le fond d'écran.
- La désinstallation retire tout ce que l'installation déploie ; `restorecon` ne concerne que les fichiers du projet.
- Chaque greffon QML porte le second nom (`lib<nom>.so`) que Debian et Ubuntu exigent : sans lui, les modules Aether n'étaient pas trouvés sur Ubuntu 26.04.
- Le script de session cherche l'agent polkit aux emplacements d'Arch Linux, de Debian, d'Ubuntu et d'openSUSE ; le rechargement à chaud accepte les autres noms de l'outil D-Bus de Qt ; installation et désinstallation reconnaissent `lib` et `lib/<architecture>`.
- Le lanceur démarre les applications Flatpak que les répertoires de données de la session ne listent pas.
- Chaque application garde sa propre entrée dans la barre des tâches : une entrée épinglée depuis la fenêtre d'une application (Konsole, par exemple) regroupait toutes les applications de la même famille, qui disparaissaient de la barre (Discover notamment).
- Le menu, le panneau de configuration et le sélecteur de disposition s'ouvrent sur l'écran de la barre qui les demande ; lancés par un raccourci clavier, sur l'écran actif. Le bouton Démarrer de l'écran secondaire ouvrait le menu sur l'écran principal.
- Un menu déjà ouvert sur un autre écran s'installe sur celui de la barre où l'on vient de cliquer ; `Meta` seule demande à KWin quel écran est actif avant de basculer le menu.

### Sécurité

- Sécurité : `InvokeAction` et `CheckSystemUpdates`, extensions d'Aether ajoutées à l'interface `org.freedesktop.Notifications`, ne répondent plus qu'aux composants Aether (exécutable de l'appelant nommé `aether-*`, lu via `/proc`). Une application sandboxée, qui peut parler à cette interface, pouvait sinon simuler un clic sur l'action de la notification d'une autre application et lancer la logithèque ou une vérification `dnf`. Les méthodes standard de la spécification restent ouvertes. Vérifié sur un bus privé : `busctl` reçoit « Access denied » pour les deux méthodes et `GetCapabilities` répond encore ; le chemin autorisé (panneau de contrôle vers dock) n'est pas testé de bout en bout, seulement la règle de nom (`testOnlyAetherBinariesMayCallTheAetherNotificationMethods`).

- Bureau : les noms des icônes du bureau (noms de fichiers, donc contrôlables de l'extérieur) sont affichés en texte brut, sans interprétation HTML.
- Les lanceurs `.desktop` du Bureau ne s'exécutent au double-clic que s'ils portent le bit exécutable (comme Plasma et GNOME) ; sinon ils s'ouvrent comme un simple fichier.
- Le nom d'un nouveau dossier du Bureau ne peut plus en sortir (`../x`, `..`) ; test ajouté dans `tst_components`.
- Déconnexion, veille, redémarrage et extinction demandent une confirmation (panneau, lanceur, Paramètres).
- Les 21 textes du panneau de contrôle, des Paramètres et de la logithèque qui affichent du contenu venant d'autres programmes sont rendus en texte brut. Dans le dock aussi : info-bulles des applications, des icônes de notification et du réseau (le nom d'un point d'accès Wi-Fi est choisi par son émetteur), aperçu des fenêtres.
- Les tailles des icônes de notification envoyées par les autres programmes sont vérifiées avant conversion : un dépassement d'entier permettait d'écrire au-delà d'un tampon du dock.
- La bascule lanceur/panneau ne peut plus arrêter un processus étranger (`pkill -f` ancré au chemin exact).
- Le dock ferme les fenêtres à la demande par l'identifiant des processus qu'il a relevés ; `pkill` n'est plus utilisé. Un `pkill` par motif, lancé juste avant la nouvelle instance, la rattrapait aussi (6 fois sur 6 dans une sonde).
- Les champs de la page Dépôts de la logithèque sont validés avant d'atteindre une commande (dont une exécutée en root) ; seules les URL `https` sont acceptées.

### Corrigé (revue du code non commité)
- Bouton Démarrer (et panneau, dispositions) : le lanceur se ferme seul dès qu'il perd le focus, ce que provoque déjà l'appui sur le bouton ; au relâchement le dock n'en trouvait plus et en rouvrait un au lieu de fermer. Le dock relève maintenant les fenêtres ouvertes à l'appui. Corrigé d'après l'analyse du code et le journal ; non vérifié à l'écran.
- Le dock cherchait les fenêtres déjà ouvertes avec `pgrep -f`, mesuré entre 80 et 460 ms sur cette session pour un délai toléré de 300 ms : un délai dépassé faisait croire le lanceur fermé, et le clic en ouvrait un deuxième au lieu de le fermer. La recherche lit maintenant `/proc` (quelques millisecondes, sans bloquer l'interface).
- Menu contextuel des icônes de notification : le dock transmettait des coordonnées relatives à sa propre fenêtre ; l'application ouvrait donc son menu au mauvais endroit. Il reçoit maintenant des coordonnées d'écran (centre de l'icône, bord de la barre). Non vérifié à l'écran.
- Les vérifications de mises à jour (dnf, Flatpak) ne restent plus bloquées si le programme est absent ou ne répond pas : erreur de démarrage prise en compte, arrêt après 3 minutes. Pas de test dédié.
- Panneau de contrôle : ancrage redondant dans un `ColumnLayout` supprimé (avertissement `qmllint`).

### Modifié (langue)

- Menu Démarrer : il s'ouvre selon le mode du dock. Barre complète : au-dessus de l'extrémité gauche de la barre. Pilule : centré sur l'écran, juste au-dessus de la pilule. Dock en haut : le menu s'accroche en haut, sous le dock. Avant, il s'ouvrait toujours en bas à gauche, à 10 px du bord, ce qui le plaçait loin de la pilule centrée et par-dessus la barre. La position est calculée par `launcherPlacementFor` (test `testStartMenuOpensNextToTheDockInItsCurrentMode`) ; `AetherSettings` est exporté pour que le lanceur lise la configuration. **Changement visible.** Rendu vérifié dans un compositeur isolé en pilule et en barre ; dock en haut non rendu, seulement testé.

- Dock : l'écart entre le bas d'une fenêtre maximisée et le dock passe d'environ 7 px à 2 px, en pilule comme en barre complète. KWin réserve la zone exclusive plus la marge du bord ; la marge était comptée deux fois. La zone vaut maintenant la hauteur du dock plus 2 px. **Changement visible.** Mesuré dans un compositeur isolé, pilule, barre, pilule, barre : la fenêtre s'arrête toujours 2 px au-dessus du dock.

- Dock pilule : la marge entre la pilule et le bord de l'écran passe de 10 à 6 px, comme celle de la barre complète : la pilule descend de 4 px (environ 1 mm), et les fenêtres maximisées descendent d'autant. **Changement visible.** Mesuré dans un compositeur isolé : pilule à 6 px du bord, fenêtre maximisée à 7 px au-dessus de la pilule, y compris après une bascule barre vers pilule. Les tests du point d'ancrage du menu suivent la nouvelle marge.

- Langue : l'heure et la date du dock, du panneau de contrôle et des paramètres suivent les formats de la langue de la session (24 h ou AM/PM, ordre de la date) au lieu de `HH:mm` et `jj/mm/aaaa` fixes. En français le rendu ne change pas, sauf la date du panneau et des paramètres, qui suit le format long de la langue. Compilation et tests hors écran seulement ; rendu non vérifié en anglais.

- Dock pilule : le bouton texte « Barre » et le bouton « ✕ » sont retirés ; la cloche des notifications (avec compteur) et l'heure sont ajoutées, et mènent aux mêmes pages du panneau de contrôle que la barre complète. **Changement visible :** le choix pilule ou barre complète se fait uniquement depuis les paramètres ; le bouton « ✕ » faisait quitter le dock, ce qui met fin à la session (`aether-session-init` ne le relance pas). Rendu vérifié dans un compositeur isolé ; les clics ne sont pas testés.
- Les noms et commentaires des fichiers `.desktop` suivent la langue de la session (`Name[ll_CC]`, puis `Name[ll]`, puis `Name`) dans le lanceur, la barre des tâches, le Bureau et Paramètres, au lieu de `Name[fr]` codé en dur. Une session non française voit désormais les noms de sa langue ; test ajouté (`DesktopEntryLocale.h`).

### Modifié
- Le shell passe à un jeu de 16 icônes SVG embarqué, monochrome, indépendant du thème d'icônes de la machine (fin des emoji et des glyphes manquants dans le panneau de contrôle).
- Couleurs d'accent et de danger conformes à WCAG AA pour le texte blanc ; texte noir sur accent en contraste élevé.
- La session ne force plus la locale ni la disposition clavier choisies à l'identification (français par défaut).
- La reprise sur plantage du dock attend 0,5 s, puis 1, 2, 4, 8 s (au lieu de 0,5 s en boucle) et laisse une trace dans le journal. Le délai est calculé par le shell seul : sans `awk`, il devenait vide et le dock était relancé aussitôt (528 fois en 3 s dans un test).

### Tests
- 4 cas de plus dans `tst_shell_controllers` (21 en tout, 17 C++ + 4) : ouverture puis fermeture d'une fenêtre utilitaire, clic après fermeture spontanée (vérifié par mutation : les deux tests échouent sans la correction), appui consommé une seule fois, position d'attache du menu des icônes de notification. Un exécutable factice (copie de `sleep`) remplace le vrai lanceur.
- 20 cas (7 QML, 13 C++) au lieu de 11 ; test de relocalisation de l'installation.
- Les tests apportent eux-mêmes les exécutables et les entrées d'application qu'ils cherchent, et les retirent quoi qu'il arrive : la suite exigeait auparavant que Dolphin, Konsole, Kate, Spectacle et plasma-systemmonitor soient installés.
- Cinq cas de plus dans `tst_components` (icônes de notification, entrées épinglées) et deux dans `tst_shell_controllers` (écran demandé par une barre, fenêtre d'un écran fermée ou remplacée) : 24 cas (7 QML, 17 C++).
- Recette du compositeur isolé à deux écrans, sans activation de service ni montage partagé avec la session (`docs/testing/TEST_STRATEGY.md` §4) ; scénario de 14 contrôles pour les fenêtres à la demande (`docs/testing/TEST_RESULTS.md` §8).

## [0.1.0-m0] - 2026-11-29
### Ajouté
- Audit complet de Fedora 45 (`docs/AUDIT_FEDORA.md`).
- Matrice des dépendances vérifiée (`docs/DEPENDENCIES.md`) et script d'installation sécurisé (`scripts/install-development-dependencies.sh`).
- 12 skills Antigravity spécialisés dans `.agents/skills/` et inventaire (`docs/SKILLS_INVENTORY.md`).
- Règles permanentes du projet (`.agents/rules/AGENTS.md`).
- Structure complète du monorepo et squelette `CMakeLists.txt`.
- Fondations du Design System (`docs/DESIGN_SYSTEM.md`), stratégie de tests (`docs/TESTING_STRATEGY.md`) et feuille de route (`docs/ROADMAP.md`).

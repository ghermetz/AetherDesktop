# Revue de fiabilité — Aether Desktop

**Date :** 2026-11-30 · **Commit :** `3db8288`.
Pour chaque scénario demandé par le brief : comportement attendu, comportement réel **lu dans le code** (ou **observé** dans le compositeur isolé), sévérité. Les scénarios marqués « non exercé » n'ont pas pu être provoqués sans toucher la session live.

---

## 1. Résumé

Le découpage en processus protège ce qui compte : **le compositeur et les applications ne tombent pas** si un composant du shell meurt, et la boucle de session relance le dock. En revanche, le projet n'a **aucune stratégie d'erreur** : aucun des appels de sous-processus asynchrones n'a de délai, aucun code de sortie n'est contrôlé, rien n'est journalisé. Un service absent, lent ou défaillant se traduit donc par une interface figée ou un affichage faux, jamais par un message. Trois risques pèsent plus lourd que les autres : un dock qui concentre quatre fonctions critiques, une boucle de redémarrage sans limite, et six actions qui terminent la session en un clic.

| Thème | Verdict |
| :--- | :--- |
| Isolation des composants | Partielle : 7 processus, mais notifications + zone système + barre + lancement dans le dock |
| Reprise après plantage | Présente pour le dock (0,5 s), absente pour les surfaces éphémères (comportement normal) ; **sans délai croissant** |
| Gestion des erreurs | **Absente** : 2 `qWarning` dans 10 786 lignes |
| Délais d'attente | Uniquement sur 4 appels **bloquants** (trois `waitForFinished(1500)`, un `waitForFinished(300)`) ; **aucun** sur les appels asynchrones ; six `execute()` sans plafond |
| Propagation d'erreur à l'interface | Absente |
| États vides / de chargement / d'erreur | Rarement présents ; le seul état visible de la logithèque est un « à jour » qui peut être faux |

---

## 2. Scénarios

### 2.1 Un service est absent (NetworkManager, BlueZ, PipeWire, KWin, KGlobalAccel)

| Attendu | Réel |
| :--- | :--- |
| L'interface se dégrade proprement et l'indique | **Outil absent** (`nmcli`, `wpctl`) : la lecture est gardée par `findExecutable`, mais la vue garde ses valeurs par défaut (« Hors ligne », volume 75 %) sans message ; les setters n'ont **aucune garde**. `bluetoothctl` absent : `bluetoothAvailable = false`, correct. `kscreen-doctor` absent : retour silencieux. KGlobalAccel absent : raccourcis globaux morts, sans diagnostic. **Sév. P2** — vérifié |

### 2.2 La connexion réseau échoue ou est lente

| Attendu | Réel |
| :--- | :--- |
| Message « hors ligne », réessai | Logithèque : `dnf`/`flatpak`/`snap` sans délai ; le code de sortie est ignoré → l'onglet Mises à jour affiche **« Toutes vos applications sont à jour »** en cas d'échec. L'indicateur « occupé » peut rester bloqué à vie si un enfant ne démarre pas (`StoreBackend.cpp:43-61`). **Sév. P2** — vérifié |

### 2.3 Un périphérique se déconnecte (Bluetooth, écran)

| Attendu | Réel |
| :--- | :--- |
| L'interface suit, sans état incohérent | Bluetooth : les listes sont relues après chaque action, mais un échec de démarrage peut laisser `m_bluetoothScanning` à vrai (bouton « Rechercher » désactivé) — *soupçonné*. Écran débranché : les fenêtres du dock et du fond d'écran sont bien fermées (`screenRemoved`), mais Paramètres relance un `kscreen-doctor` **bloquant** puis abandonne le brouillon de disposition **sans avertissement** (`SettingsWindow.qml:659-662`). **Sév. P2** — vérifié / soupçonné |

### 2.4 Une application plante

| Attendu | Réel |
| :--- | :--- |
| Pas d'impact sur le shell | Conforme : les applications sont des clients séparés ; le dock retire la fenêtre via `PlasmaWindow::unmapped`. **Non exercé** |

### 2.5 Un composant du shell plante

| Attendu | Réel |
| :--- | :--- |
| Redémarrage, sans tempête | Dock : `aether-session-init` le relance après **0,5 s, indéfiniment, sans délai croissant** — un défaut au démarrage (QML cassé, module introuvable — voir T01) donne une boucle à 2 Hz et un écran sans barre. Un plantage du dock emporte **notifications, zone système, barre des tâches et service `org.aether.Shell`** à la fois. Le dock tué par `SIGTERM` (code 143) **termine la session**. **Sév. P2** — vérifié |

### 2.6 La configuration devient invalide

| Attendu | Réel |
| :--- | :--- |
| Valeurs bornées, retour aux défauts | `glassOpacity` et les tailles du dock sont bornées **à l'écriture seulement** : une valeur hors bornes lue dans `aetherrc` est chargée telle quelle (`AetherSettings.cpp:99-133`). `themeMode` n'est jamais validé. `pinnedAppsJson` invalide : ignoré, la liste par défaut reste en place (correct). Fichier absent : recréé avec les défauts (correct). **Sév. P3** — vérifié |

### 2.7 Un écran est débranché

| Attendu | Réel |
| :--- | :--- |
| Les surfaces suivent | Dock et fond d'écran : oui (une fenêtre par écran, fermeture propre). Mais `org.aether.Shell` est enregistré par le contrôleur du **premier** écran : sa disparition peut laisser le nom de service sans objet → raccourci `Meta` mort. Lanceur et dispositions ne ciblent aucun écran (`setScreen` absent). **Sév. P2** — *soupçonné* (non testé multi-écran) |

### 2.8 Un sous-processus ne répond pas

| Attendu | Réel |
| :--- | :--- |
| Délai, annulation, message | Aucun site asynchrone n'a de délai. `nmcli` bloqué → le dock lance **deux processus de plus toutes les 5 secondes** (`DockWindow.qml:250-255`). Six sites bloquants n'ont pas de plafond (`QProcess::execute`). **Sév. P1** (T04) — vérifié, gel non reproduit sur ce poste |

### 2.9 Fermeture de l'utilisateur

| Attendu | Réel |
| :--- | :--- |
| Confirmation, chemins propres | Déconnexion, extinction, redémarrage : **un clic**, sans confirmation, à 4 endroits. Verrouillage : **inexistant** (T02). **Sév. P1** — vérifié |

### 2.10 Écritures de fichiers

| Attendu | Réel |
| :--- | :--- |
| Atomique, dans XDG | `notifications.json` écrit par troncature (`WriteOnly\|Truncate`) : une interruption laisse un fichier vide ou partiel → toutes les notifications perdues au redémarrage. `aetherrc` écrit via `QSettings` (synchronisé à chaque setter). **Sév. P2/P3** — vérifié |

---

## 3. Mesures d'exécution (compositeur isolé, 1920×1080, AMD RX 7600)

| Indicateur | Valeur | Commentaire |
| :--- | :--- | :--- |
| Les 8 binaires démarrent | oui, tous | aucun avertissement QML, aucun `TypeError` sur stderr au démarrage |
| Première image rendue | 0,14 s (fond) · 0,20 s (galerie) · 0,27–0,36 s (autres) | aucun gel observé au démarrage sur ce poste |
| Rendu au repos | 0 image en 2 s pour tous les composants, sauf le lanceur : ≈ 5 images (clignotement du curseur de recherche, 500 ms) | aucun rendu continu |
| Mémoire au repos du dock | 65,3 → 65,4 MiB sur 5 min | **aucune fuite au repos** |
| Threads au repos | dock 19–23 · Paramètres 27 · lanceur 27 | dock de la session live : 63–70 après une heure |
| Processus fantômes après les essais | aucun | vérifié après chaque passe |

---

## 4. Recommandations

1. **Un seul utilitaire de sous-processus** : `run(program, args, {délai, rappel de fin, journalisation})` remplaçant les ~25 sites existants ; toute la lecture en asynchrone, aucun `waitForFinished`/`execute` sur le thread GUI.
2. **Journalisation** : `QLoggingCategory("aether.<module>")`, au moins un avertissement par échec (code de sortie, stderr, erreur D-Bus).
3. **Boucle de session** : délai croissant (0,5 → 1 → 2 → 4 s), plafond, et une issue visible (notification, journal) si le dock ne tient pas.
4. **Confirmation** de toute action de session (voir `SECURITY_AUDIT.md`, T03) ; un verrouillage d'écran réel (T02).
5. **`QSaveFile`** pour `notifications.json` ; validation à la lecture dans `AetherSettings`.
6. **États de chargement / vide / erreur** dans chaque liste asynchrone (Wi-Fi, Bluetooth, mises à jour, dépôts, résultats de recherche).
7. Sortir les notifications et la zone système du dock, ou au minimum documenter ce choix et ses conséquences (voir `docs/architecture/ARCHITECTURE_REVIEW.md`).

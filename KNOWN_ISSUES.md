# Problèmes connus

État au 2026-12-09, branche `audit/professionalization`. Ce fichier ne liste que ce qui reste ouvert ;
ce qui a été corrigé est dans [`CHANGELOG.md`](CHANGELOG.md).

## À vérifier graphiquement (non testé en session réelle)

Aucune injection d'entrée n'est disponible dans l'environnement d'audit : ces correctifs sont couverts par
des tests hors écran, pas par un clic réel.

- Bouton Démarrer : clic lent et clic rapide (ouverture au premier clic, fermeture au second).
- Clic droit sur une icône de la zone de notification : le menu doit s'aligner sur la barre des tâches.
- Page Affichage du centre de contrôle : échelle, écran principal, positions (`kscreen-doctor`).
- Raccourcis `Meta+W` et `Meta+Tab` (vue d'ensemble) et icônes du bureau sur l'écran principal.
- Aucune vérification dans un `kwin_wayland` imbriqué n'a été faite pour les changements non commités.

## Paramètres

Les lacunes de la fenêtre de paramètres sont listées par priorité dans `docs/audit/SETTINGS_AUDIT.md` §4 :
Wi-Fi protégé sans mot de passe, disposition du clavier, fuseau et langue en lecture seule, applications par défaut
figées, mise en veille et résolution d'écran absentes, interface en français uniquement.

## Plein écran

Mesuré dans un `kwin_wayland` virtuel (dock en pilule et en barre) :

- Fenêtre plein écran **active** : elle recouvre entièrement le dock, qui revient quand elle se ferme.
- Fenêtre plein écran **sans le focus** (par exemple une vidéo sur un écran pendant qu'on tape sur l'autre) :
  le dock réapparaît par-dessus. C'est le comportement normal de KWin, pas un défaut du dock. Le cacher aussi
  dans ce cas demanderait d'exposer l'état plein écran des fenêtres par écran dans `WindowTrackerModel`.

Testé avec une fenêtre Qt de test, pas avec un lecteur vidéo réel.

## Robustesse

MPRIS et lecture des icônes de la zone de notification : bornés à 300 ms et en parallèle (voir `CHANGELOG.md`), mais pas testés avec un lecteur figé.

| Sujet | Détail | Piste |
| :--- | :--- | :--- |
| Centre de contrôle | Les commandes `kscreen-doctor` restent synchrones (limite de 8 s) et gèlent l'interface pendant ce temps. | Exécution asynchrone. |

## Sécurité

`InvokeAction` et `CheckSystemUpdates` sont réservées aux composants Aether (voir `CHANGELOG.md`). Le chemin
autorisé (panneau de contrôle vers dock) n'est pas testé de bout en bout, seulement la règle de nom.

## Livrables

- `ROADMAP.md` n'est pas à la racine : voir [`docs/ROADMAP.md`](docs/ROADMAP.md).
- Les daemons Rust (`services/`) sont planifiés, pas livrés.
- Rien n'est installé : les binaires de `/usr/local/bin` ne contiennent pas les derniers correctifs
  (voir `docs/INSTALLATION.md`).

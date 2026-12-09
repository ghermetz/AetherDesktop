# Améliorations — Aether Desktop

Récapitulatif des changements de la passe d'audit (`audit/professionalization`). Chaque entrée est détaillée dans
[`CHANGELOG.md`](CHANGELOG.md) ; les propositions non réalisées sont dans [`docs/ROADMAP.md`](docs/ROADMAP.md) et
[`KNOWN_ISSUES.md`](KNOWN_ISSUES.md).

## Dock et menu Démarrer

- Bascule pilule ↔ barre complète depuis les paramètres, immédiate sur tous les écrans.
- Icônes centrées, rangée placée sans ancrages concurrents (plus d'étalement après des bascules).
- Fenêtres maximisées toujours au-dessus du dock (zone réservée conservée) avec 2 px d'écart ; dock à 6 px du bord.
- Pilule : cloche des notifications avec compteur et heure suivant la langue de la session.
- Menu Démarrer ouvert selon le mode du dock (centré sur la pilule, à gauche sur la barre complète, en haut si le dock l'est).
- Bouton Démarrer : plus de course entre le menu qui se ferme seul et la détection d'un menu déjà ouvert.

## Sécurité

- Textes externes affichés en texte brut (infobulles, noms des icônes du bureau).
- Lanceurs du bureau exécutés seulement s'ils sont exécutables ; noms de dossier assainis.
- `InvokeAction` et `CheckSystemUpdates` réservées aux composants Aether.
- `kscreen-doctor` borné dans le temps, noms d'écran validés, échelle bornée.

## Robustesse

- Vérifications de mises à jour : plus d'état bloqué.
- Lecteurs MPRIS et icônes de la zone de notification : appels D-Bus bornés (300 ms) et parallèles.
- Cache d'identité du dock : expiration à 5 minutes.

## Langue et intégration

- Noms `.desktop` localisés selon la langue de la session, formats d'heure et de date de la session.
- Icônes d'application, raccourcis `Meta+W` et `Meta+Tab`, installation et désinstallation symétriques.

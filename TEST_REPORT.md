# Rapport de tests — Aether Desktop

État au 2026-12-09, branche `audit/professionalization`. Méthode et recettes : [`docs/testing/TEST_STRATEGY.md`](docs/testing/TEST_STRATEGY.md) ;
résultats détaillés : [`docs/testing/TEST_RESULTS.md`](docs/testing/TEST_RESULTS.md).

## Tests automatisés (hors écran)

`QT_QPA_PLATFORM=offscreen ctest` dans `build-audit-resume/` : **4 suites sur 4 réussies**.

| Suite | Cas réussis | Couvre |
| :--- | :--- | :--- |
| `tst_components` | 15 | identité des applications et rafraîchissement, icônes du bureau, notifications, analyse `dnf`/Flatpak, icônes de la zone de notification, langue des `.desktop`, placement du menu Démarrer, règle d'appelant D-Bus |
| `tst_shell_controllers` | 18 | contrôleur du dock (ancrage du menu en coordonnées d'écran, bascule d'un utilitaire), réglages, modèles |
| `tst_design_system` | 9 | jetons et composants du design system |
| `appstreamtest` | 1 | métadonnées AppStream |

Un test a été vérifié par mutation (il échoue quand on réintroduit le défaut qu'il doit détecter).

## Vérifications dans un compositeur isolé

`kwin_wayland --virtual` à deux sorties, bus de session privé, espace de noms de montage (recette de
`docs/testing/TEST_STRATEGY.md` §4) :

- dock en pilule et en barre complète sur deux écrans, bascules répétées depuis le fichier de configuration ;
- fenêtre maximisée : elle s'arrête 2 px au-dessus du dock dans les deux modes, y compris après plusieurs bascules ;
- fenêtre plein écran : elle recouvre le dock quand elle est active ; le dock réapparaît par-dessus quand elle perd le focus ;
- menu Démarrer : centré au-dessus de la pilule, à gauche au-dessus de la barre complète ;
- méthodes D-Bus `InvokeAction` et `CheckSystemUpdates` : `busctl` reçoit « Access denied », `GetCapabilities` répond.

## Non vérifié

- Clics réels (bouton Démarrer en clic lent et rapide, menu des icônes de la zone de notification, boutons des
  paramètres) : aucune injection d'entrée disponible.
- Chemin légitime des méthodes D-Bus réservées (panneau de contrôle vers dock), seulement la règle de nom.
- Fenêtres plein écran avec un vrai lecteur vidéo, dock en haut de l'écran (rendu).
- Performance : aucune mesure nouvelle (`docs/performance/` inchangé).

Voir aussi [`KNOWN_ISSUES.md`](KNOWN_ISSUES.md).

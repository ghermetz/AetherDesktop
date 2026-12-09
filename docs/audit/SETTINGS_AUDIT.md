# Audit de la fenêtre de paramètres (`aether-settings`)

Date : 2026-12-09. Périmètre : `apps/control-center/` (`SettingsWindow.qml`, `SystemInfoHelper.*`, `main.cpp`) et
les composants qu'il utilise (`SystemTrayBackend`, `AetherSettings`, `AetherTextField`).
Méthode : lecture du code, relevé de tous les gestionnaires d'action par page, vérification en lecture seule de
l'API D-Bus de KWin sur la session en cours, rendu dans un `kwin_wayland` virtuel isolé (recette de
`docs/testing/TEST_STRATEGY.md` §4). Aucun clic réel n'a pu être injecté.

## 1. Vue d'ensemble

17 pages en 6 sections. Fenêtre de 1060 × 700 (minimum 820 × 540), recherche dans la barre latérale.

| Page | Contenu | Réel ou lecture seule | État |
| :--- | :--- | :--- | :--- |
| 0 Apparence & Verre | thème, transparence, flou, animations, fond d'écran, **curseur**, **lumière nocturne** | réel | complété (voir §3) |
| 1 Barre & Dock | mode pilule/barre, position, alignement, hauteur, marges, arrondi, logo, applications épinglées | réel, suit tous les écrans | corrigé lors de cette passe (bascule en direct) |
| 2 Écrans & Fenêtres | position, principal, échelle, dispositions | réel (`kscreen-doctor`) | durci (noms validés, durée bornée) |
| 3 Réseau, Wi-Fi & VPN | état, Wi-Fi (phrase secrète), profils, IP fixe ou DHCP, DNS, IPv6, VPN, interfaces, sur une seule page | réel (`nmcli`) | **complété** |

| 4 Clavier & Raccourcis | disposition du clavier, liste de raccourcis | disposition réelle, raccourcis en lecture seule | **disposition ajoutée** ; raccourcis non modifiables |
| 5 À propos | système, noyau, CPU, mémoire | lecture seule | correct |
| 6 Bluetooth | activer, rechercher, connecter | réel (BlueZ) | non audité en profondeur |
| 7 Son | sortie/entrée par défaut, volume, muet | réel (`wpctl`) | non audité en profondeur |
| 8 Alimentation & Session | profil d'énergie, verrouiller, fermer, redémarrer, éteindre | réel | **lacune** : pas de mise en veille ni d'écran |
| 9 Notifications | ne pas déranger, liste, effacer | réel | **lacune** : pas de réglage par application |
| 10 Applications | liste, lancer, épingler | réel | correct |
| 11 Date, Heure & Région | horloge, langue, fuseau | lecture seule | texte français figé corrigé ; **réglages absents** |
| 12 Souris & Pavé tactile | vitesse, profil, défilement, gaucher, toucher pour cliquer | réel | **corrigé** : n'avait aucun effet sous Wayland (§2) |
| 13 Démarrage automatique | liste, activer, ajouter, retirer | réel | durci (noms de fichier validés) |
| 14 Applications par défaut | 8 types de fichiers, applications installées | réel (`xdg-settings`, `xdg-mime`) | **complété** (liste dynamique) |
| 15 Utilisateurs & Sécurité | compte, SELinux, pare-feu | lecture seule | acceptable ; aucune action |
| 16 Stockage & Disques | volumes, espace | lecture seule | acceptable |

## 2. Défauts trouvés et corrigés

| # | Gravité | Défaut | Correction |
| :--- | :--- | :--- | :--- |
| S1 | élevée | **Souris et pavé tactile sans effet sous Wayland.** Les clés étaient écrites dans `[Mouse]` de `kcminputrc` (clés X11). KWin Wayland lit un groupe par appareil, `[Libinput][vendeur][produit][nom]`, et expose chaque appareil sur D-Bus. Le fichier de la session en cours ne contenait d'ailleurs que le groupe `[Mouse]`, jamais lu. | Application en direct par `org.kde.KWin.InputDevice` sur chaque pointeur, et enregistrement dans le groupe par appareil (KConfig, notification activée). Seules les options que l'appareil annonce sont écrites. L'option « toucher pour cliquer » n'est plus affichée sans pavé tactile. |
| S2 | élevée | **Champs de saisie sans texte indicatif.** `AetherTextField` dérive de `QtQuick.Templates.TextField`, qui ne dessine pas son `placeholderText`. Tous les champs du bureau paraissaient vides (recherche des paramètres, chemin du fond d'écran…). | Un élément texte dessine le texte indicatif quand le champ est vide. |
| S3 | moyenne | **Les 5 thèmes de curseur Aether étaient livrés et installés, mais impossibles à choisir** ; le mot-clé « curseur » de la recherche menait à une page qui n'en parlait pas. | Carte « Curseur de la souris » : thèmes trouvés dans les dossiers d'icônes (dossier `cursors`), taille 16 à 64 px, écrits dans `kcminputrc [Mouse]` (appliqués en direct par KWin). |
| S4 | moyenne | **Page Date, Heure & Région : « Français (fr_FR) · Format 24 heures » écrit en dur**, faux dans toute autre langue. | Langue, format 12/24 h et fuseau lus depuis la session. |
| S5 | moyenne | **Liste de raccourcis fausse et incomplète** (Super seul, terminal « konsole » alors que `foot` est lié, vue d'ensemble, Alt+Tab, plein écran, bureaux virtuels absents). | Liste alignée sur `kglobalshortcutsrc` (18 entrées). |
| S6 | moyenne | **`removeAutostartApp("../../x.desktop")` pouvait supprimer un fichier hors de `~/.config/autostart`** ; `setAutostartEnabled` et `addAutostartApp` acceptaient aussi un chemin. | Le nom doit être un nom de fichier simple se terminant par `.desktop`. |
| S7 | basse | La recherche de la barre latérale ignorait les accents dans les mots-clés (« thème » ne trouvait pas « theme »). | Comparaison sans casse ni accents ; mots-clés ajoutés. |
| S8 | basse | La page Apparence ne tenait pas dans la plus petite fenêtre une fois la page enrichie. | Page défilante. |

## 3. Options ajoutées

- **Curseur** : thème et taille (page Apparence).
- **Lumière nocturne** : interrupteur et température 2500 à 6000 K, mode constant, par `kwinrc [NightColor]`
  (page Apparence). Le mode constant ne demande ni position ni horaires.
- **Langue, format d'heure et fuseau** affichés (page Date, Heure & Région).

Dépendance ajoutée : `KF6::ConfigCore` (déjà présent dans toute installation KDE ; `find_package(KF6 … Config)`).

## 4. Lacunes restantes (par priorité)

| Prio | Lacune | Piste |
| :--- | :--- | :--- |
| fait | Wi-Fi protégé neuf et réseau avancé (IP fixe, DNS, VPN) : page Connexions & VPN et phrase secrète dans la page Wi-Fi. Reste à faire : WPA-Enterprise, réseau caché, partage de connexion, proxy, adresse MAC aléatoire, DNS sur TLS. | Étendre `NetworkManagerHelper`. |
| P1 | **Disposition du clavier** absente (aucune page n'en parle ; `kxkbrc` est livré). | Lire et écrire `kxkbrc [Layout]` et appeler `org.kde.keyboard`. |
| P1 | **Fuseau horaire, langue, formats : lecture seule.** | `timedatectl set-timezone` demande Polkit : à proposer avec le protocole du projet (explication, sauvegarde, retour arrière). |
| P2 | **Applications par défaut : boutons figés** (Zen, Firefox, Chromium, PCManFM-Qt, Dolphin, KWrite, Kate), sans lien avec ce qui est installé ; pas de client mail, terminal, lecteur de médias. | Lister les applications installées qui déclarent le type MIME ou la catégorie. |
| P2 | **Alimentation : ni mise en veille ni extinction de l'écran, ni action à la fermeture du capot.** | `powerdevilrc` ou `logind` selon ce que la session fournit ; à vérifier d'abord. |
| P2 | **Écrans : pas de résolution, fréquence, rotation** (échelle, position et écran principal seulement). | `kscreen-doctor output.<nom>.mode.<id>`. |
| P2 | **Dock : pas de masquage automatique** (voir `KNOWN_ISSUES.md`, plein écran). | À décider. |
| P2 | **Notifications : pas de réglage par application**, ni de durée, ni de position. | Étendre `SystemTrayBackend`. |
| P2 | **Fond d'écran : champ texte sans sélecteur de fichier ni validation** (un chemin quelconque est enregistré). | Boîte de dialogue de fichier, test d'existence et de type image. |
| P3 | **Accessibilité** : pas de taille du texte ni de mise à l'échelle des polices (seulement contraste élevé et animations réduites). | Page dédiée. |
| P3 | **Chaînes en français seulement** (`qsTr` sur du français, aucun fichier de traduction) : une session en anglais affiche l'interface en français. | Fichiers `.ts`. |
| P3 | Couleur d'accent non modifiable ; thème clair/sombre automatique selon l'heure absent. | À concevoir avec le design system. |
| P3 | Les curseurs des sliders de vitesse appliquent à chaque pas (écriture du fichier de configuration à chaque déplacement). | Appliquer au relâchement. |

## 5. Vérifications

- Hors écran : 4 suites sur 4 réussies ; `tst_components` couvre les noms de périphérique, les noms de fichier
  d'autostart, les bornes (vitesse, taille de curseur, température), la découverte des thèmes de curseur et la
  détection du format 12 heures.
- Compositeur isolé : pages Apparence (thèmes de curseur, taille, lumière nocturne) et Date, Heure & Région rendues ;
  texte indicatif visible dans la barre de recherche.
- **Non vérifié** : effet réel sur un pointeur (aucune souris virtuelle dans le compositeur isolé : le chemin D-Bus
  est écrit d'après l'interface lue en lecture seule sur la session en cours), effet de la lumière nocturne, changement de
  curseur en direct, clics sur les boutons de la page.

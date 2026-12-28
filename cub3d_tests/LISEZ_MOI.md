# cub3D — Banc d'essai destructif (mandatory)
**42 · Sujet v12.0 · 27 décembre 2026**

**165 scénarios** : 127 rejets obligatoires, 23 cartes valides, 15 cas exploratoires (5 rejets, 10 cartes valides). Les tests n'ont pas besoin de modifier tes sources. Ils utilisent des textures XPM originales générées pour ce banc, et pas tes textures de jeu. L'archive ne contient pas de correction du moteur.

## 1. Démarrer en cinq minutes (Linux / WSL + X11)

Décompresse l'archive à côté de ton projet ou dans ton dossier de projet (pas besoin de la committer).
Depuis la racine de ton dépôt, où se trouve ton Makefile :

```bash
make re
python3 cub3d_tests/run.py ./cub3D
```

Le lanceur exécute les 127 entrées invalides, chacune dans un nouveau processus, avec un délai de sécurité. Il travaille depuis son propre dossier pour que les chemins relatifs des textures restent corrects. Il ne change rien dans ton dépôt. S'il n'est pas placé sous le dépôt, remplace simplement `cub3d_tests/run.py` par son chemin.

**Ne lance pas les tests en tant que root.** Utilise le même environnement graphique que ton jeu. Sans DISPLAY, un échec MLX pourrait être confondu avec un rejet de parsing. Vérifie d'abord qu'une carte valide s'ouvre. Les tests ne sont pas faits pour simuler une pénurie de mémoire de toute la machine.
 
| Commande (depuis la racine du projet) | Usage |
|---|---|
| `python3 cub3d_tests/run.py ./cub3D --list` | Toutes les entrées |
| `python3 cub3d_tests/run.py ./cub3D --case rgb_` | Tests des couleurs |
| `python3 cub3d_tests/run.py ./cub3D --case m_` | Tests de fermeture et de syntaxe de map |
| `python3 cub3d_tests/run.py ./cub3D --case t_` | Échecs de chargement de textures |
| `python3 cub3d_tests/run.py ./cub3D --case fuzz_` | 24 mutations reproductibles |
| `python3 cub3d_tests/run.py ./cub3D --open v_spawn_n` | Lancer une carte valide pour inspection manuelle |
| `python3 cub3d_tests/run.py ./cub3D --include-exploratory` | Ajouter les entrées invalides/tolérances discutables |
| `python3 cub3d_tests/run.py ./cub3D --case m_unreachable_open` | Un cas particulièrement révélateur |

### Affichage automatique (facultatif)

Avec les outils X11 disponibles, le mode smoke vérifie que les cartes valides ouvrent une fenêtre et qu'ESC termine proprement le jeu. Le lanceur démarre automatiquement son propre écran virtuel Xvfb pour ne pas envoyer de touches sur ton bureau réel.

```bash
# Debian / Ubuntu, uniquement si les dépendances ne sont pas déjà installées :
sudo apt install xvfb xauth xdotool
python3 cub3d_tests/run.py ./cub3D --smoke
python3 cub3d_tests/run.py ./cub3D --smoke --include-exploratory
```

Pour tester uniquement les quatre orientations : `--smoke --case v_spawn_`.
Si ton gestionnaire de fenêtre/ta version MLX ne fonctionne pas sous Xvfb, utilise le mode manuel. Le smoke test ne prouve pas que la géométrie et les textures sont correctes : il vérifie l'ouverture, la survie pendant un court instant, ESC et le statut de sortie. Xvfb n'est pas représentatif des performances du serveur graphique réel. Aucun test automatique du bouton de fermeture n'est effectué (voir checklist manuelle).

### Valgrind (facultatif, mais très recommandé)

```bash
python3 cub3d_tests/run.py ./cub3D --valgrind --case t_
python3 cub3d_tests/run.py ./cub3D --valgrind --case m_
python3 cub3d_tests/run.py ./cub3D --valgrind --open v_odd_textures
python3 cub3d_tests/run.py ./cub3D --smoke --valgrind --case v_spawn_
```

Les tests sous Valgrind ont des délais plus longs. Ils signalent les lectures/écritures invalides et les fuites definite, indirect et possible ; inspecte les journaux avant de conclure, notamment pour les allocations X11/MLX qui ne viennent pas de ton code. Un bloc "still reachable" n'est pas une preuve automatique d'une fuite certaine ; cherche son origine. Le suivi des descripteurs de fichiers figure également dans les journaux. Une sortie avec un fichier de texture ou map encore ouvert est à examiner.

## 2. Interpréter les résultats

Le dossier `results/<horodatage>/` contient un rapport CSV/JSON, stdout/stderr par cas, les journaux Valgrind éventuels et l'empreinte SHA256 de l'exécutable.

- **PASS** : comportement attendu observé (rejet avec Error et un message, ou fenêtre ouverte puis sortie propre avec ESC).
- **WARN** : diagnostic à vérifier ; par exemple rejet propre mais statut 0, ou message d'usage différent pour les arguments. Le sujet n'impose pas explicitement un code de sortie d'erreur précis.
- **FAIL** : résultat inattendu, absence de diagnostic, signal, erreur mémoire ou timeout. Une sortie par signal n'est jamais une méthode de rejet correcte.
- **INCONCLUSIVE** : le lanceur n'a pas pu tester de manière fiable (outil graphique absent, problème de focus, etc.). Retester manuellement.

Le format d'erreur du sujet (p. 12) est `Error\n` puis un message explicite. Le lanceur accepte ce diagnostic sur stdout ou stderr, y compris si du debug est présent avant ; pour la défense, préfère stderr sans traces superflues. Les codes 128+signal sont signalés comme suspects. Le délai par défaut est de 5 s pour les rejets, plus long pour les grandes cartes ; augmente-le avec `--timeout 15` si nécessaire avant de conclure à une boucle infinie.

Un cas exploratoire indique une hypothèse de tolérance, pas un verdict officiel. Les CRLF, les tabs dans les en-têtes, les espaces autour des virgules, les valeurs avec signe +, les fichiers XPM malformés mais tolérés par MLX, les cartes très grandes et les arguments supplémentaires méritent une discussion avec le correcteur. Une panne ou un accès mémoire invalide doit toujours être analysé. Tu peux sélectionner explicitement un cas exploratoire avec `--case ID`.

Ne modifie qu'un problème à la fois, relance le cas qui le reproduit, puis la famille complète. Le fichier `CAS_DE_TEST.csv` donne le résultat attendu et la raison de chaque scénario.

## 3. Tests créatifs du rendu (à faire à la main)

Pour chaque test visuel, lance la carte avec `--open ID` depuis la racine du dépôt. Les textures diagnostiques ont des lettres N/S/E/W, des bandes horizontales, des bandes verticales et quatre coins de couleurs différentes. On peut les distinguer par **les lettres et les motifs**, pas uniquement les couleurs.

### P0 — Défauts bloquants

| Test | Map | Procédure | Résultat attendu |
|---|---|---|---|
| R01 | v_spawn_n / s / e / w | Lancer les 4 cartes, relire l'orientation de la position initiale. | Départ conforme au caractère de spawn ; regarder N touche d'abord la face d'un mur tournée vers S, etc. (convention de ton DDA ci-dessous). |
| R02 | v_spawn_n | Faire un tour complet avec les flèches. | Les 4 textures apparaissent sur les bonnes faces, orientation stable, aucune image fantôme ou crash. |
| R03 | v_minimum | Tourner dans la cellule de 1×1 (sans chercher à quitter la cellule). | Mur très grand, clipping stable, pas de déformation qui repositionne systématiquement le haut du motif, pas de segmentation fault. |
| R04 | v_corner_near | Tourner près du coin, avancer/reculer dans l'espace libre. | Le centre de la texture reste cohérent lors du rapprochement ; ni hors-limites ni bandes noires parasites. |
| R05 | v_odd_textures | Tourner sur 360°, reculer et se rapprocher des murs. | Les textures 13×29, 97×17, 17×97 et 1×1 sont correctement mappées sur les faces respectives ; aucun postulat de 64×64. |
| R06 | v_rgb_channels / v_rgb_other_channels | Observer sol et plafond. | F rouge, C bleu puis F vert, C rouge. Pas d'inversion R/B, pas de couleur du mur utilisée en fond. |
| R07 | v_rgb_boundaries | Observer sol et plafond. | Noir et blanc corrects. |
| R08 | v_spawn_n | Fermer avec ESC ; relancer, fermer avec la croix. | Retour au shell propre, sans crash et sans fuite issue du projet. |
| R09 | v_irregular / v_ragged_right / v_space_courtyard | Parcourir les couloirs accessibles en évitant les murs. | Aucune lecture hors limite de ligne et pas de mur manquant. |
| R10 | v_labyrinth | W/A/S/D, flèches, plusieurs minutes. | W avant, S arrière, A gauche, D droite selon le regard ; rotation cohérente. Aucun déplacement impossible à contrôler. |

Convention de ton implémentation (texture nommée par **orientation de la face du mur**) :

| Direction du rayon | Face touchée | Lettre attendue |
|---|---|---|
| Nord (Y décroissant) | Sud | S |
| Sud (Y croissant) | Nord | N |
| Est (X croissant) | Ouest | W |
| Ouest (X décroissant) | Est | E |

Le sujet demande quatre textures cardinales ; vérifie avec ton évaluateur l'interprétation exacte face/direction si nécessaire. Quoi qu'il arrive, ton mappage doit être cohérent. Dans l'espace du jeu, compare aussi les coins des motifs ; les faces opposées ne devraient pas afficher une lettre retournée comme un miroir sauf choix artistique volontaire.

### P1 — Raycasting, géométrie et bords numériques

| Test | Map | Procédure | Résultat attendu |
|---|---|---|---|
| R11 | v_spawn_n | Regarder perpendiculairement un mur plat. | Limite supérieure et inférieure droites : pas de fort fish-eye à gauche/droite. |
| R12 | v_spawn_n | Tourner légèrement vers un mur à angle oblique. | Bords perspectifs cohérents. Une courbure résiduelle peut révéler un placement uniforme des rayons en angle au lieu de positions uniformes sur le plan de projection. |
| R13 | v_diagonal_corner | Balayer très lentement un coin vers une diagonale, puis refaire dans l'autre sens. | Aucune fente claire instantanée ni saut aberrant de distance ; comparaison des intersections H/V quasi égales. |
| R14 | v_long_corridor_east / v_long_corridor_south | Regard initial exactement axial, tourner par petits pas. | Pas de NaN, division par zéro bloquante ou DDA qui boucle ; mur éloigné visible, sans dépasser la map. |
| R15 | v_wide_room | Se placer loin d'un mur puis avancer lentement. | Les colonnes de texture sont échantillonnées même si hauteur projetée < taille de texture ; pas de trou d'une ligne au-dessus/en dessous. |
| R16 | v_corner_near | Aller vers le bord d'un mur, rester dans l'espace libre, tourner progressivement. | Quand le mur dépasse 720 px (ou hauteur réelle de fenêtre), seul le milieu visible apparaît, le haut et le bas du motif sortent progressivement. |
| R17 | v_pillars | Tourner et se déplacer parmi les piliers. | Occlusion : le premier mur rencontré masque ceux derrière, pas de texture qui traverse le premier mur. |
| R18 | v_spawn_n | Observer le raccord mur/plafond et mur/sol tout en avançant très lentement. | Aucune ligne noire de 1 px ; en particulier lorsque end_y atteint le dernier index et texture_y frôle ht. |
| R19 | v_spawn_n | Tourner longtemps en maintenant une flèche puis dans l'autre sens. | Pas d'accumulation d'erreurs visibles, angles et FOV stables. |
| R20 | v_odd_textures | Sous Valgrind, faire R05 et R16. | Aucune lecture invalide de texture ; chaque coordonnée X/Y est bornée par wh/ht, non par le stride en octets. |

### P1 — Fenêtre, entrées et temps

| Test | Procédure | Attendu |
|---|---|---|
| E01 | Maintenir W, relâcher. Puis A/D, flèches. | Aucun mouvement résiduel inexpliqué. |
| E02 | Maintenir W + une flèche, relâcher une touche puis l'autre. | Les deux entrées restent indépendantes ; le jeu répond. |
| E03 | Maintenir W, Alt+Tab, relâcher W hors de la fenêtre, revenir. | Pas de touche coincée, pas de bond ; fenêtre réactive. |
| E04 | Minimiser 10 s, réafficher, déplacer la fenêtre, alterner rapidement avec une autre application. | Affichage restauré, pas de gros saut de mouvement / freeze. |
| E05 | Quitter avec ESC pendant une rotation ou un déplacement. | Nettoyage propre. |
| E06 | Fermer via la croix immédiatement après le démarrage, puis réessayer après plusieurs minutes. | Nettoyage propre dans les deux cas. |
| E07 | Sur v_spawn_n, maintenir W pendant 0,5 s en espace libre ; refaire à différentes résolutions et niveaux de charge. | Déplacement dépendant du temps réel et non du nombre de frames (interpréter les collisions et le trajet). |

### P2 — Stress et bonus (informative, pas des critères de notation mandatory supplémentaires)

- Tester les grandes maps `v_stress_256` et `v_stress_very_long_line` : taille des buffers, récursion du flood fill, rapidité du parsing. En cas de timeout, augmenter le délai. La consigne ne fixe pas une taille maximale.
- Sur `v_spawn_n`, tester 1280×720, 1920×1080 et ta résolution 1920×1280. Recompiler proprement si le header change. Pour chaque résolution, relever les FPS en position fixe et pendant une rotation de 10 s. Consigner le PC, le build (avec/sans -O2), les FPS moyens et les plus longues durées de frame. 60 FPS = 16,67 ms/frame. **Le sujet n'impose pas 60 FPS ni de résolution minimale** ; il impose une gestion de fenêtre fluide. Ne compare pas les performances avec Valgrind ou Xvfb.
- Test facultatif de robustesse : lancer une carte en faisant échouer le chargement de la deuxième, troisième ou quatrième texture et examiner le rapport mémoire.
- Test facultatif de permissions : copie une map ou texture dans un dossier de test local (ne modifie pas ton original), retire temporairement le droit de lecture, vérifie le rejet et restaure les droits. Exécuter en utilisateur normal ; root peut lire malgré les permissions.
- Collisions contre les murs, collision diagonale, minimap, souris, portes et sprites : **bonus** (p. 14). Ne compte pas leur absence comme échec obligatoire. Cependant, aucun comportement de jeu ne devrait entraîner un crash ou un accès mémoire invalide.

## 4. Vérifications de livraison / défense (sujet p. 5-6, 9-13, 18)

- `make fclean` puis `make` : code de sortie 0, compilation avec cc, -Wall -Wextra -Werror ; exécutable nommé cub3D.
- `make` une deuxième fois : pas de recompilation ni relink inutiles.
- `make clean` : suppression des objets ; `make fclean` : suppression de l'exécutable et objets ; `make re` : reconstruction complète ; cible bonus présente selon le sujet.
- Modifier temporairement la date d'un header dans une copie propre (ou toucher un header sans changer son contenu) : les objets dépendants doivent être recompilés. Vérifier libft et MiniLibX si intégrées au dépôt.
- Norminette sur les fichiers livrés (bonus inclus). Vérifier les appels externes : liste p. 9 du sujet. Les outils Python, Valgrind et Xvfb sont hors du projet C évalué.
- Valgrind sur les cas valides ET les sorties d'échec du parseur, notamment lorsqu'une texture a déjà été chargée. Vérifier les deux modes de fermeture.
- README.md en anglais, première ligne italique au format imposé, sections Description / Instructions / Resources + description de l'usage de l'IA (p. 13).
- Tester une copie clonée du dépôt évalué, pas une copie locale contenant des fichiers non suivis.
- Préparer la défense : expliquer DDA, limites H/V, direction des faces, distance corrigée, projection, lecture des pixels, clipping, condition d'arrêt de colonne, nettoyage mémoire et choix de tests. Capacité à faire une petite modification (p. 18).

## 5. Comment est construit ce banc ?

La spécification est le PDF cub3D v12.0 fourni, particulièrement les pages 5–6 (Norm, Makefile, mémoire), 9–12 (mandatory), 13 (README), 14 (bonus), 18 (défense). Les cas invalides ont chacun une raison ciblée ; les 24 mutations de carte utilisent la graine fixe 4203 et un oracle géométrique indépendant (voisins cardinaux, exactement un spawn, caractères autorisés, fermeture). Les assertions de génération et les dimensions XPM ont été vérifiées. Les tests exploratoires ne fixent pas un oracle officiel sur les points ambigus. 

Ce banc ne prétend pas remplacer l'évaluation officielle : il n'a pas été exécuté sur ton binaire, qui n'était pas fourni. Le parsing automatique ne vérifie pas ce qui apparaît visuellement sur l'écran. Les résultats de fumée graphique/Valgrind dépendront de tes outils locaux et de l'environnement. Lis les diagnostics, reproduis-les et explique les correctifs toi-même.

# MageTerm

## Documentation du projet

- [Vision du jeu](docs/VISION.md) : intentions, boucle de jeu et décisions à préciser.
- [Tâches de réalisation](docs/TASKS.md) : travail restant et critères de validation.
- [Direction visuelle et règles des effets](docs/VISUALS.md) : socle technique, règles, palette sémantique, couches et durées des effets.
- [Catalogue des effets visuels](docs/EFFECTS.md) : effets sort par sort, avec leurs storyboards ASCII.

## Prototype actuel

Défense d’un monolithe placé au centre de l’arène : les monstres arrivent
par vagues depuis un anneau éloigné tout autour de lui. Le joueur sélectionne
une cible et lui lance un sort de base.

```sh
cmake --preset debug
cmake --build --preset debug
./build/debug/MageTerm
ctest --test-dir build/debug --output-on-failure
```

Le jeu s’ouvre sur un accueil **Jouer / Grimoire / Quitter**. La simulation reste
arrêtée dans l’accueil et son grimoire. Cliquer sur **Jouer** démarre une partie
neuve à la vague 1, avec 100 PV pour le monolithe. Le grimoire peut être consulté
avant de commencer ou depuis le bilan après une défaite.

Utiliser un terminal prenant en charge la souris, de taille minimale 64 × 22.
Un clic court gauche sur un monstre le sélectionne et lance le sort de base
**au relâchement**. Un clic court sur une case vide de l’arène frappe de nouveau
la cible sélectionnée. Le sort ne part pas au début de l’appui, afin de laisser dessiner.
Les boutons **Recommencer** et **Quitter**, en bas de l’écran, sont utilisables
au clic gauche pendant la partie et à sa fin. Pour activer un bouton,
appuyez et relâchez dans la même cellule sans déplacer le pointeur.
Changer de cellule annule le clic, même si vous revenez au point de départ.
Glisser un tracé sur un bouton ne l’active pas.
Un glissement commencé sur le fond d’un menu ou dans une marge de l’arène
reste sans effet jusqu’au relâchement, même sur une cible ou un bouton.
Les raccourcis
`R` (recommencer) et `Q` (quitter) restent disponibles. Échap annule un geste en
cours ou quitte lorsqu’il n’y a rien à annuler.

À la destruction du monolithe, un bilan affiche la vague atteinte et le nombre
d’ennemis encore vivants. Le plateau n’accepte alors plus de sorts ou de dessins.
Le bouton **Grimoire** ouvre les découvertes entre les parties : consulter les
sorts et leurs gestes avec **Précédent/Suivant**, puis **Retour** pour le bilan.
Les entrées inconnues ne sont pas affichées. Les recettes connues sont aussi
consultables, bien qu’aucune fusion ne soit encore jouable dans le prototype.
Recommencer remet le monolithe à 100 PV et revient à la vague 1 tout en gardant
les découvertes. Le redémarrage, la consultation et la sortie sont réalisables
à la souris. Les boutons restent visibles
sur les fenêtres trop petites pour l’arène si elles font au moins 32 × 3 cellules.

Maintenir le bouton gauche et déplacer la souris dessine un symbole. Les traits
sont réunis jusqu’à **500 ms après le dernier relâchement** : reprendre avant ce
délai ajoute un trait au même dessin. Le tracé est visible en cyan. Chaque
tentative se termine par une issue visible dans l’arène : l’effet du sort, avec
un éclair et les dégâts sur chaque cible touchée ; le contour seul, brièvement,
si la zone est vide ; un `x` rouge immobile puis un point gris en cas de refus
(symbole non reconnu, sort indisponible, clic sans cible vivante) ; des points
gris sans `x` après une annulation. Le trait horizontal et la croix à deux
traits restent des exemples techniques sans effet de combat, affichés en gris.

**Cercle de feu :** dessiner un cercle autour des monstres, relâcher et attendre
500 ms. Tous les monstres dont le centre affiché se trouve dans la zone au moment
du lancement reçoivent **30 dégâts de feu + 5 par seconde de dessin** avant
résistance. Le temps va du premier au dernier point distinct des traits utiles.
Les pauses internes comptent, même entre deux traits. Le maintien final immobile
et les 500 ms de reconnaissance ne comptent pas. Une demi-seconde donne donc
32,5 dégâts bruts. Le calcul garde les fractions de PV. Une cible vivante
affiche toujours au moins 1 PV.
La sélection n’intervient pas. **Le monolithe reçoit aussi les dégâts s’il est
dans la zone**, avec ses propres résistances. Le bord est inclus et chaque cible
ne reçoit qu’un impact direct par lancement. Détruire le monolithe avec un
sort termine la partie, même si les derniers monstres meurent en même temps. La zone apparaît
brièvement en orange scintillant (208 et 214, 125 ms), avec le nombre de cibles directement touchées. La position et la taille
du cercle dessiné déterminent la zone ; la normalisation de reconnaissance ne
modifie pas sa portée. Un cercle vide n’inflige aucun dégât.

**Brûlure.** Chaque survivant non immunisé subit ensuite 2 dégâts de feu
par seconde pendant 3 secondes, avant résistance. Un nouveau cercle relance
les trois pulsations sans les cumuler. À la première pulsation, les monstres
directement embrasés transmettent une fois la brûlure aux monstres non brûlés
à 2 unités ou moins, même hors zone. Cette transmission ne se répète pas.
Le monolithe ne participe pas à la propagation, mais sa propre brûlure continue
pendant le décompte. Un tracé de 1 s peut donc lui coûter 41 PV au total.

Pour une reconnaissance lisible, dessiner un cercle d’au moins environ 4 lignes
de haut avec les cellules usuelles. Plusieurs arcs sont possibles en reprenant
avant le délai de 500 ms. Annuler avant la reconnaissance empêche le lancement.
Le sort est disponible directement pour tester le prototype, sans coût de mana.
Le catalogue complet, les acquisitions et les fusions restent à définir.

Le clic court tolère de petits mouvements. Par défaut, un déplacement d’au moins
3 largeurs de cellule ou un appui d’au moins 250 ms transforme la saisie en dessin.
Un maintien immobile prolongé ne lance donc pas de sort de base. Une fois un dessin
commencé, les appuis suivants avant le délai font partie du dessin, même courts.
Ces seuils sont configurables dans `Input::LeftGestureInput`.

Clic droit ou Échap annule la saisie. Elle est aussi annulée si le pointeur quitte
le plateau pendant un appui, si la projection change au redimensionnement, ou à
la perte de focus lorsque le terminal la signale. Les événements de focus sont
activés pendant l’exécution et désactivés à la sortie. Aucun clic ou dessin annulé
ne déclenche une action à son ancien relâchement.

La première vague contient 4 monstres, répartis au nord, à l’est, au sud et à
l’ouest du monolithe. Ils apparaissent à environ 50 unités du centre, ce qui leur
laisse environ 17 secondes de trajet avant le contact. Les vagues suivantes
ajoutent un monstre chacune, jusqu’à 12 simultanés, avec des directions décalées.
La suivante démarre 4 secondes après la mort du dernier ennemi. Le numéro de
vague, le nombre d’ennemis vivants et le compte à rebours sont affichés.
Les PV du monolithe sont conservés entre les vagues. Sa destruction termine la
partie ; `R` revient à la première vague avec un monolithe neuf.

Le plateau est affiché comme un carré physique, centré dans l’espace disponible
entre les informations et les commandes. Les marges extérieures ne déclenchent
pas de sort. La simulation reste dans un repère fixe de 120 × 120 : agrandir ou
réduire la fenêtre ne déplace pas les entités et ne change pas leur temps de
trajet. Le ciblage suit leur position affichée après chaque redimensionnement.
Sur les petites fenêtres, les monstres sont représentés par `m`, et `[m]` indique
la sélection ; les PV de la cible restent affichés en haut. Lorsque le plateau
est assez grand, les sprites et les barres de vie sont affichés. Le sort de base
ne part d’aucune direction : au relâchement du clic, le monstre touché s’éclaire
brièvement, bordé de deux étincelles en mode sprites, et affiche les PV
réellement retirés. Un espace d’affichage autour du monolithe garde les ennemis
au contact visibles et cliquables sans changer leur position dans la simulation.
Le clic et le cercle utilisent les centres affichés.

Les cellules d’un terminal sont généralement plus hautes que larges. MageTerm
utilise les dimensions en pixels fournies par le terminal lorsqu’elles sont
disponibles, sinon un rapport hauteur/largeur de 2. Pour adapter la projection
à une autre police ou corriger des mesures absentes, fournir ce rapport :

```sh
MAGETERM_CELL_ASPECT=2 ./build/debug/MageTerm
```

La valeur doit être comprise entre 0,5 et 4 (avec un point décimal, par exemple
`1.8`). Une valeur invalide est ignorée. La taille minimale est de 64 × 22 cellules ;
selon leurs proportions, une fenêtre plus grande peut être nécessaire.
Un monstre mort ne bouge et n’attaque plus ; les cadavres sont libérés avant la
vague suivante.

Le réglage provisoire de `Core::Game::startNextWave` donne aux monstres ordinaires
20 PV en vague 1, puis 5 PV de plus par vague, même après le plafond de 12 ennemis.
Ils avancent à 2,7 unités/s. Un clic court inflige 20 dégâts normaux sans coût
de mana et suffit donc à tuer un monstre de vague 1. Le monolithe a 100 PV
et subit 10 dégâts par seconde par monstre au contact.
Les 30 dégâts de base du cercle sont dans `Core::prototypeCatalog()`
(`src/core/spells/SpellCatalog.cpp`), sous l’identifiant `fire.circle`.
Le centre et le rayon d’apparition sont dans `Core::Arena` (`Arena.hpp`) ;
les effectifs et le délai des vagues sont dans `Core::Game`.

Les liens sont centralisés dans `Core::Game` : il possède le monolithe, les
monstres et le joueur, et conserve la cible sélectionnée. `Monster` reçoit une
référence au monolithe. `Player` lance un `Spell`, qui transmet un `Damage` à la
cible via `Destructible::onTakingDamage()` ; les résistances réduisent les dégâts.
`Terminal::GameView` traduit les clics en sélection/sort et dessine la scène.
`Terminal::App` fait tourner la simulation et les événements FTXUI.

Les classes et les espaces de noms commencés dans le projet sont conservés.
`Input::LeftGestureInput` distingue clic et dessin et réutilise le helper
`Input::SymbolInputHelper` pour la reconnaissance. `GameView::getLastRecognition()`
expose le dernier résultat pour le futur branchement des sorts gestuels.
Le sort de base de cette ébauche se déclenche uniquement au relâchement d’un clic court.

Le [catalogue et ses validations](docs/CATALOG.md) décrivent les identifiants,
les références de gestes, les effets de cercle et les recettes. Les définitions,
les découvertes du grimoire et les sorts disponibles pendant une partie sont
représentés séparément.

## Grimoire et sauvegarde

Un sort est découvert dès qu’il devient disponible dans la partie. Le sort de
base et le cercle de feu devenant disponibles au démarrage d’une partie, ils
sont inscrits au grimoire au clic sur Jouer. Sur une installation neuve, ouvrir
l’accueil ou le grimoire ne découvre rien et ne crée pas de sauvegarde. Les découvertes sont enregistrées automatiquement
et conservées après fermeture, relance et redémarrage d’une partie.
La disponibilité en partie reste distincte de la connaissance : consulter une
entrée ne donne pas automatiquement son sort dans une nouvelle partie.
Jouer et Recommencer accordent uniquement `basic` et `fire.circle`.
Si le monolithe survit à la première vague, le joueur débloque le soutien
Eau (`water.triangle`). Sa découverte persiste, mais il faut le regagner à
chaque partie.

Pour lancer **Soutien Eau**, tracez un triangle en un trait et relâchez.
La hauteur mesurée depuis le plus grand côté doit atteindre au moins 10 %
de sa longueur. Sur une base de 100, une hauteur de 10 suffit, une hauteur
de 9 est trop faible. Les écarts latéraux tolérés atteignent 8 % du plus
grand côté et l’écart entre le début et la fin peut atteindre 10 %.
Dans le terminal, un petit triangle qui se termine dans une cellule voisine
du départ, diagonale comprise, reste fermé. Un écart de deux colonnes ou
deux lignes sort de cette marge d’une cellule ; seule la tolérance de 10 %
peut encore l’accepter, sur un triangle assez grand. Les côtés tolèrent l’escalier d’un trait droit
(une demi-diagonale de cellule), pas un quatrième côté, même court. Un
triangle d’une seule ligne de haut reste refusé.
Si le tracé ressemble aussi à un trait horizontal, un triangle valide
a priorité, même avant le déblocage. Le jeu indique alors que le sort est
indisponible. Un simple trait reste un diagnostic.
Après les 500 ms de reconnaissance, le sort cible une seule fois les monstres
dont le centre simulé se trouve dans le triangle, côtés et sommets inclus.
Le décalage graphique des monstres superposés ne change pas cette position.
Sortir ensuite de la zone ne retire pas l’effet. Y entrer ne le déclenche pas.

Le lancement est gratuit. Chaque cible qui n’est pas encore gelée subit
10 dégâts d’eau avant résistances. Les cibles sont ensuite gelées : elles
marchent à 50 % de leur vitesse pendant 2 s, sans changement de cadence
d’attaque. Une relance renouvelle les 2 s pour les seules cibles touchées,
sans cumul et sans nouveaux dégâts tant que le gel est actif. Le monolithe
n’est jamais touché.

Aucune récompense de boss n’est configurée dans le jeu.

La sauvegarde contient les identifiants des sorts et recettes découverts. Elle
ne reprend pas une partie interrompue : PV, vague, ennemis et gestes sont remis
à zéro à chaque lancement. Boutique, achats, bonus et score persistant attendent
encore leurs règles et ne sont pas enregistrés par le prototype.

Sous Linux, le fichier est `$XDG_DATA_HOME/mageterm/progression.save` si
`XDG_DATA_HOME` est un chemin absolu, sinon `~/.local/share/mageterm/progression.save`.
Le [format et le traitement des erreurs](docs/SAVE.md) sont documentés. Une erreur,
un fichier incompatible ou une modification par une autre instance empêchent
l’écrasement de la sauvegarde ; le jeu reste utilisable avec les découvertes de
la session et indique lorsqu’elles ne sont pas enregistrées.

## Squelette des fusions

`Core::FusionSequence` prépare l’enchaînement, la validation après inactivité,
l’annulation et la recherche d’une recette. Le délai et l’ordre des composants
sont des paramètres explicites. Le composant reste indépendant du lancement des
sorts : aucune fusion n’est activée et aucune recette de jeu n’a été ajoutée.
Le cercle de feu conserve son fonctionnement actuel. Les [fiches de sorts](docs/SPELLS.md)
et la [documentation des fusions](docs/FUSIONS.md) sont prêtes à compléter.

Pour le parcours réel en pseudo-terminal sous Linux/POSIX :

```sh
python3 tests/terminal_smoke.py
```

Il utilise un dossier de données temporaire et vérifie l’accueil, le grimoire,
le lancement, les dégâts du cercle, la défaite, la navigation souris, la relance
et la conservation d’une sauvegarde incompatible.

Pour rejouer les contrôles chronométrés de V06 sur le binaire Debug, utiliser
`python3 -B tests/terminal_v06.py` depuis la racine du dépôt. Prévoir environ
une minute et demie. Chaque lancement utilise un dossier de données temporaire.
Les essais en 64 × 22 et 80 × 24 vérifient le maintien, l’annulation, les clics
des deux premières vagues et les cercles en un ou deux traits. Les valeurs
affichées sont les PV entiers du monolithe, le numéro de vague et le nombre
d’ennemis vivants. Les tests à horloge contrôlée dans `FireCircleTest.cpp`
vérifient séparément les dégâts exacts.

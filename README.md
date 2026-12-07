# MageTerm

## Documentation du projet

- [Vision du jeu](docs/VISION.md) : intentions, boucle de jeu et décisions à préciser.
- [Tâches de réalisation](docs/TASKS.md) : travail restant et critères de validation.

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

Utiliser un terminal prenant en charge la souris, de taille minimale 64 × 22.
Un clic court gauche sur un monstre le sélectionne et lance le sort de base
**au relâchement**. Les clics courts suivants dans l’arène frappent la cible
sélectionnée. Le sort ne part pas au début de l’appui, afin de laisser dessiner.
Les boutons **Recommencer** et **Quitter**, en bas de l’écran, sont utilisables
au clic gauche pendant la partie et à sa fin. L’action part au relâchement sur
le même bouton ; glisser un tracé sur un bouton ne l’active pas. Les raccourcis
`R` (recommencer) et `Q` (quitter) restent disponibles. Échap annule un geste en
cours ou quitte lorsqu’il n’y a rien à annuler.

À la destruction du monolithe, un bilan affiche la vague atteinte et le nombre
d’ennemis encore vivants. Le plateau n’accepte alors plus de sorts ou de dessins.
Recommencer remet le monolithe à 100 PV et revient à la vague 1. Le redémarrage
et la sortie ne demandent aucune commande clavier. Les boutons restent visibles
sur les fenêtres trop petites pour l’arène si elles font au moins 32 × 3 cellules.

Maintenir le bouton gauche et déplacer la souris dessine un symbole. Les traits
sont réunis jusqu’à **500 ms après le dernier relâchement** : reprendre avant ce
délai ajoute un trait au même dessin. Le tracé est visible en cyan, puis en vert
si reconnu ou en rouge sinon. Le trait horizontal et la croix à deux traits
restent des exemples techniques sans effet de combat.

**Cercle de feu :** dessiner un cercle autour des monstres, relâcher et attendre
500 ms. Tous les monstres dont le centre affiché se trouve dans la zone au moment
du lancement reçoivent **20 dégâts de feu**, réduits par leurs résistances.
La sélection n’intervient pas. **Le monolithe reçoit aussi les dégâts s’il est
dans la zone**, avec ses propres résistances. Le bord est inclus et chaque cible
ne reçoit les dégâts qu’une fois par lancement. Détruire le monolithe avec un
sort termine la partie, même si les derniers monstres meurent en même temps. La zone apparaît
brièvement en rouge, avec le nombre de cibles touchées. La position et la taille
du cercle dessiné déterminent la zone ; la normalisation de reconnaissance ne
modifie pas sa portée. Un cercle vide n’inflige aucun dégât.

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
laisse environ 15 secondes de trajet avant le contact. Les vagues suivantes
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
est assez grand, les sprites et les barres de vie sont affichés. Un bref trait
matérialise le sort. Un espace d’affichage autour du monolithe garde les ennemis
au contact visibles et cliquables sans changer leur position dans la simulation.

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

Les valeurs sont provisoires : 60 PV pour le monstre, 100 PV pour le monolithe,
20 dégâts normaux par sort (sans coût de mana) et 10 dégâts par seconde au contact.
Elles sont dans les constructeurs de `Monster`, `Monolithe` et `Spell`.
Les 20 dégâts de feu du cercle sont dans `Core::prototypeCatalog()`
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
représentés séparément. Ces derniers types préparent la progression ; ils ne
sont pas encore reliés à une sauvegarde ou aux récompenses.

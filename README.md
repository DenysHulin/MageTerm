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
Un clic gauche sur un monstre le sélectionne et lance immédiatement le sort.
Les clics gauches suivants dans l'arène frappent la cible sélectionnée.
Maintenir le clic ou déplacer la souris ne répète pas le sort.
`R` recommence la scène ; `Q` ou Échap quitte.

La première vague contient 4 monstres, répartis au nord, à l’est, au sud et à
l’ouest du monolithe. Ils apparaissent à environ 50 unités du centre, ce qui leur
laisse environ 15 secondes de trajet avant le contact. Les vagues suivantes
ajoutent un monstre chacune, jusqu’à 12 simultanés, avec des directions décalées.
La suivante démarre 4 secondes après la mort du dernier ennemi. Le numéro de
vague, le nombre d’ennemis vivants et le compte à rebours sont affichés.
Les PV du monolithe sont conservés entre les vagues. Sa destruction termine la
partie ; `R` revient à la première vague avec un monolithe neuf.

L’arène utilise l’espace disponible dans le terminal. La simulation reste dans
un repère fixe de 120 × 120 : agrandir ou réduire la fenêtre ne déplace pas les
entités et ne change pas leur temps de trajet. Sur les petites fenêtres, les
monstres sont représentés par `m`, et `[m]` indique la sélection ; les PV de la
cible restent affichés en haut. À partir de 30 lignes, les sprites et les barres
de vie sont affichés. Un bref trait matérialise le sort.
Un monstre mort ne bouge et n’attaque plus ; les cadavres sont libérés avant la
vague suivante.

Les valeurs sont provisoires : 60 PV pour le monstre, 100 PV pour le monolithe,
20 dégâts normaux par sort (sans coût de mana) et 10 dégâts par seconde au contact.
Elles sont dans les constructeurs de `Monster`, `Monolithe` et `Spell`.
Le centre et le rayon d’apparition sont dans `Core::Arena` (`Arena.hpp`) ;
les effectifs et le délai des vagues sont dans `Core::Game`.

Les liens sont centralisés dans `Core::Game` : il possède le monolithe, les
monstres et le joueur, et conserve la cible sélectionnée. `Monster` reçoit une
référence au monolithe. `Player` lance un `Spell`, qui transmet un `Damage` à la
cible via `Destructible::onTakingDamage()` ; les résistances réduisent les dégâts.
`Terminal::GameView` traduit les clics en sélection/sort et dessine la scène.
`Terminal::App` fait tourner la simulation et les événements FTXUI.

Les classes et les espaces de noms commencés dans le projet sont conservés.
Le helper `Input::SymbolInputHelper` reste disponible pour de futurs sorts
gestuels ; le sort de base de cette ébauche se déclenche au clic.

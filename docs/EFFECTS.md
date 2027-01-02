# Catalogue des effets visuels

> Statut : proposition de l’ArtDirector, à valider par le Game Director / PO.
> Base : `main` (80406ed) et les travaux en cours sur `feat/spell-progression` (874dd1a).
> Date : 27 décembre 2026.

Ce catalogue décrit chaque effet : ses temps, ses glyphes, ses couleurs. Les
règles communes (palette, couches, durées, socle technique) sont dans
`VISUALS.md`. Le Markdown n’est pas chargé par le jeu.

Les storyboards sont des schémas de principe. Les proportions ne sont pas
contractuelles ; les glyphes, les couleurs et l’ordre des temps le sont. La
barre de vie est dessinée ici avec `#####` ; ses glyphes réels sont ceux de
`RenderHelper::drawProgressBar`.

## 1. Tracé du geste

Toute tentative de sort se termine par une issue, visible dans l’arène, là où
le joueur regarde, et jamais par la couleur seule.

| Issue | Dans l’arène | Durée | Ligne de statut |
| --- | --- | --- | --- |
| Réussite | l’effet du sort (éclair, marqueur ou signe du sort et chiffre sur la cible, ou zone dessinée avec le signe du sort), puis flash et chiffre sur chaque cible touchée | selon le sort | vert : « \<Sort\> : N cibles » |
| Réussite sans effet | contour de zone seul, couleur d’élément, sans intérieur, sans flash ni chiffre | 450 ms | jaune : « \<Sort\> : aucune cible » |
| Échec | `x` `RedLight` immobile, sur le tracé (geste) ou sur la cellule cliquée (clic), puis `.` `GrayDark` ; aucun trait, aucun contour, aucun chiffre | 600 ms | rouge : raison |
| Annulation | le tracé s’éteint en `.` `GrayDark` ; pas de `x` | 300 ms | gris : « Geste annule. » |

Un échec ne prend jamais la couleur d’un élément et ne produit ni flash ni
chiffre. Sans couleur, une réussite se reconnaît aux marqueurs ou au signe du
sort, au contour et aux chiffres ; un échec au `x` immobile. Les règles de jeu
ne changent pas : un refus garde la sélection, ne lance rien, ne blesse rien.

### 1.1 Tracé en cours

`*` en `White` (aujourd’hui `Cyan`), du premier point tracé jusqu’à la
reconnaissance du symbole, 500 ms après le dernier relâchement. Le glyphe ne
change pas pendant le tracé. Le `*` du tracé n’est le signe d’aucun sort.

### 1.2 Symbole reconnu, sort lancé

Le tracé est remplacé par l’effet du sort (§2, §3, §4). Le message de statut
annonce le sort et son résultat.

### 1.3 Symbole reconnu sans sort (trait, croix)

| Temps | Glyphe | Couleur |
| --- | --- | --- |
| 0–900 ms | `*` | `GrayLight` |
| 900–1200 ms | `.` | `GrayDark` |

Le gris veut dire « rien ne se passe » : le symbole est reconnu, sans effet. Le
vert du tracé reconnu est remplacé par `GrayLight` ; le vert ne reste dans
l’arène que pour la barre de vie. Aujourd’hui, le tracé reconnu est vert.

### 1.4 Symbole non reconnu

| Temps | Glyphe | Couleur |
| --- | --- | --- |
| 0–450 ms | `x` | `RedLight` |
| 450–600 ms | `.` | `GrayDark` |

Le changement de glyphe (`*` vers `x`) porte l’information même sans couleur.
Aujourd’hui, le tracé reste en `*` rouge pendant 1,2 s.

### 1.5 Sort indisponible

Même signature que §1.4 — `x` `RedLight` pendant 450 ms, puis `.` `GrayDark`
pendant 150 ms — avec le message « Sort indisponible. ». Un geste refusé ne
prend jamais la couleur d’un élément et n’affiche jamais le tracé vert d’un
lancement réussi. Aujourd’hui, le triangle refusé affiche le même tracé vert de
1,2 s qu’un lancement réussi.

### 1.6 Saisie annulée

Clic droit, Échap, sortie du plateau ou perte de focus : le tracé s’éteint,
sans `x`, avec le message « Geste annule. ».

| Temps | Glyphe | Couleur |
| --- | --- | --- |
| 0–300 ms | `.` | `GrayDark` |

### 1.7 Zone valide sans cible

Le geste est reconnu et le sort disponible, mais aucune cible n’est dans la
zone : contour seul, dans la couleur de l’élément, sans intérieur, sans flash
ni chiffre. Le message « Cercle de feu : aucune cible. » l’annonce.

| Temps | Contour | Intérieur |
| --- | --- | --- |
| 0–450 ms | contour de la zone, couleur de l’élément | — |

## 2. Impact de l’attaque de base

L’attaque de base n’a ni trait ni direction. Elle se manifeste uniquement sur le
monstre touché, au relâchement du clic.

L’attaque de base n’est pas un sort : elle n’a ni élément, ni couleur
élémentaire, ni signe de sort.

| Temps | Effet |
| --- | --- |
| 0–100 ms | éclair : la cible est dessinée en `White` ; en mode sprites, deux marqueurs `+` `White` bordent le sprite à mi-hauteur (une à gauche, une à droite) |
| 100–200 ms | les marqueurs s’éteignent en `.` `GrayDark` |
| 0–700 ms | chiffre de dégâts : montant réel précédé de `-` ; 350 ms en position basse, 250 ms en position haute, 100 ms en `GrayDark` |
| cible tuée | mort du monstre à sa dernière position : 100 ms d’éclair, 150 ms en `x` `GrayLight`, 150 ms en `.` `GrayDark` |

```
t = 0–100 ms                      t = 100–200 ms
+-------------------------------+ +-------------------------------+
|                               | |                               |
|                       -20     | |                       -20     |
|                      #####    | |                      #####    |
|                               | |                               |
|               /\     /\_/\    | |               /\     /\_/\    |
|              [##]   + o o +   | |              [##]   . o o .   |
|              [##]     \_/     | |              [##]     \_/     |
+-------------------------------+ +-------------------------------+

t = 350–600 ms                    t = 600–700 ms
+-------------------------------+ +-------------------------------+
|                       -20     | |                       -20     |
|                               | |                               |
|                      #####    | |                      #####    |
|                               | |                               |
|               /\     /\_/\    | |               /\     /\_/\    |
|              [##]     o o     | |              [##]     o o     |
|              [##]     \_/     | |              [##]     \_/     |
+-------------------------------+ +-------------------------------+
```

Les quatre images montrent le même cadre, avec le monolithe au centre de
l’arène. À 0–100 ms, la cible est dessinée en `White` (éclair) et deux
marqueurs `+` `White` la bordent à mi-hauteur ; de 100 à 200 ms, ils
s’éteignent en `.` `GrayDark`. Le chiffre est en position basse, au-dessus de
la barre de vie, de 0 à 350 ms ; il monte d’une cellule de 350 à 600 ms, puis
passe en `GrayDark` de 600 à 700 ms. Le montant affiché est le montant réel ;
aujourd’hui, « -20 » est écrit en dur.

Le marqueur `+` est neutre : il n’est le signe d’aucun sort et ne recouvre pas
le cadre.

- **Position du chiffre** : au-dessus de la barre de vie en mode sprites,
  au-dessus du glyphe en mode compact ; pour le monolithe, au-dessus de son
  sprite.
- **Clic sur une case vide** : avec une cible sélectionnée vivante, l’effet se
  produit sur cette cible, où qu’elle soit ; l’effet montre où le coup a porté.
- **Clics rapprochés** : ils ne sont pas limités ; chaque coup relance
  l’éclair et remplace le chiffre en cours. La limite de 500 ms entre deux
  effets sur une même entité ne s’applique pas aux clics du joueur.
- **Aucun trait, aucune direction, aucune entité de mage.** `Magenta` reste
  réservé aux Ténèbres.
- **Simulation inchangée** : dégâts, sélection et cadence identiques.

Sans cible vivante, l’issue est un échec : `x` `RedLight` sur la cellule
cliquée pendant 450 ms, puis `.` `GrayDark` pendant 150 ms ; le message
« Aucune cible vivante selectionnee. » l’accompagne.

## 3. Cercle de feu

La zone est l’ellipse inscrite dans les bornes du tracé, bord inclus, comme
aujourd’hui. Le contour compte 65 points.

| Temps | Contour | Intérieur |
| --- | --- | --- |
| 0–150 ms | `^` `Indexed(214)` | — |
| 150–900 ms | `^`, alternant `Indexed(208)` et `Indexed(214)` toutes les 125 ms | braises `^` en `Indexed(208)`, 8 au plus |
| 900–1050 ms | un point sur deux, `^` en `Indexed(208)` | — |
| 1050–1200 ms | un point sur deux, `.` et `,` en `GrayDark` | — |

Le signe du cercle de feu est `^` : tout l’effet est dessiné avec ce signe,
dans la couleur du feu.

Les braises sont fixes : leur position dépend de la cellule, pas d’un tirage
aléatoire renouvelé à chaque image. Chaque cible touchée reçoit un flash et
un chiffre (§5.1, §5.2) ; le monolithe touché reçoit un chiffre `RedLight`.
En mode compact, le contour reste, les braises disparaissent. Un succès de feu
n’est jamais rouge ; le rouge reste aux monstres et au refus. En 16 couleurs, il
est jaune vif.

```
0–150 ms                        150–900 ms
+-------------------------------+ +-------------------------------+
|             ^ ^ ^ ^ ^         | |             ^ ^ ^ ^ ^         |
|         ^               ^     | |         ^       ^       ^     |
|       ^                   ^   | |       ^    ^      ^       ^   |
|      ^                     ^  | |      ^        ^            ^  |
|       ^                   ^   | |       ^    ^      ^       ^   |
|         ^               ^     | |         ^       ^       ^     |
|             ^ ^ ^ ^ ^         | |             ^ ^ ^ ^ ^         |
+-------------------------------+ +-------------------------------+

900–1050 ms                      1050–1200 ms
+-------------------------------+ +-------------------------------+
|             ^   ^   ^         | |             .   .   .         |
|         ^               ^     | |         ,               .     |
|       ^                   ^   | |       .                   ,   |
|      ^                     ^  | |      ,                     .  |
|       ^                   ^   | |       .                   ,   |
|         ^               ^     | |         .               ,     |
|             ^   ^   ^         | |             .   .   .         |
+-------------------------------+ +-------------------------------+
```

Aujourd’hui (PR #12) : contour `*` en `Indexed(208)` alternant avec
`Indexed(214)` toutes les 125 ms pendant 1,2 s, braises en `Indexed(208)` ;
pas d’allumage ni d’extinction. Le passage au signe `^` et aux trois temps
relève de T17.

Avec la brûlure de `feat/spell-progression`, chaque cible effectivement brûlée
porte en plus la marque de brûlure (§6.1) ; cette marque n’est pas encore
implémentée (T18).

## 4. Triangle d’eau (Soutien Eau)

En cours sur `feat/spell-progression` (874dd1a). La zone est le triangle
reconnu, sommets et côtés inclus. À la première touche, le sort inflige
10 dégâts d’eau à chaque monstre non gelé, puis gèle les survivants pendant
2 s, à 50 % de leur vitesse. Toucher à nouveau un monstre encore gelé
renouvelle les 2 s, sans dégâts ; après expiration du gel, la prochaine
touche inflige de nouveau des dégâts. La résistance à l’eau réduit les
dégâts. Le sort ne touche jamais le monolithe.

| Temps | Contour | Intérieur |
| --- | --- | --- |
| 0–150 ms | `o` `BlueLight` | — |
| 150–900 ms | `o` en `Blue`, alternant avec `BlueLight` toutes les 500 ms | gouttes `o` en `BlueLight`, 6 au plus |
| 900–1200 ms | un point sur deux, `.` en `GrayLight` | — |

Le signe du triangle d’eau est `o` : contour et gouttes sont dessinés avec ce
signe, dans la couleur de l’eau ; la forme du triangle reste donnée par la
position des glyphes. Chaque monstre touché pour la première fois reçoit un
flash et un chiffre (§5.1, §5.2) ; les survivants portent la marque de gel
(§6.2). Un monstre encore gelé qu’on touche à nouveau ne reçoit ni flash ni
chiffre : sa marque est renouvelée. Avant l’acquisition du sort, le tracé
reconnu affiche l’effet de refus (§1.5). En mode compact, le contour reste,
les gouttes disparaissent.

```
0–150 ms                        150–900 ms
+-------------------------------+ +-------------------------------+
|               o               | |               oo              |
|              o o              | |              o  o             |
|             o   o             | |             o o  o            |
|            o     o            | |            o   o  o           |
|           o       o           | |           o  o     o          |
|          o         o          | |          o     o    o         |
|         o o o o o o o         | |         oooooooooooooo        |
+-------------------------------+ +-------------------------------+
```

## 5. Retours de combat

### 5.1 Flash d’impact

100 ms, sans attribut : la cible est dessinée en `White`. L’inverse (le rouge
sur fond noir devient noir sur fond rouge) ne s’y substitue que si le Game
Director valide les attributs. Le flash ne s’ajoute pas à un autre flash sur
la même entité à moins de 500 ms d’écart ; les clics du joueur sur l’attaque
de base ne sont pas limités, chaque coup relance l’éclair (§2).

À l’impact d’un sort, son signe apparaît près de la cible (deux cellules à
x±2, comme les marqueurs de l’attaque de base), dans la couleur de l’élément ;
pour une fusion, les signes des composants se suivent côte à côte.

### 5.2 Chiffre de dégâts

Le montant réel, précédé de `-`. Position basse : au-dessus de la barre de
vie, centré sur la cible ; en mode compact, au-dessus du glyphe ; pour le
monolithe, au-dessus de son sprite. Position haute : une cellule plus haut.

| Temps | Position | Couleur |
| --- | --- | --- |
| 0–350 ms | basse | `White` sur un monstre, `RedLight` sur le monolithe |
| 350–600 ms | haute | `White` sur un monstre, `RedLight` sur le monolithe |
| 600–700 ms | haute | `GrayDark` |

`White` sur un monstre, `RedLight` sur le monolithe. L’extinction se fait par
la couleur, sans attribut. Le `GrayDark` évite la collision avec le bord de
l’arène (`-` en `GrayLight`). Un seul chiffre par entité et par tranche de
500 ms, sauf pour les clics du joueur sur l’attaque de base : chaque coup
remplace le chiffre en cours (§2).

### 5.3 Mort d’un monstre

400 ms à la dernière position affichée du monstre : 100 ms d’éclair (la cible
est dessinée en `White`), 150 ms en `x` `GrayLight`, 150 ms en `.` `GrayDark`.
Le monstre n’est plus dessiné par la couche des entités pendant ce temps ;
l’effet occupe la couche « effets ponctuels ».

```
t = 0–100 ms     t = 100–250 ms     t = 250–400 ms
  /\_/\            x   x              .   .
   o o               x                  .
   \_/             x   x              .   .
  White            GrayLight          GrayDark
```

Aujourd’hui, le monstre disparaît d’un coup.

### 5.4 Monolithe touché

À chaque dégât reçu par le monolithe : flash de 100 ms sur son sprite,
chiffre `RedLight` (§5.2), cadre de l’arène en `RedLight` pendant 200 ms. Le
cadre ne passe en alerte qu’une fois par 500 ms au plus, même si plusieurs
monstres attaquent.

```
+-------------------------------+  cadre RedLight, 200 ms
|   -10                         |
|   /\                   /\_/\  |
|  [##]                   o o   |
|  [##]                   \_/   |
+-------------------------------+
```

Aujourd’hui, rien ne signale l’attaque : seul le nombre de PV de l’en-tête
change.

### 5.5 Destruction du monolithe

| Temps | Effet |
| --- | --- |
| 0–100 ms | flash sur le sprite |
| 100–600 ms | sprite en `GrayDark`, les `#` remplacés par des `x` |
| 600 ms | panneau de fin de partie |

### 5.6 Panneau de fin de partie

Le panneau existant (50 × 12) recouvre le monolithe détruit. C’est voulu : il
est modal. Aucun effet ne s’y superpose.

## 6. États

### 6.1 Brûlure

En cours sur `feat/spell-progression` : trois pulsations, une par seconde,
2 dégâts de feu chacune ; un nouveau cercle replace les trois échéances sans
cumuler ; à la première pulsation, la brûlure se propage aux monstres non
brûlés à distance 2 ou moins.

Décision du Game Director du 29 décembre 2026 : l’affichage minimal est validé
— marque sur le monstre, flash et chiffre à chaque pulsation, mort visible
(§5.3), en orange. L’étincelle de propagation est une option, hors minimum
validé.

- **Marque** : `^` en `Indexed(208)`, alternant avec `Indexed(214)` toutes les
  250 ms, pendant toute la durée. La marque reprend le signe du feu.
- **Pulsation** : flash de 100 ms et chiffre du montant réel (§5.2).
- **Propagation** : une étincelle `^` `Indexed(208)` va du monstre source à
  chaque monstre nouvellement embrasé, en 150 ms, puis flash sur le
  destinataire. La distance étant courte, l’étincelle ne fait qu’une ou deux
  cellules.
- **Monolithe** : il peut brûler (marque `^` à droite de son sprite, sur la
  ligne du haut), mais il n’est ni source ni cible de propagation.

Livré le 29 décembre 2026 (PR #14) : marque `^` en `Indexed(208)` alternant
avec `Indexed(214)` toutes les 250 ms selon l’âge de la brûlure, flash `White`
de 100 ms et chiffre du montant réel à chaque pulsation (`White` sur un
monstre, `RedLight` sur le monolithe), mort visible sur une pulsation mortelle.
En 16 couleurs, la marque suit le repli du feu (`YellowLight`). Restent dans
T18 : l’étincelle de propagation (option), la marque de gel (à valider), la
limite de deux marques puis `+`.

Le gel n’annule pas la brûlure : les deux marques peuvent coexister. Avec
l’équilibrage actuel, les monstres des vagues 1 à 3 meurent sur l’impact et ne
brûlent jamais ; seul le monolithe brûle. Pour voir un monstre brûler : à
partir de la vague 4.

### 6.2 Gel

En cours sur `feat/spell-progression` (874dd1a) : 50 % de la vitesse pendant
2 s, sans cumul ; toucher à nouveau un monstre gelé renouvelle les 2 s.

- **Marque** : `~` en `BlueLight` pendant 2 s, `Blue` sur les 500 dernières
  millisecondes. Le glyphe `~` n’est le signe d’aucun sort confirmé ; à revoir
  avec le roster.

Aujourd’hui, le gel n’a aucun affichage.

### 6.3 Règles communes aux marques

- **Position** : à droite de la barre de vie, sur la même ligne ; en mode
  compact, à droite de `[m]` ; pour le monolithe, à droite du sprite.
- **Nombre** : deux marques au plus par entité ; au-delà, `+` (pas encore
  implémentée).
- **Case occupée** : la marque n’est dessinée que sur une case libre. En mode
  compact, si un voisin occupe la case, la marque est omise pour cette image
  (R1).
- **Couche** : au-dessus de l’entité, sous la sélection.

### 6.4 Réservations

Signatures réservées pour les statuts évoqués dans les pistes de conception
de `SPELLS.md` (« Les sept éléments »). Elles seront confirmées quand les
statuts existeront.

| Statut | Glyphe | Couleur | Mouvement |
| --- | --- | --- | --- |
| Mouillé | `o` | `Blue` | alternance toutes les secondes |
| Assommé | `#` | `Green` | statique |
| Statique (air) | `-` | `GrayLight` | statique |
| Poison | `%` | `GreenLight` | alternance toutes les secondes |
| Déprimé | `:` | `Magenta` | statique |
| Éclairé | `!` | `YellowLight` | alternance toutes les secondes |

## 7. Grimoire

L’aperçu d’un sort est dessiné avec son signe, dans la couleur de son élément.
Pour une fusion, il alterne les signes des composants. L’attaque de base n’est
pas un sort : elle n’a pas d’aperçu au grimoire. Aujourd’hui (PR #31), l’aperçu
est encore dessiné en `*`, dans la couleur de l’élément.

## 8. Lexique des glyphes

| Glyphe | Sens |
| --- | --- |
| `*` | tracé du geste |
| `^` | signe du cercle de feu, brûlure |
| `o` | signe du triangle d’eau, goutte |
| `+` | marqueur de l’attaque de base, coin du cadre |
| `~` | marque de gel (proposée, à valider) |
| `.` `,` | extinction |
| `-` `_` `/` `\` `\|` | traits : bord d’arène |
| `x` | refus, mort |
| `#` | bloc : monolithe |
| chiffres | dégâts |

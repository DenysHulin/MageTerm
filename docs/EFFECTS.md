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

### 1.1 Tracé en cours

`*` en `White` (aujourd’hui `Cyan`), du premier point tracé jusqu’à la
reconnaissance du symbole, 500 ms après le dernier relâchement. Le glyphe ne
change pas pendant le tracé.

### 1.2 Symbole reconnu, sort lancé

Le tracé est remplacé par l’effet du sort (§2, §3, §4). Le message de statut
annonce le sort et son résultat.

### 1.3 Symbole reconnu sans sort (trait, croix)

| Temps | Glyphe | Couleur |
| --- | --- | --- |
| 0–900 ms | `*` | `GreenLight` |
| 900–1050 ms | `*` | `Green` |
| 1050–1200 ms | `.` | `GrayDark` |

### 1.4 Symbole non reconnu

| Temps | Glyphe | Couleur |
| --- | --- | --- |
| 0–450 ms | `x` | `RedLight` |
| 450–600 ms | `.` | `GrayDark` |

Le changement de glyphe (`*` vers `x`) porte l’information même sans couleur.
Aujourd’hui, le tracé reste en `*` rouge pendant 1,2 s.

### 1.5 Sort indisponible

Même effet que §1.4, avec le message « Sort indisponible. ». Un geste refusé
ne doit jamais ressembler à une réussite. Aujourd’hui, le triangle refusé
affiche le même tracé vert de 1,2 s qu’un lancement réussi.

## 2. Sort de base

Le trait part du monolithe (ou du mage, s’il est représenté plus tard) et vise
le centre affiché de la cible.

| Temps | Effet |
| --- | --- |
| 0–50 ms | `*` `White` au bord du monolithe |
| 50–150 ms | `-` `White` progresse jusqu’au bord de la cible, sans la recouvrir |
| 150–250 ms | flash d’impact sur la cible (§5.1) |
| 150–850 ms | chiffre de dégâts (§5.2) |

```
t = 0–50 ms                      t = 50–150 ms
+-------------------------------+ +-------------------------------+
|                               | |                               |
|                               | |                               |
|                        #####  | |                        #####  |
|                               | |                               |
|   /\                   /\_/\  | |   /\                   /\_/\  |
|  [##]*                  o o   | |  [##]- - - - - - - - -  o o   |
|  [##]                   \_/   | |  [##]                   \_/   |
+-------------------------------+ +-------------------------------+

t = 150–250 ms                   t = 500–750 ms
+-------------------------------+ +-------------------------------+
|                               | |                         -20   |
|                         -20   | |                               |
|                        #####  | |                        #####  |
|                               | |                               |
|   /\                   /\_/\  | |   /\                   /\_/\  |
|  [##]                   o o   | |  [##]                   o o   |
|  [##]                   \_/   | |  [##]                   \_/   |
+-------------------------------+ +-------------------------------+
```

Les quatre images montrent le même cadre ; la ligne du haut est la position
haute du chiffre. À 150–250 ms, le monstre est en inverse (flash) et le
chiffre est en position basse, au-dessus de la barre de vie. À 500 ms, le
chiffre monte d’une cellule ; à 750 ms, il passe en dim et disparaît à
850 ms. Le montant affiché est celui du sort ; aujourd’hui, « -20 » est écrit
en dur.

Sans cible, aucun trait n’est tracé ; le message « Aucune cible vivante
selectionnee. » reste seul.

## 3. Cercle de feu

La zone est l’ellipse inscrite dans les bornes du tracé, bord inclus, comme
aujourd’hui. Le contour compte 65 points.

| Temps | Contour | Intérieur |
| --- | --- | --- |
| 0–150 ms | `*` `White` | — |
| 150–900 ms | `^`, alternant `RedLight` et `Red` toutes les 125 ms | braises `*` et `.` en `Red`, 8 au plus |
| 900–1050 ms | un point sur deux, `.` et `,` en `Red` | — |
| 1050–1200 ms | un point sur deux, `.` et `,` en `GrayDark` | — |

Les braises sont fixes : leur position dépend de la cellule, pas d’un tirage
aléatoire renouvelé à chaque image. Chaque cible touchée reçoit un flash et
un chiffre (§5.1, §5.2) ; le monolithe touché reçoit un chiffre `RedLight`.
En mode compact, le contour reste, les braises disparaissent.

```
0–150 ms                        150–900 ms
+-------------------------------+ +-------------------------------+
|             * * * * *         | |             ^ ^ ^ ^ ^         |
|         *               *     | |         ^       .       ^     |
|       *                   *   | |       ^    *      .       ^   |
|      *                     *  | |      ^        .            ^  |
|       *                   *   | |       ^    .      *       ^   |
|         *               *     | |         ^       .       ^     |
|             * * * * *         | |             ^ ^ ^ ^ ^         |
+-------------------------------+ +-------------------------------+

900–1200 ms
+-------------------------------+
|             .   .   .         |
|         ,               .     |
|       .                   ,   |
|      ,                     .  |
|       .                   ,   |
|         .               ,     |
|             .   .   .         |
+-------------------------------+
```

Avec la brûlure de `feat/spell-progression`, chaque monstre touché porte en
plus la marque de brûlure (§6.1).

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
| 0–150 ms | `*` `BlueLight` | — |
| 150–900 ms | `/` `\` `_` en `Blue`, alternant avec `BlueLight` toutes les 500 ms | gouttes `o` en `BlueLight`, 6 au plus |
| 900–1200 ms | un point sur deux, `.` en `GrayLight` | — |

Les glyphes de contour suivent la pente de chaque côté (`/`, `\`, `_`, `|`).
Chaque monstre touché pour la première fois reçoit un flash et un chiffre
(§5.1, §5.2) ; les survivants portent la marque de gel (§6.2). Un monstre
encore gelé qu’on touche à nouveau ne reçoit ni flash ni chiffre : sa marque
est renouvelée. Avant l’acquisition du sort, le tracé reconnu affiche l’effet
de refus (§1.5). En mode compact, le contour reste, les gouttes disparaissent.

```
0–150 ms                        150–900 ms
+-------------------------------+ +-------------------------------+
|               *               | |               /\              |
|              * *              | |              /  \             |
|             *   *             | |             / o  \            |
|            *     *            | |            /   o  \           |
|           *       *           | |           /  o     \          |
|          *         *          | |          /     o    \         |
|         * * * * * * *         | |         /____________\        |
+-------------------------------+ +-------------------------------+
```

## 5. Retours de combat

### 5.1 Flash d’impact

100 ms, attribut inverse sur le sprite de la cible : le rouge sur fond noir
devient noir sur fond rouge. En mouvements réduits, gras au lieu d’inverse.
Le flash ne s’ajoute pas à un autre flash sur la même entité à moins de
500 ms d’écart.

### 5.2 Chiffre de dégâts

Le montant réel, précédé de `-`. Position basse : au-dessus de la barre de
vie, centré sur la cible ; en mode compact, au-dessus du glyphe ; pour le
monolithe, au-dessus de son sprite. Position haute : une cellule plus haut.

| Temps | Position | Attribut |
| --- | --- | --- |
| 0–350 ms | basse | normal |
| 350–600 ms | haute | normal |
| 600–700 ms | haute | dim |

`White` sur un monstre, `RedLight` sur le monolithe. Un seul chiffre par
entité et par tranche de 500 ms.

### 5.3 Mort d’un monstre

400 ms à la dernière position affichée du monstre. Le monstre n’est plus
dessiné par la couche des entités pendant ce temps ; l’effet occupe la couche
« projectile ».

```
t = 0–100 ms     t = 100–250 ms     t = 250–400 ms
  /\_/\            x   x              .   .
   o o               x                  .
   \_/             x   x              .   .
  (inverse)        GrayLight          GrayDark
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

- **Marque** : `^` en `RedLight`, alternant avec `Red` toutes les 250 ms,
  pendant toute la durée.
- **Pulsation** : flash de 100 ms et chiffre du montant réel (§5.2).
- **Propagation** : une étincelle `*` `RedLight` va du monstre source à
  chaque monstre nouvellement embrasé, en 150 ms, puis flash sur le
  destinataire. La distance étant courte, l’étincelle ne fait qu’une ou deux
  cellules.
- **Monolithe** : il peut brûler (marque `^` à droite de son sprite), mais il
  n’est ni source ni cible de propagation.

Aujourd’hui, la brûlure n’a aucun affichage.

### 6.2 Gel

En cours sur `feat/spell-progression` (874dd1a) : 50 % de la vitesse pendant
2 s, sans cumul ; toucher à nouveau un monstre gelé renouvelle les 2 s.

- **Marque** : `*` en `BlueLight` pendant 2 s, `Blue` sur les 500 dernières
  millisecondes. Le glyphe `*` est la seule forme ASCII qui évoque la glace ;
  en marque d’état, à droite de la barre de vie, il ne se confond pas avec
  les étincelles des effets.

Aujourd’hui, le gel n’a aucun affichage.

### 6.3 Règles communes aux marques

- **Position** : à droite de la barre de vie, sur la même ligne ; en mode
  compact, à droite de `[m]` ; pour le monolithe, à droite du sprite.
- **Nombre** : deux marques au plus par entité ; au-delà, `+`.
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

L’aperçu d’un sort (21 × 7 en `*`) prend la couleur de son élément :
`White` pour le sort de base, `RedLight` pour le feu, `Blue` pour
l’eau. Aujourd’hui, il est jaune pour tous les sorts, comme la sélection.

## 8. Lexique des glyphes

| Glyphe | Sens |
| --- | --- |
| `*` | étincelle, particule, tracé ; glace en marque d’état |
| `^` | flamme, brûlure |
| `o` | goutte |
| `.` `,` | braise, extinction |
| `-` `_` `/` `\` `\|` | traits : projectile, contours |
| `x` | refus, mort |
| `#` | bloc : monolithe, terre |
| chiffres | dégâts |

# Direction visuelle et règles des effets

> Statut : proposition de l’ArtDirector, à valider par le Game Director / PO.
> Base : `main` (80406ed) et les travaux en cours sur `feat/spell-progression` (874dd1a).
> Date : 27 décembre 2026.

Décisions validées par le Game Director le 28 décembre 2026 :

1. Pas de mage sur le plateau. L’attaque de base ne part d’aucune direction : le
   trait parti du monolithe est supprimé ; l’attaque se manifeste par un petit
   effet d’impact sur le monstre touché.
2. Chaque tentative de sort montre son issue dans l’arène : réussite, réussite
   sans effet, échec, annulation.

Ces deux décisions sont appliquées dans les sections concernées ; le reste du
document demeure une proposition à valider.

Décision du 2 janvier 2027 : l’attaque déclenchée au clic est l’« attaque de
base » ; elle ne fait pas partie du roster des sorts et n’a ni élément ni
couleur élémentaire.

Ce document fixe le cadre commun des effets visuels de MageTerm : ce qui est
autorisé, ce qui est interdit, quelle couleur signifie quoi, dans quel ordre
les couches se dessinent et quelles durées utiliser. Le catalogue des effets,
sort par sort, est dans `EFFECTS.md`. Le Markdown n’est pas chargé par le jeu.

## 1. Intention

MageTerm est un grimoire dans un terminal. Le joueur trace ses sorts à la
souris ; l’arène est petite (33 × 17 cellules en 80 × 24) et chaque cellule
est environ deux fois plus haute que large. Un effet se fait donc avec peu de
glyphes, grands et contrastés, plutôt qu’avec une pluie de particules.

Chaque effet suit trois temps : **apparaître** (150 ms au plus), **tenir**,
**s’éteindre**. Le joueur doit toujours pouvoir répondre à trois questions :
où sont les monstres, que fait le monolithe, qu’a fait mon sort.

## 2. Socle technique

Le socle est ce qui existe aujourd’hui. Les effets décrits dans `EFFECTS.md` ne
demandent rien de plus.

- **Glyphes** : ASCII uniquement, un octet par cellule. L’API de dessin
  actuelle (`RenderHelper::drawChar`, `drawText`, `drawSprite`) travaille à
  l’octet ; un caractère Unicode ou large ne peut pas être dessiné sans la
  réécrire.
- **Couleurs** : palette 16, plus deux couleurs indexées 256 pour le feu
  (`ftxui::Color::Palette256(208)` orange, nommée `DarkOrange`, et
  `Palette256(214)` orange clair, nommée `Orange1`). Pas de truecolor. Quand
  le terminal annonce 16 couleurs, FTXUI ramène ces deux indices à
  `YellowLight` (jaune vif) : le feu reste distinct du rouge, mais le
  scintillement disparaît, les deux phases deviennent égales.
- **Attributs** : aucun attribut n’est requis. L’inverse est une option pour le
  flash d’impact, si le Game Director valide les attributs ; le gras et le dim
  ne sont pas utilisés.
- **Attributs interdits** : clignotement, souligné, double soulignement,
  barré. Le clignotement n’est pas fiable d’un terminal à l’autre.
- **Cadence** : la boucle tourne à environ 60 images par seconde au plus et
  redessine toute l’image à chaque itération ; aucun état de pixel ne
  persiste. Un effet est donc recalculé à chaque image.
- **Tailles** : terminal d’au moins 64 × 22 ; cadre d’arène d’au moins
  12 × 12 ; mode compact sous 33 × 23 de cadre (en 80 × 24, le cadre fait
  environ 33 × 17 : monstres en `m`, pas de sprites ni de barres de vie).

Hors socle, pour plus tard et sans besoin identifié par les effets actuels :
glyphes Unicode (blocs, nuances), truecolor. Ce sont des options, pas des
prérequis.

## 3. Règles

**R1 — L’état du plateau reste lisible.** Un effet ne masque jamais la barre
de vie, le cadre de sélection, l’en-tête ni le pied. Il ne masque le glyphe
d’une entité (monolithe, monstre) que pendant un flash d’impact, 100 ms au
plus. À tout instant, les effets occupent moins d’un quart des cellules de
l’arène.

**R2 — Jamais la couleur seule.** Chaque élément de jeu se reconnaît par trois
signatures : une couleur, un glyphe ou une forme, un mouvement. En monochrome,
le jeu reste jouable. Deux éléments de l’arène qui partagent une couleur ont
des glyphes différents ; deux éléments qui partagent un glyphe ont des
couleurs différentes.

**R3 — Dans l’arène, une couleur a un seul sens.** Le cyan est au monolithe,
le rouge aux monstres et au refus, l’orange au feu, le jaune à la sélection,
le blanc au geste en cours et au libellé `MONOLITHE`. Le vert n’y sert qu’à la barre de vie.

**R4 — Le temps est une fonction.** Un effet est une fonction pure du temps
écoulé depuis son déclenchement et de ses paramètres. Aucun effet ne dépend
d’un état caché. Conséquence : chaque effet se teste à des instants fixes.

**R5 — Rien de plus court que 100 ms.** À environ 60 images par seconde,
100 ms font six images ; en dessous, l’effet n’est pas vu. Rien ne dure plus
de 1,2 s dans l’arène, sauf les indicateurs de statut.

**R6 — Tout effet s’éteint.** La dernière phase de chaque effet est visible :
glyphes plus rares, couleur atténuée. Un effet ne disparaît pas d’un coup.

**R7 — Pas de clignotement.** L’attribut de clignotement n’est pas utilisé. Le
scintillement ne touche que les glyphes d’un effet, jamais une entité ni le
cadre entier. L’option « mouvements réduits » le désactive (§7).

**R8 — Le mode compact reste lisible.** Sous 33 × 23 de cadre, un effet garde
sa silhouette et perd ses détails (braises, gouttes). Les chiffres de dégâts
restent : ce sont des informations.

## 4. Palette sémantique

Les noms sont ceux de `ftxui::Color` ; le suffixe `Light` désigne la variante
claire de la couleur de base. Deux noms prêtent à confusion : `White` est le
blanc vif et `GrayLight` le gris clair ; `GrayDark` est le gris foncé.
`Indexed(n)` désigne l’index n de la palette 256 ; FTXUI 5 l’écrit
`ftxui::Color::Palette256(n)` ; 208 se nomme `DarkOrange`, 214 `Orange1`. En
16 couleurs, les deux deviennent `YellowLight`.

### 4.1 Dans l’arène

| Rôle | Couleur | Glyphe | Mouvement |
| --- | --- | --- | --- |
| Monolithe vivant | `Cyan` | sprite `/\`, `[##]`, `[##]` | statique |
| Monolithe détruit | `GrayDark` | idem | statique |
| Monstre | `Red` | sprite 3 × 5, ou `m` en mode compact | statique |
| Sélection | `Yellow` | cadre 7 × 5, ou `[ ]` | statique |
| Tracé en cours | `White` | `*` | statique |
| Symbole reconnu (diagnostic) | `GrayLight` | `*` | statique, puis extinction |
| Symbole non reconnu, lancement refusé | `RedLight`, puis `GrayDark` | `x`, puis `.` | statique, puis extinction |
| Impact de l’attaque de base | `White`, puis `GrayDark` | `+`, puis `.` | statique, puis extinction |
| Feu | `Indexed(208)`, `Indexed(214)`, `GrayDark` | `^`, puis `.` `,` | scintillement |
| Eau | `Blue`, `BlueLight`, `GrayLight` | `o`, puis `.` | pulsation |
| Barre de vie | `Green` sur `GrayDark` | glyphes actuels | statique |
| Chiffre de dégâts sur un monstre | `White` | chiffres | montée d’une cellule, extinction en `GrayDark` |
| Chiffre de dégâts sur le monolithe | `RedLight` | chiffres | montée d’une cellule, extinction en `GrayDark` |
| Cadre de l’arène | `GrayLight` | `+ - \|` | statique ; `RedLight` en alerte |
| Flash d’impact | `White` | glyphe de la cible | 100 ms, sans attribut ; inverse en option |

L’éclair est la base du flash d’impact : la cible est dessinée en `White`
pendant 100 ms, sans attribut. L’inverse ne s’y substitue que si le Game
Director valide les attributs.

### 4.2 Brûlure et gel

| Rôle | Couleur | Glyphe | Mouvement |
| --- | --- | --- | --- |
| Brûlure | `Indexed(208)`, alternant avec `Indexed(214)` | `^` | scintillement, 4 alternances par seconde |
| Gel | `BlueLight` | `~` | statique |

### 4.3 Réservations

Ces signatures sont réservées pour les éléments et les statuts évoqués dans
les pistes de conception de `SPELLS.md` (« Les sept éléments »). Elles
seront confirmées quand le contenu existera.

| Élément | Couleur | Statut associé | Marque du statut |
| --- | --- | --- | --- |
| Feu | `Indexed(208)`, `Indexed(214)` | Brûlure | `^` |
| Eau | `Blue`, `BlueLight` | Mouillé | `o` |
| Terre | `Green` | Assommé | `#` |
| Air | `GrayLight`, `White` | Statique | `-` |
| Nature | `GreenLight` | Poison | `%` |
| Ténèbres | `Magenta` | Déprimé | `:` |
| Lumière | `YellowLight` | Éclairé | `!` |

Les signes des sorts de chaque élément seront attribués à la validation du
roster (`SPELLS.md`) : un signe différent par sort, deux sorts d’un même
élément partageant la couleur.

Sur un terminal 16 couleurs, le feu en repli occupe `YellowLight` : la
réservation de la Lumière est à revoir avant d’implémenter ce contenu.

### 4.4 Hors de l’arène

L’en-tête, le pied, l’accueil et le grimoire gardent leurs couleurs actuelles :
cyan pour les titres et les boutons au repos, jaune pour un bouton pressé et
les avertissements, vert pour une réussite, rouge pour un échec. Ils sont
spatialement séparés de l’arène, donc la règle R3 ne s’y applique pas.

### 4.5 Signes des sorts

Décision du Game Director du 2 janvier 2027 : chaque sort a une signature
visuelle propre ; sa couleur reste celle de son élément. Deux sorts d’un même
élément partagent la couleur et se distinguent par leur signe et leur effet.

- S1 — Un signe par sort. Chaque sort a un signe : un glyphe ASCII unique,
  différent de celui de tous les autres sorts, dessiné dans la couleur de
  l’élément du sort.
- S2 — Le signe partout. Le signe apparaît partout où le sort est représenté :
  contour et intérieur de sa zone, impact sur chaque cible touchée, aperçu au
  grimoire.
- S3 — L’effet est propre au sort. Le signe, la forme et le rythme de l’effet
  distinguent les sorts entre eux ; la couleur ne les distingue jamais.
- S4 — Fusion. Le signe d’un sort de fusion est le mix des signes des sorts de
  base de sa recette, dans l’ordre : le contour et l’intérieur alternent ces
  signes, chacun dans la couleur de son élément ; à l’impact, les signes se
  suivent côte à côte.
- S5 — L’attaque de base n’est pas un sort. Elle n’a ni élément, ni couleur
  élémentaire, ni signe. Son impact garde un marqueur neutre : `+` en `White`.
- S6 — Les glyphes génériques ne sont pas des signes : tracé en cours `*`,
  refus `x`, extinction `.` `,`, cadre `+ - |`, chiffres.

| Sort | Élément | Couleur | Signe | Effet propre |
| --- | --- | --- | --- | --- |
| Cercle de feu | Feu | `Indexed(208)`, `Indexed(214)` | `^` | contour et intérieur en `^`, scintillement 208 ↔ 214 toutes les 125 ms |
| Triangle d’eau | Eau | `Blue`, `BlueLight` | `o` | contour et intérieur en `o`, pulsation `Blue` ↔ `BlueLight` toutes les 500 ms |

Les autres sorts du roster recevront leur signe à la validation du roster ;
aucun signe n’est réservé avant.

## 5. Couches

Du fond vers l’avant :

1. Cadre de l’arène.
2. Zones (cercle de feu, triangle d’eau).
3. Effets ponctuels (marqueurs d’impact, mort d’un monstre).
4. Entités : monolithe, monstres, avec leur barre de vie et leur libellé.
5. Statuts (glyphes attachés à une entité).
6. Sélection.
7. Chiffres de dégâts.
8. Panneaux (fin de partie).

La couche la plus haute gagne sur une cellule. Entre deux effets de la même
couche, le plus récent gagne. Un effet ponctuel passe sous les entités : les
marqueurs d’impact bordent le sprite sans le recouvrir, la mort d’un monstre
occupe sa dernière position affichée.

## 6. Temps

| Effet | Durée | Phases |
| --- | --- | --- |
| Symbole reconnu (diagnostic) | 1 200 ms | 900 ms visible, 300 ms d’extinction |
| Refus (symbole non reconnu, sort indisponible) | 600 ms | 450 ms en `x` `RedLight`, 150 ms en `.` `GrayDark` |
| Annulation | 300 ms | `.` `GrayDark`, sans `x` |
| Impact de l’attaque de base | 700 ms | éclair 100 ms, marqueurs 100 ms, chiffre 700 ms |
| Flash d’impact | 100 ms | — |
| Chiffre de dégâts | 700 ms | 350 ms en position basse, 250 ms en position haute, 100 ms d’extinction |
| Cercle de feu | 1 200 ms | 150 ms d’allumage, 750 ms de flamme, 300 ms d’extinction |
| Triangle d’eau | 1 200 ms | 150 ms d’apparition, 750 ms de tenue, 300 ms d’extinction |
| Mort d’un monstre | 400 ms | 100 ms de flash, 150 ms en `x`, 150 ms en `.` |
| Monolithe touché | 200 ms | cadre en alerte 200 ms, flash 100 ms, chiffre 700 ms |
| Destruction du monolithe | 600 ms | 100 ms de flash, 500 ms en `GrayDark` |
| Pulsation de brûlure | 100 ms | flash et chiffre |
| Étincelle de propagation | 150 ms | — |
| Indicateur de statut | continu | 1 à 4 alternances par seconde |

Un même effet ne se déclenche pas deux fois sur la même entité à moins de
500 ms d’écart (chiffre, flash, alerte du cadre). Cette limite évite le
clignotement quand plusieurs monstres attaquent le monolithe. Les clics du
joueur sur l’attaque de base ne sont pas limités : chaque coup relance l’éclair
et remplace le chiffre en cours (`EFFECTS.md` §2).

## 7. Confort et accessibilité

- La redondance couleur / glyphe / mouvement (R2) est la première protection
  pour les daltoniens.
- Aucun flash ne couvre plus d’un quart de l’arène. Le scintillement le plus
  rapide fait 8 alternances par seconde (une toutes les 125 ms), sur les
  glyphes d’un effet seulement.
- **Option « mouvements réduits »** : `MAGETERM_FX=reduced`. Le
  scintillement et la pulsation sont remplacés par la couleur la plus
  claire, fixe ; les chiffres ne montent plus. Les flashs d’impact restent,
  sans attribut.

## 8. Vérification

- **Tests** : chaque effet est rendu dans un `ftxui::Screen` en mémoire à des
  instants fixes (début, milieu, fin) ; le test vérifie le glyphe et la
  couleur de quelques cellules, et l’ordre des couches (un effet ne masque
  ni la sélection ni une barre de vie). Aucun test ne dépend d’un terminal
  réel.
- **Recette manuelle** : trois tailles de terminal — 80 × 24 (mode compact),
  64 × 30 (sprites ; seuil calculé, à confirmer), 120 × 40 — avec
  `MAGETERM_CELL_ASPECT=2`. Pour chaque effet, les trois temps doivent être
  visibles et l’état du plateau lisible.

## 9. État de départ

Constaté le 27 décembre 2026 sur `main` (80406ed) :

- Deux sorts jouables : sort de base (trait jaune `*`, 0,12 s) et cercle de
  feu (anneau rouge de 65 points, 1,2 s). Deux symboles de diagnostic
  (trait, croix), sans effet de combat.
- Un seul type de monstre, sans animation de mort ; aucun statut ; aucun
  chiffre de dégâts, flash ni secousse.
- Rendu en ASCII, palette 16, sans attribut ; aucun module d’animation.
- Collisions de couleurs dans l’arène : rouge pour les monstres, le tracé non
  reconnu, l’anneau de feu et la fin de partie ; cyan pour le monolithe, le
  tracé en cours et les boutons ; jaune pour la sélection, le trait du sort
  de base et les avertissements.

Sur `feat/spell-progression` (874dd1a) :

- Le triangle d’eau inflige 10 dégâts d’eau à la première touche et gèle les
  survivants à 50 % de leur vitesse pendant 2 s, mais il n’affiche qu’un
  tracé vert de 1,2 s, sans contour de zone.
- La brûlure (trois pulsations, une par seconde, avec propagation) et le gel
  existent côté règles, sans aucun affichage.
- Le cercle de feu passe à 30 dégâts, plus 5 par seconde de tracé.

## 10. Hors périmètre

Ces sujets relèvent du game design ou de l’UX ; le guide fournit des
signatures visuelles mais ne décide pas de leur existence :

- règles des statuts (durée, cumul, propagation). La brûlure et le gel
  existent sur `feat/spell-progression` ; le guide décrit leur affichage, pas
  leurs règles ;
- signes des sorts non confirmés (roster en attente de validation) ;
- boss, récompenses, fusions.

## 11. Points à valider

1. Le socle : ASCII, palette 16, sans attribut, plus l’orange indexé 256 du
   feu ; inverse en option pour le flash d’impact.
2. Le cadre de l’arène en `GrayLight` au lieu de `White`.
3. L’option `MAGETERM_FX=reduced`.
4. Les identifiants de tâches T14 à T21 et V08 dans `docs/TASKS.md` (T10 à
   T13 et V06 sont déjà pris sur `feat/spell-progression`).
5. Le rattachement des effets aux sorts en cours sur
   `feat/spell-progression` (triangle d’eau, brûlure), décrits dans
   `EFFECTS.md`. La branche n’est pas fusionnée : ces effets sont spécifiés
   mais pas encore rattachés à une version du jeu.
6. La liste des éléments : `src/core/damage/Damage.hpp` déclare six types de
   dégâts (Normal, Fire, Water, Thunder, Air, Ground), alors que `SPELLS.md`
   propose sept éléments (Feu, Eau, Terre, Air, Nature, Ténèbres, Lumière),
   sans Tonnerre. Les réservations de §4.3 suivent la liste de `SPELLS.md` ;
   elles sont à revoir si l’autre liste est retenue.

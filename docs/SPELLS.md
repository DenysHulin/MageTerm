# Sorts de base — fiches à compléter

Les deux premières fiches décrivent les sorts de départ. Le [soutien Eau](#soutien-eau)
est jouable après la première vague survécue.
Le tableau des sept éléments présente les pistes de conception. Le [catalogue](CATALOG.md)
décrit les structures techniques et les [fusions](FUSIONS.md) ont leur propre fiche.
Les fichiers Markdown ne sont pas chargés directement par le jeu.

## Attaque de base actuelle

Décision du 2 janvier 2027 : l’attaque déclenchée au clic est l’« attaque de base ».
Elle ne fait pas partie du roster des sorts : pas d’élément, pas de couleur
élémentaire, pas de signe de sort. L’identifiant `basic` est conservé.

- Identifiant : `basic`.
- Commande : clic court gauche, lancement au relâchement.
- Cible du prototype : monstre sélectionné ; cliquer sur un monstre le sélectionne.
- Effet : 20 dégâts normaux, avec les résistances de la cible.
- Disponibilité du prototype : au démarrage d’une partie par Jouer.
- Découverte : dès sa disponibilité, conservée dans le grimoire.
- Contribution à une fusion : sans objet, l’attaque de base n’est pas un sort.

## Cercle de feu actuel

- Identifiant : `fire.circle`.
- Symbole : `cercle`, dessiné au bouton gauche, éventuellement en plusieurs traits.
- Validation du symbole : 500 ms après le dernier relâchement.
- Zone : position et taille du cercle reconnu, selon le centre affiché des cibles.
- Effet : 20 dégâts de feu instantanés par cible, une seule fois, résistances appliquées.
- Cibles : tous les monstres dans la zone et le monolithe s’il s’y trouve, bord inclus.
- Disponibilité du prototype : au démarrage d’une partie par Jouer.
- Découverte : dès sa disponibilité, conservée dans le grimoire.
- Recettes utilisant ce sort : à définir.

Le trait et la croix sont encore des diagnostics de reconnaissance, sans effet
de combat et sans entrée de sort dans le grimoire.

<a id="disponibilite"></a>
## Disponibilité et lancement validés (C04/C08)

**Acté.** La mise à disposition découvre immédiatement le sort. Une découverte
enregistrée persiste après relance. La disponibilité est recréée par partie.
Accorder un sort ne le lance pas. À l’accueil, aucun sort n’est disponible.

**Prototype.** Les contrôles de disponibilité sont actifs. Les
[tests de saisie](../tests/FireCircleTest.cpp) utilisent un sort supplémentaire
fictif et des signaux de boss simulés. Si le monolithe survit à la vague 1,
le jeu débloque le soutien Eau (`water.triangle`). Avant acquisition, le triangle
reconnu affiche « Sort indisponible. » sans effet. Après acquisition, il
applique les [dégâts d’eau et le gel](#soutien-eau) selon l’état de chaque cible.

**Décisions validées pour G05/P03**

1. Jouer et Recommencer accordent uniquement `basic` et `fire.circle`,
   selon une liste explicite indépendante des effets du catalogue.
2. Refuser tout clic ou geste correspondant à un sort indisponible. Garder
   la sélection, même vide ou si le clic vise un autre monstre. Aucun lancement,
   aucune substitution, aucun dégât et aucune découverte.
3. Acquérir un sort le rend utilisable dès la saisie suivante sans le lancer.
   Sa découverte persiste au grimoire. Hors liste initiale, il faut l’acquérir
   à nouveau à chaque partie.

**Contrôles de saisie.** Vérifier `basic` avant de changer de cible. Pour un
geste de sort, retrouver l’identifiant associé au symbole dans le catalogue
(`cercle` → `fire.circle`), puis vérifier sa disponibilité dans `runSpells()`
comme pour le clic. Le cercle fictif a son propre symbole et son propre
identifiant. Les diagnostics restent sans effet. Le texte « Sort indisponible »
signale un refus.

| Cas à tester | Disponibilité | Grimoire | Effet attendu sur une cible valide |
| --- | --- | --- | --- |
| Jouer ou Recommencer, `basic` | Oui | Inscrit une fois | Clic, 20 dégâts normaux avant résistances |
| Jouer ou Recommencer, `fire.circle` | Oui | Inscrit une fois | Cercle, 20 dégâts de feu par cible avant résistances |
| Retirer chacun de la liste pour un test, avant attribution | Non | Inchangé | Clic ou geste refusé |
| Cercle fictif hors liste, symbole distinct, inconnu | Non | Absent | Geste refusé |
| Même cercle hors liste, déjà connu | Non | Connu | Geste refusé |
| Après `grantSpell()` pour chaque sort testé | Oui | Inscrit une fois | Effet de sa fiche ou du test, une fois par cible |
| Partie suivante, sans autre acquisition | Seulement les sorts de départ | Découvertes conservées | Les sorts hors liste restent sans effet |

**Contrôles de régression pour G05/P03**

- Sur chaque refus, compter **zéro appel au lancement**.
  Vérifier séparément les PV, les découvertes et, au clic, la sélection.
- Retirer tour à tour chaque sort initial de la liste de test. Comparer les
  saisies avant et après `grantSpell()`. L’attribution, même répétée, ne
  lance rien. Mesurer les dégâts à la saisie suivante.
- Après avoir accordé le cercle fictif, restaurer la liste initiale validée
  et cliquer sur Recommencer. Vérifier que `runSpells()` contient exactement
  `basic` et `fire.circle`. Le cercle fictif reste connu et son geste refusé.
  Répéter après fermeture, rechargement d’une sauvegarde valide et Jouer.

<a id="paliers"></a>

### Paliers de récompense validés (C04)

Si le monolithe survit à la vague 1, le joueur reçoit automatiquement le
[soutien Eau](#soutien-eau). Ensuite, chaque boss vaincu donne un autre sort
si le monolithe survit. Résoudre la survie du monolithe avant toute attribution.
Chaque palier ne vaut qu’une fois par partie, sans menu ni cumul des doublons.
Les règles C08 s’appliquent à chaque attribution.

**Scénarios de régression (G04/G05/P03)**

| Situation | Résultat attendu |
| --- | --- |
| Première vague en cours, puis terminée avec le monolithe intact ou blessé mais vivant | Aucun gain anticipé, puis une attribution sans menu ni lancement. Le sort est découvert et utilisable dès la saisie suivante. |
| Fin de vague signalée deux fois, puis vague ordinaire suivante | Aucun gain supplémentaire. |
| Deux boss distincts vaincus avec survie du monolithe | Une attribution par boss. Répéter le signal de mort du même boss ne donne rien de plus. |
| Monolithe détruit en même temps que le dernier ennemi de la première vague ou qu’un boss | Défaite sans attribution ni découverte liée à ce palier. |
| Sort déjà disponible à un autre palier | Aucune copie ni effet cumulé. Le palier ne peut pas être rejoué. |
| Recommencer ou relancer puis Jouer | Seule la découverte persiste. Les paliers sont réinitialisés et seuls les deux sorts initiaux sont disponibles. Franchir à nouveau le palier redonne accès au sort connu sans doubler son entrée. |
| Identifiant de récompense inconnu | Rejet avant la partie, sans exception, découverte ni consommation du palier. Une configuration corrigée permet une seule attribution. |

**Contenu à définir.** Les sorts des boss (C03), les boss et leurs
conditions d’apparition (C05) et les achats (C06) restent ouverts. Ces tests
peuvent employer des données fictives. Pour les fusions différées (C02/C03
puis G02), distinguer découverte de recette et attribution du résultat.

Le cercle fictif sert uniquement aux tests. La connaissance d’un sort ne
suffit jamais à établir sa disponibilité. Voir [progression](SAVE.md).

<a id="soutien-eau"></a>

## Soutien Eau — première récompense

**Conception validée pour G05.** Si le monolithe survit à la vague 1, le
joueur débloque le soutien Eau. Au lancement uniquement, le triangle fermé
cible les monstres dont le centre se trouve dans le triangle tracé, bord
inclus. Le sort ne touche jamais le monolithe.

**Dégâts et gel validés le 27 décembre.** La première touche inflige
10 dégâts d’eau à chaque monstre non gelé. Dans le prototype, la résistance
à l’eau réduit ces dégâts. Les survivants sont gelés
pendant 2 s et marchent à 50 % de leur vitesse habituelle. Le gel ne change
pas la cadence d’attaque, ne provoque aucune conduction et n’interagit pas avec le feu.
Toucher à nouveau un monstre encore gelé renouvelle les 2 s sans dégâts
supplémentaires ni cumul. Après expiration, la prochaine touche inflige
de nouveau des dégâts. Reste à évaluer en jeu si les relances successives
permettent de maintenir le gel en permanence.

**Seuils validés par le propriétaire.** Soit L la longueur du plus grand
côté. La distance perpendiculaire du sommet opposé à la droite de ce côté
doit atteindre au moins 10 % de L (aire ≥ 0,05 × L²). Indépendamment de
cette hauteur minimale, l’écart entre le début et la fin du tracé doit
être inférieur ou égal à 10 % de L.

**Prototype actuel.** À la reconnaissance du geste, le jeu teste une seule
fois les centres simulés des monstres vivants, projetés sans arrondi aux
cases ni décalage graphique. Sortir du triangle ne retire pas l’effet.
Entrer après le lancement ne le déclenche pas.

**Réglages techniques du prototype.** Tracer un seul trait d’au moins
quatre points. L’écart latéral à la droite de chaque côté ne doit pas
dépasser 8 % de L, ou une demi-diagonale de cellule si elle est plus grande.
Les positions étant arrondies aux cellules, chaque coin peut être déplacé de
0,35 cellule pour ce seul contrôle, si la hauteur atteint 25 % de L et si
quatre points du tracé n’enferment pas plus de 11 % d’aire en plus que trois. Ces
tolérances ne modifient ni les deux seuils validés ni la zone de ciblage. En cas d’ambiguïté, le triangle fermé valide a
priorité uniquement sur le trait, avant le contrôle de disponibilité.

**Critères de validation**

- **Reconnaissance.** Avec le catalogue complet et une base horizontale de
  100 unités, les [tests](../tests/WaveTest.cpp) classent les hauteurs de
  1 % et 9 % comme traits et celles de 10 %, 16 % et 20 % comme triangles.
- **Combat.** Avec le catalogue complet et une cible dans la zone, les
  tests vérifient qu’à 1 % et 9 %, le trait ne cause ni dégâts ni gel
  avant ou après acquisition. À 10 % et 20 %, le triangle affiche
  « Sort indisponible. » sans effet avant acquisition. Après acquisition,
  la cible passe de 60 à 50 PV et gèle. À 16 %, les tests automatisés
  couvrent seulement la reconnaissance.
- Préserver le trait simple et le retour strictement colinéaire comme
  traits, la croix diagnostique, le cercle de feu et le clic sans symbole.
- Avant la fin de la vague 1, le triangle ne produit aucun effet, même si
  le sort est connu. Si le monolithe survit, vérifier les [paliers](#paliers)
  et lancer le sort dès la saisie suivante avec un triangle fermé.
- Pour un triangle par ailleurs valide dont le plus grand côté mesure
  100 unités, accepter un écart de 10 unités et refuser 10,1 unités.
- Placer trois monstres sans résistance à l’eau à 60 PV, leurs centres
  respectivement à l’intérieur, sur un côté et juste dehors. Au lancement,
  vérifier 50, 50 et 60 PV et des vitesses de 50 %, 50 % et 100 %.
  Faire sortir le premier et entrer le dernier. Le premier reste gelé,
  le dernier reste indemne. Sans relance, le gel expire à 2 s.
- Relancer à 1 s sur le premier et le dernier uniquement. Tous deux ont
  alors 50 PV et marchent à 50 % jusqu’à 3 s. Le deuxième dégèle à 2 s.
  Après expiration, une nouvelle touche sur le premier le laisse à 40 PV.
- Avec 50 % de résistance à l’eau, vérifier une perte de 5 PV à la première
  touche et aucune pendant le gel. Vérifier que le monolithe conserve ses
  PV même dans la zone et que la cadence d’attaque reste inchangée.

## Les sept éléments — pistes de conception

Le tableau reprend les libellés anglais du tableau blanc. Ces propositions
ne modifient pas les sorts actuels. Le statut proposé `wet` et sa conduction
ne font pas partie du gel du [soutien Eau](#soutien-eau).

| Élément | Attaque de base | Soutien de base | Statut | Effet du statut |
| --- | --- | --- | --- | --- |
| Feu (Fire) | burn | target circle fire | burn | DoT + propagation |
| Eau (Water) | slow | ice slow | wet | slow + conduction |
| Terre (Ground) | immobilize on impact | pillar | concussed | slow + disorientation |
| Air | knockback | knockback armor | static | paralyzed + close damage |
| Nature | poison + propagation | bramble armor | poison | DoT + propagation |
| Ténèbres (Darkness) | Cull | shared damage | depressed | slow + friendly attack |
| Lumière (Light) | chain | heal | Enlightened | more damage from light |

« DoT » désigne des dégâts sur la durée.

**Confirmations de conception.** La propagation est confirmée pour Fire et
Nature. Son déclenchement, ses cibles et ses limites restent ouverts.
Le statut de Lumière s’écrit `Enlightened`.
Avec Cull, l’attaque de base des ténèbres, le monstre meurt automatiquement
dès que ses PV atteignent ou passent sous un seuil dont la valeur reste à définir.

**Annotations à clarifier.** Quels sorts appliquent le statut de leur élément ?
Préciser la durée, le cumul et les interactions avec le monolithe.

| Élément | Questions ouvertes |
| --- | --- |
| Feu | `target circle fire` désigne-t-il `fire.circle` ? Le cercle jouable inflige uniquement des dégâts instantanés. |
| Eau | Que conduit `wet` et entre quelles cibles ? Comment le soutien Eau interagit-il avec les autres sources de ralentissement ? |
| Terre | `pillar` bloque-t-il les déplacements ? Comment la désorientation modifie-t-elle la trajectoire ? |
| Air | Qui subit `close damage` et à quelle distance ? Quel événement déclenche le recul de l’armure ? |
| Nature | Le poison se propage-t-il à l’impact ou pendant les dégâts périodiques ? Qui reçoit `bramble armor` ? |
| Ténèbres | Quel seuil pour Cull ? Qui partage les dégâts et qui attaque qui sous `friendly attack` ? |
| Lumière | Quelles cibles relie `chain` ? Qui peut recevoir le soin et quels dégâts de lumière sont amplifiés ? |

## Fiche d’un nouveau sort

- Identifiant stable :
- Nom affiché et famille (dégâts, protection, blocage, soins, contrôle) :
- Commande ou symbole, avec exemples de tracés :
- Cible et zone :
- Effet et type :
- Valeurs et durée :
- Conditions de disponibilité pendant une partie :
- Acquisition/récompense :
- Retour visuel en cas de réussite et d’échec :
- Recettes de fusion auxquelles il participe :

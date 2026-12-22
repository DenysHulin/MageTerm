# Vision de MageTerm

Ce document formalise la vision exprimée le 6 décembre 2026. Il décrit le jeu
visé ; il ne signifie pas que les fonctionnalités sont déjà implémentées.
Le [plan de tâches](TASKS.md) décline cette vision en travail à réaliser.

## Intention

MageTerm est un rogue-lite de défense d’un monolithe, sur un plateau carré vu
du dessus. Le joueur incarne un mage et utilise uniquement sa souris pour lancer
des sorts. Les ennemis apparaissent au loin et se dirigent vers le monolithe,
placé au centre de la carte.

Pendant une partie, l’attention du joueur doit rester sur le lancement des sorts
et la protection du monolithe. Les actions et les décisions annexes doivent
rester limitées. La réflexion sur les découvertes, les achats et la préparation
se concentre entre les parties.

## Boucle de jeu visée

1. Entre les parties, consulter le grimoire et préparer la prochaine tentative.
2. Commencer une partie et y gagner des sorts de base.
3. Défendre le monolithe à la souris contre des ennemis de plus en plus forts.
4. Affronter des boss, obtenir de nouveaux sorts et découvrir des fusions.
5. En fin de partie, utiliser le score dans une boutique lorsqu’elle apparaît,
   pour acheter des sorts ou des bonus destinés à la prochaine partie.
6. Conserver la progression prévue par la sauvegarde, puis recommencer.

L’articulation précise entre récompenses de boss, acquisition des sorts de base,
fusions et achats reste à définir. La destruction du monolithe termine déjà la
partie dans le prototype ; les autres conditions de fin éventuelles restent ouvertes.

## Plateau, ennemis et difficulté

- Plateau carré, vu du dessus, avec le monolithe au centre.
- Apparition des ennemis à distance, puis déplacement vers le monolithe.
- Renforcement des monstres à mesure que le temps passe dans une partie.
- Cette montée en difficulté inclut une augmentation de leur vie, des attaques
  à distance et des déplacements moins linéaires.
- Des boss participent à la progression et à l’obtention de nouveaux sorts.

Les valeurs, les rythmes d’apparition, les comportements précis et les conditions
d’apparition des boss ne sont pas fixés par cette vision. Les vagues actuelles
constituent un prototype, pas une décision définitive sur le rythme du jeu.

## Lancement des sorts à la souris

Les sorts simples utilisent les boutons de la souris. D’autres sorts nécessitent
de tracer un geste ou un symbole. Les commandes de jeu doivent être réalisables
sans clavier ; les raccourcis techniques actuels du prototype ne définissent pas
l’interface finale.

Les sorts ne se limitent pas aux dégâts : le catalogue doit aussi couvrir la
protection, le blocage, les soins et le contrôle. Leurs cibles, effets, coûts et
contraintes restent à concevoir.

Décision validée le 7 décembre 2026 : le dessin utilise le bouton gauche.
Le prototype distingue un clic court, dont le sort de base part au relâchement,
d’un maintien ou déplacement qui constitue un dessin. Le ciblage des autres
sorts et le protocole de fusion restent à préciser. Le retour visuel montre le
tracé et la reconnaissance ; les références de diagnostic ne définissent pas
le catalogue des sorts ni leurs effets.

Premier sort gestuel validé le 7 décembre 2026 : un cercle déclenche un sort de
feu qui blesse tous les monstres présents dans le cercle dessiné. Les dégâts des
sorts s’appliquent également au monolithe lorsqu’il est une cible de leur effet,
notamment lorsqu’il se trouve dans la zone du cercle. Le prototype
utilise provisoirement 20 dégâts de feu et un coût de mana nul ; ces valeurs ne
fixent pas l’équilibrage définitif. Le trait et la croix restent des diagnostics.

## Catalogue et fusions

Le nombre de sorts et de fusions est fini et défini à l’avance. La fusion de
plusieurs sorts crée un autre sort. Le joueur doit réaliser les gestes ou symboles
de chacun des sorts utilisés dans la fusion.

La découverte et la possibilité de fusionner sont distinctes : une fusion ne doit
pas être bloquée au seul motif qu’elle n’est pas encore inscrite au grimoire.
Tous les sorts restent fusionnables selon le catalogue prévu, y compris les sorts
issus de fusions. Cela ne fixe pas encore une recette pour chaque combinaison
possible ; la couverture exacte du catalogue reste à définir.

Décision validée le 7 décembre 2026 : la fusion est validée automatiquement
après un délai sans nouveau symbole. La durée de ce délai reste à choisir ; elle
est distincte de l’attente entre les traits d’un seul symbole. L’ordre des gestes,
le traitement d’une combinaison sans recette et la contribution d’un sort simple
à une fusion restent ouverts. La première recette reste à définir avant une
fusion jouable ; cette décision ne signifie pas que les fusions sont implémentées.
Le 8 décembre 2026, l’utilisateur demande de différer le contenu des sorts et
recettes, qu’il renseignera dans la documentation, et autorise le squelette de
la mécanique. Ce squelette paramétrable est testé indépendamment ; il ne rend
aucune recette jouable ni ne change les effets actuels.

## Grimoire et progression entre les parties

Le grimoire est consultable entre les parties. Les sorts et les fusions encore
inconnus n’y apparaissent pas ; une fois découverts, ils y sont inscrits.
Décision validée le 8 décembre 2026 : un sort est découvert dès qu’il devient
disponible pendant une partie. Le prototype rend les deux sorts actuels disponibles
au départ, donc les inscrit immédiatement ; les conditions des futures acquisitions
et récompenses restent à définir.

Il faut distinguer :

- la connaissance persistante d’un sort ou d’une recette dans le grimoire ;
- la disponibilité d’un sort pendant la partie en cours ;
- les achats et les bonus applicables à la prochaine partie.

Découvrir une recette ne décide donc pas, à lui seul, de la disponibilité de ses
composants au début d’une nouvelle partie. Les sorts de base doivent être gagnés
pendant la partie ; la portée exacte des achats de sorts reste à préciser.

## Fin de partie et boutique

Une boutique peut apparaître à la fin d’une partie. Elle propose des sorts
achetables avec le score obtenu, ainsi que des bonus pour la prochaine partie.
Cette étape accueille les décisions de préparation afin de préserver la simplicité
des actions pendant la défense.

La fréquence de la boutique, les offres, les prix, le calcul du score, son éventuel
report entre les parties et la durée de possession des sorts achetés ne sont pas
encore décidés.

## Sauvegarde

Une sauvegarde est nécessaire pour conserver la progression entre les sessions.
Son périmètre doit au minimum traiter les découvertes du grimoire et les droits
acquis pour la prochaine partie (achats et bonus), selon les règles qui seront
retenues. Le score doit être conservé si ces règles prévoient son report.

Décision validée le 8 décembre 2026 : conserver la progression entre les parties,
sans reprise d’une partie interrompue. Le grimoire est conservé ; la simulation
repart à zéro à la relance. La sauvegarde du prototype stocke les découvertes de
sorts et de recettes. Les achats/bonus seront ajoutés lorsque leurs règles et
leurs données existeront. Le format versionné doit éviter qu’une écriture
interrompue ou un fichier incompatible ne détruise la progression précédente.

## Points de conception à trancher

- Le mage est-il une présence fixe, une entité déplaçable ou seulement le rôle du joueur ?
- Quels gestes et modes de ciblage correspondent aux autres sorts, le dessin utilisant le bouton gauche ?
- Comment enchaîner et valider les composants d’une fusion, dont les sorts simples ?
- Quelles recettes existent, notamment pour les sorts déjà issus d’une fusion ?
- Comment gagner les sorts de base, et que donnent précisément les boss ?
- Quand les récompenses sont-elles choisies sans alourdir la défense ?
- Comment évoluent la difficulté et les boss au fil du temps ?
- Que vend la boutique, quand apparaît-elle et que reste-t-il après une partie ?
- Comment est calculé et dépensé le score, et est-il reporté ?
- Quelles données d’achats et de bonus ajouter à la progression, sans reprise de partie ?

Ces points relèvent des décisions de gameplay de l’utilisateur. Le présent travail
ajoute de la documentation et des tâches ; il ne modifie ni règles ni équilibrage.

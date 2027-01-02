# Vision de MageTerm

La vision du 6 décembre 2026 fixe la direction du jeu. Les décisions datées
précisent les règles validées. Les valeurs du prototype restent provisoires.
Les propositions attendent un arbitrage de l’utilisateur. Le [plan](TASKS.md)
suit séparément les réalisations et les écarts relevés en revue.

## Intention

MageTerm est un rogue-lite de défense d’un monolithe, sur un plateau carré vu
du dessus. Le joueur incarne un mage et utilise uniquement sa souris pour lancer
des sorts. Les ennemis apparaissent au loin et se dirigent vers le monolithe,
placé au centre de la carte.

Pendant une partie, l’attention du joueur doit rester sur le lancement des sorts
et la protection du monolithe. Les actions et les décisions annexes doivent
rester limitées. La réflexion sur les découvertes, les achats et la préparation
se concentre entre les parties.

## Une partie du prototype

1. **Accueil.** Le grimoire montre les découvertes chargées. Le consulter ne
   lance aucune vague et ne confère aucun sort. Retour ramène à l’écran d’origine.
2. **Jouer.** La première vague commence avec quatre monstres, un monolithe à
   100 PV et les [deux sorts actuels](SPELLS.md). Leur attribution les révèle.
3. **Défense.** Sélectionner une cible au clic ou tracer un cercle au risque de
   toucher le monolithe. Si celui-ci survit, la mort du dernier ennemi déclenche
   quatre secondes d’attente. La vague suivante ajoute un ennemi jusqu’à douze.
   Le monolithe conserve ses PV.
4. **Défaite.** Même si le dernier ennemi meurt en même temps que le monolithe,
   la partie s’arrête. Le bilan indique la vague et les survivants. Aucun sort
   ne part depuis cet écran. Le grimoire y reste accessible.
5. **Recommencer ou quitter.** Recommencer, même en pleine défense, recrée la
   scène de départ et conserve les découvertes. Après fermeture, seules les
   découvertes enregistrées reviennent à l’accueil. Voir la [sauvegarde](SAVE.md).

## Boucle de jeu visée

1. Entre les parties, consulter le grimoire et préparer la prochaine tentative.
2. Recevoir uniquement `basic` et `fire.circle` au départ (C08).
3. Défendre le monolithe à la souris contre des ennemis de plus en plus forts.
4. Recevoir automatiquement un sort prédéfini hors liste initiale après la
   première vague survécue, puis un autre par boss vaincu si le monolithe
   survit. Les [paliers C04](SPELLS.md#paliers) sont attribués une fois chacun
   par partie, sans menu ni cumul des doublons. Découvrir aussi des fusions.
5. En fin de partie, utiliser le score dans une boutique lorsqu’elle apparaît,
   pour acheter des sorts ou des bonus destinés à la prochaine partie.
6. Conserver la progression prévue par la sauvegarde, puis recommencer.

Les sorts attribués, les recettes et les offres restent à définir. La destruction du monolithe termine déjà la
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
Le prototype distingue un clic court, dont l’attaque de base part au relâchement,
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

### Interactions vérifiées lors de la revue du 25 décembre

Ces règles servent de critères de correction pour le Dev. Les scénarios et les
dimensions de test figurent dans la [revue](TASKS.md#revue).

- **T07.** L’origine de l’appui détermine l’action possible. Pour activer un bouton,
  l’appui et le relâchement doivent avoir lieu dans la même cellule, sans
  déplacement intermédiaire. Changer de cellule annule le clic, même en
  revenant au point de départ. Un tracé ne valide aucune commande.
  Un appui sur le fond ou dans une marge doit rester inactif jusqu’au relâchement,
  même si le pointeur rejoint ensuite une cible ou une commande. Le clic droit annule une saisie.
- **T08.** Chaque monstre doit avoir un centre affiché distinct, commun au
  rendu, au clic et au cercle, même au contact et après redimensionnement.
  La simulation conserve ses positions. Le tir vise le centre affiché au clic (T10).
  Un clic sur un monstre le sélectionne et le frappe seul. Un clic court sur
  le plateau vide réutilise la sélection. Le cercle ignore la sélection et
  inclut les centres sur son bord à la reconnaissance, une fois par cible.
- **T09.** Dès 32 × 3, chaque écran doit garder ses commandes entières et
  accessibles à la souris.
  L’arène demande au moins 64 × 22, parfois davantage selon les proportions.
  Revenir à une taille jouable doit préserver la partie.

## Catalogue et fusions

Les [fiches des sorts](SPELLS.md) distinguent les deux effets jouables des
pistes élémentaires et de leurs confirmations partielles. Le [catalogue](CATALOG.md)
décrit les données exécutées. Les [fiches de fusion](FUSIONS.md) séparent les
paramètres à décider du fonctionnement du squelette.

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
au départ, donc les inscrit immédiatement. Les récompenses C04 restent limitées aux tests.

Il faut distinguer :

- la connaissance persistante d’un sort ou d’une recette dans le grimoire ;
- la disponibilité d’un sort pendant la partie en cours ;
- les achats et les bonus applicables à la prochaine partie.

Découvrir une recette ne décide donc pas, à lui seul, de la disponibilité de ses
composants au début d’une nouvelle partie. La catégorie « sort de base » ne détermine
pas le moment de son acquisition. Les [règles C04/C08 validées](SPELLS.md#disponibilite)
sont testées avec des récompenses fictives. Seuls `basic` et `fire.circle` sont accordés
au départ. Tout autre sort doit être acquis à chaque partie, même si sa
découverte persiste. Il devient utilisable dès la saisie suivante sans lancement
automatique. Un clic ou geste indisponible conserve la sélection et ne produit
ni lancement, ni substitution, ni coût, ni dégâts, ni découverte.

## Fin de partie et boutique

Une boutique peut apparaître à la fin d’une partie. Elle propose des sorts
achetables avec le score obtenu, ainsi que des bonus pour la prochaine partie.
Cette étape accueille les décisions de préparation afin de préserver la simplicité
des actions pendant la défense.

La fréquence de la boutique, les offres, les prix, le calcul du score, son éventuel
report entre les parties et les modalités d’acquisition liées aux achats ne sont pas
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

## Arbitrages avant la reprise hors bugs

| Décision attendue de l’utilisateur | Travail concerné |
| --- | --- |
| C03. Quel sort prédéfinir pour chaque palier validé en C04 ? | Contenu des acquisitions G05 et des récompenses G04. |
| C01/C03. Le mage est-il un rôle, une présence fixe ou une entité mobile ? Quels gestes, cibles, coûts et interactions entre statuts retenir ? | T01–T03 et G01 pour les nouveaux sorts. |
| C02/C03. Comment saisir un composant simple ou déjà fusionné, différer son effet et résoudre une combinaison absente ou ambiguë ? Quelle première recette et quand inscrire sa découverte ? | G02 et son affichage, volontairement différés. |
| C05. Comment faire évoluer les ennemis, déclencher un boss et éventuellement finir autrement que par la défaite ? | G03 et G04 avec C04 pour les récompenses. |
| C06. Comment calculer, dépenser et reporter le score ? Quand ouvrir la boutique, à quels prix et pour quelle durée de bonus ? | T05, G06, P03 et extension de la sauvegarde aux droits retenus. |

Ces arbitrages ne conditionnent pas les corrections T07–T09 ni le test V04.

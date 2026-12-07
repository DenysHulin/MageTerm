# Tâches de réalisation

Référence : [vision du jeu](VISION.md). Les cases cochées correspondent au travail
réalisé et vérifié dans le prototype. Les cases ouvertes restent à traiter, même
lorsqu’une partie du besoin est déjà couverte. Les tâches ne valent pas autorisation
de modifier le gameplay : ses décisions et son équilibrage restent du ressort de
l’utilisateur.

## Socle existant

Le README décrit une arène, un monolithe, des vagues, un sort au clic et une fin
de partie à la destruction du monolithe. Un helper de reconnaissance de symboles
est relié à la souris gauche dans `src/input/`, avec tracé et retour visuel.
Les exemples `trait` et `croix` servent au diagnostic sans effet de combat. Ces éléments pourront être réutilisés ; ils ne couvrent
pas encore toute la vision. Cette liste n’est pas un audit exhaustif du code.

## 1. Décisions de conception

- [ ] **C01 — Définir les commandes et le ciblage.** Choisir les boutons, le rôle
  du mage sur le plateau, le ciblage, l’annulation et la distinction clic/dessin.
  Validation : chaque action de jeu possède une commande souris sans ambiguïté.
  Avancement : bouton gauche validé ; clic court au relâchement pour le sort de
  base, maintien/déplacement pour le dessin, clic droit/Échap pour annuler.
  Le rôle du mage et le ciblage des futurs sorts restent à décider.
- [ ] **C02 — Définir le protocole de fusion.** Fixer l’ordre éventuel, les délais,
  la validation, les erreurs, les combinaisons sans recette et la contribution
  des sorts simples ou déjà fusionnés.
  Validation : exemples écrits d’un sort simple, d’un sort gestuel, d’une fusion,
  d’une fusion de sort déjà fusionné et d’une tentative invalide.
  Décision validée : validation automatique après un délai sans nouveau symbole.
  La durée, les premières recettes et les autres règles restent à préciser.
- [ ] **C03 — Définir le catalogue fini.** Lister sorts de base, effets, gestes et
  recettes ; couvrir dégâts, protection, blocage, soins et contrôle.
  Validation : chaque sort est identifiable et sa place dans les fusions est définie.
- [ ] **C04 — Définir les acquisitions et récompenses.** Préciser les sorts gagnés
  en partie, les récompenses des boss, les découvertes et les moments de choix.
  Validation : une découverte persistante est distinguée d’un sort disponible en partie.
- [ ] **C05 — Définir la difficulté et les boss.** Choisir le rythme temporel,
  les augmentations de vie, les attaques à distance et les trajectoires.
  Validation : progression et conditions d’apparition des boss documentées.
- [ ] **C06 — Définir l’économie de fin de partie.** Fixer calcul et report du
  score, apparition de la boutique, achats, prix et durée des bonus/sorts achetés.
  Validation : exemple complet de fin de partie puis de préparation de la suivante.
- [ ] **C07 — Définir le périmètre de sauvegarde.** Lister les données persistantes,
  les données temporaires et décider de la reprise d’une partie interrompue.
  Validation : comportement attendu après fermeture et relance documenté.

## 2. Infrastructure et rendu

- [ ] **T01 — Formaliser les données de sorts et de recettes** après C02/C03.
  Prévoir des identifiants stables, des références contrôlées et une séparation
  entre catalogue, découvertes et disponibilité en partie.
  Validation : détecter identifiants dupliqués et références manquantes ; ne pas
  empêcher une recette impliquant un sort issu d’une fusion.
  Avancement : structures, identifiants, contrôles et séparation des états
  implémentés ; les exemples du prototype passent par ce catalogue. Le contenu
  complet et le protocole de correspondance des recettes attendent C02/C03.
- [ ] **T02 — Relier les entrées souris à la reconnaissance** après C01/C02.
  Réutiliser le helper existant, gérer les dessins à plusieurs traits, les délais,
  l’annulation et la perte de focus.
  Validation : clic et dessin produisent chacun l’action prévue, sans double lancement.
  Avancement : capture et reconnaissance reliées, traits multiples, délais,
  annulation et focus traités. Le branchement aux sorts/fusions reste ouvert
  avec C02/C03. Le cercle de feu est maintenant relié à son effet de zone ;
  seuls le trait et la croix restent des diagnostics sans effet de combat.
- [ ] **T03 — Afficher le retour de lancement** après T02.
  Montrer le tracé, la reconnaissance, la composition d’une fusion et son résultat.
  Validation : réussite, échec et annulation sont compréhensibles à la souris.
  Avancement : tracé et retours reconnu/non reconnu/annulé disponibles.
  Le cercle de feu affiche sa zone et son nombre de cibles touchées.
  La composition et le résultat des fusions attendent encore C02/C03.
- [x] **T04 — Assurer la lisibilité du plateau carré vu du dessus.** Vérifier les
  proportions des cellules, le monolithe central, les apparitions lointaines et
  les redimensionnements du terminal.
  Validation : la projection et le ciblage restent cohérents sans changer la simulation.
- [ ] **T05 — Préparer les écrans entre parties** après C04/C06.
  Prévoir bilan, grimoire, boutique lorsqu’elle apparaît et départ de la prochaine partie.
  Validation : navigation réalisable à la souris ; les décisions de préparation
  sont accessibles entre les parties.
  Avancement : bilan de défaite, vague atteinte, ennemis encore vivants et boutons
  Recommencer/Quitter disponibles à la souris, aussi pendant la partie.
  Grimoire, boutique et choix de préparation attendent toujours C04/C06.
- [ ] **T06 — Implémenter le stockage de progression** après C07/T01.
  Prévoir format versionné, emplacement documenté, écriture atomique et récupération
  d’erreurs ; conserver les découvertes et les achats/bonus selon les règles retenues.
  Validation : aller-retour de sauvegarde, fichier absent, fichier invalide et
  version incompatible traités sans écrasement silencieux de la progression.

## 3. Gameplay à réaliser par l’utilisateur

Ces tâches attendent les décisions de la section 1. Aucun chiffre d’équilibrage
ni nouveau comportement de combat n’est fixé par cette liste.

- [ ] **G01 — Réaliser les familles de sorts** après C03/T01.
  Validation : dégâts, protection, blocage, soins et contrôle ont leurs effets prévus.
  Avancement : premier sort gestuel de dégâts réalisé, le cercle de feu demandé
  par l’utilisateur. Les autres familles restent à concevoir et réaliser.
- [ ] **G02 — Réaliser les fusions** après C02/C03/T01/T02/G01.
  Validation : les gestes de tous les composants sont requis ; une recette peut
  être exécutée avant sa découverte ; les sorts fusionnés peuvent à leur tour
  participer aux recettes prévues.
- [ ] **G03 — Réaliser la progression temporelle des ennemis** après C05.
  Validation : vie, attaques à distance et déplacements moins linéaires suivent
  la progression définie, avec des ennemis qui menacent le monolithe.
- [ ] **G04 — Réaliser les boss et leurs récompenses** après C04/C05.
  Validation : éliminer un boss donne la récompense prévue, une seule fois.
- [ ] **G05 — Réaliser l’acquisition des sorts en partie** après C04/G01.
  Validation : les sorts de base sont gagnés selon les règles décidées et les
  interruptions de la défense restent limitées.
- [ ] **G06 — Réaliser score, boutique et bonus** après C06/T05.
  Validation : le score finance les achats autorisés ; leurs effets et leur durée
  correspondent aux règles ; un achat n’est pas appliqué deux fois.

## 4. Grimoire et continuité entre parties

- [ ] **P01 — Enregistrer les découvertes** après T01/T06/G02/G04/G05.
  Validation : une nouvelle découverte est inscrite une fois et conservée après relance.
- [ ] **P02 — Réaliser le grimoire entre parties** après T05/P01.
  Validation : seuls les sorts et fusions découverts apparaissent ; leurs gestes
  et les informations de recette prévues sont consultables à la souris.
- [ ] **P03 — Préparer correctement chaque nouvelle partie** après T06/G06/P01.
  Validation : conserver les connaissances, attribuer les achats/bonus et remettre
  à zéro les données temporaires selon C04/C06/C07 ; la connaissance d’une recette
  n’accorde pas automatiquement ses composants.

## 5. Validation d’ensemble

- [ ] **V01 — Jouer un parcours complet.** Défendre le monolithe, gagner des sorts,
  réaliser une fusion inconnue, éliminer un boss, terminer la partie, consulter le
  grimoire, acheter lorsqu’une boutique apparaît, relancer le jeu puis une partie.
  Validation : la progression et les acquisitions attendues sont conservées et
  toutes les actions de jeu sont réalisables à la souris.
- [ ] **V02 — Vérifier l’attention demandée pendant la défense.** Observer une partie
  et relever les interruptions, menus et décisions annexes.
  Validation : ajustements approuvés par l’utilisateur pour maintenir le lancement
  de sorts et la protection du monolithe au centre de l’activité.
- [x] **V03 — Actualiser la documentation du prototype.** Décrire uniquement les
  commandes et fonctionnalités effectivement disponibles, puis mettre à jour
  les cases de ce plan à mesure des réalisations validées.


## Avancement du 7 décembre 2026

- **T04 réalisée.** `Terminal::ArenaViewport` ajuste un plateau carré aux
  proportions physiques des cellules, avec mesure du terminal ou rapport
  configurable (`MAGETERM_CELL_ASPECT`). Le monolithe reste au centre ; les
  marges n’acceptent pas les sorts. Les sprites passent en mode compact lorsque
  nécessaire et les monstres au contact gardent un emplacement visible et
  cliquable. La projection et le ciblage partagent les mêmes coordonnées ; les
  entités, leurs PV et les vagues ne sont pas modifiés par un redimensionnement.
- **V03 actualisée pour le prototype courant.** Le README décrit les commandes,
  les vagues et la projection effectivement disponibles. Cette documentation et
  les cases du plan devront être actualisées à chaque nouveau lot réalisé.
- **Validation :** compilation Debug et 40 tests réussis, dont 8 tests dédiés
  dans `tests/ViewportTest.cpp`. Ils couvrent les terminaux larges et hauts, les
  rapports de cellules 1, 2 et 2,4, le redimensionnement, les clics maintenus,
  les marges, les cibles proches et les monstres au contact du monolithe.
  Un test en pseudo-terminal valide quatre cibles, le passage à la vague 2,
  le redémarrage, un changement de 80 × 24 vers 120 × 40, puis un clic sur une
  cible après ce changement et une sortie normale.

### Lot suivant : saisie au bouton gauche

- **C01 partiellement réalisée :** le choix du bouton gauche est validé par
  l’utilisateur. Le sort de base attend le relâchement du clic court ; un
  déplacement ou maintien démarre un dessin, sans dégâts du sort de base.
- **T02/T03 partiellement réalisées :** capture multi-traits, attente de 500 ms,
  correction des proportions des cellules, affichage du tracé et du résultat,
  annulation par clic droit/Échap, sortie du plateau, redimensionnement et focus.
  Les exemples `trait` et `croix` n’attribuent aucun nouveau comportement de combat.
  FTXUI 5 assimilant le signal de perte de focus à F3, cette séquence annule aussi
  la saisie sans bloquer les entrées suivantes.
- **Validation :** compilation Debug et **54 tests réussis**, dont 14 nouveaux
  tests sur la distinction clic/dessin et son intégration. Un parcours en
  pseudo-terminal valide le clic court, le trait, la croix à deux traits sans
  dégâts supplémentaires, l’annulation par perte de focus et Échap, puis la sortie.

C01–C04 et C07 restent ouverts dans leur périmètre complet. Le protocole de
fusion, le catalogue, les cibles des futurs sorts et la sauvegarde restent à
concevoir. T01/T05/T06 et les tâches de gameplay/progression attendent les choix
indiqués dans leurs dépendances. Les cases T02/T03 restent ouvertes pour le
branchement des actions de sorts et la composition des fusions.


### Lot suivant : catalogue et cercle de feu

- **Décision C03 partielle :** le cercle déclenche un sort de feu qui touche tous
  les monstres dans sa zone. La valeur de prototype est de 20 dégâts de feu par
  cible, avec coût de mana nul, réglable dans `prototypeCatalog()`.
- **T01, socle réalisé :** définitions de symboles, sorts et recettes avec
  identifiants stables, vérification des doublons/références/géométries/effets et
  états distincts pour les découvertes et la disponibilité en partie. Les types
  acceptent un sort fusionné comme composant d’une autre recette, sans exiger la
  découverte de cette recette. Voir [le format du catalogue](CATALOG.md).
- **T02/T03 et G01 avancent :** un cercle reconnu en un ou plusieurs traits
  applique effectivement les dégâts à tous les monstres dont le centre affiché
  est dans la zone résolue. Les résistances, les morts et le changement de vague
  sont traités. La sélection ne limite pas la zone et le monolithe est aussi
  touché lorsqu’il se trouve dedans.
  Le contour rouge et le nombre de cibles donnent le retour de lancement.
- **Validation :** compilation Debug et **74 tests réussis**. Les nouveaux tests
  couvrent le catalogue, les états indépendants, les cibles multiples/hors zone,
  les résistances au feu, la déduplication, l’annulation, les cercles multi-traits
  et la fin de vague. Un parcours en pseudo-terminal vérifie un cercle qui touche
  4 ennemis, ses 20 dégâts par cible, puis trois cercles qui déclenchent la vague 2.

Les cases T01/T02/T03/G01 restent ouvertes pour leur périmètre complet :
contenu du catalogue, autres familles de sorts et composition de fusions.
Aucune règle de fusion, d’acquisition, de récompense ou de sauvegarde n’est
introduite par ce lot. Les types de données de grimoire ne sont pas une sauvegarde.


### Dégâts des sorts sur le monolithe

Règle demandée par l’utilisateur : le monolithe reçoit les dégâts des sorts
lorsqu’il est dans leur zone d’effet. Le cercle de feu utilise son centre affiché,
avec le même critère de bord inclus que les monstres. Le monolithe passe par la
même interface `Destructible` : résistances typées et une seule touche par sort.
Sa destruction par un sort termine la partie et annule le compte à rebours des
vagues, même si le sort tue aussi les derniers ennemis.

Validation : **78 tests réussis**, incluant les résistances du monolithe, les
cibles dupliquées, le bord du cercle et la destruction simultanée. Un parcours en
pseudo-terminal vérifie cinq cercles qui font passer ses PV de 100 à 0, puis la
fin de partie et la sortie normale.


### Bilan et commandes souris — T05 partielle

Le bilan de défaite affiche la vague atteinte et le nombre d’ennemis encore en
vie. Les boutons Recommencer/Quitter sont disponibles en bas de l’écran, pendant
la partie et à sa fin. Les clics sont validés au relâchement sur le même bouton.
Un déplacement entre boutons, un tracé glissé sur un bouton, un changement de
fenêtre, une perte de focus ou un appui encore maintenu lors de la défaite ne
peuvent pas provoquer une activation involontaire. Les boutons restent utilisables
sur une fenêtre de 32 × 3 ou plus, même si l’arène ne tient pas dedans.

Recommencer revient à la vague 1 avec 100 PV, réinitialise la sélection et efface
les gestes en attente. Quitter ferme la boucle FTXUI normalement. Il n’y a pas
encore de boutique, de grimoire ou de récompense dans ce bilan ; ces éléments
restent liés aux décisions C04/C06.

Validation : **88 tests réussis**, dont 10 nouveaux tests de menu. Un parcours en
pseudo-terminal va jusqu’à la défaite avec les cercles de feu, vérifie le bilan,
clique sur Recommencer et vérifie le retour à 100 PV/vague 1, puis clique sur
Quitter et vérifie la sortie normale, sans raccourci clavier.

**C02 avance :** l’utilisateur a choisi la validation automatique d’une fusion
après un délai sans nouveau symbole. Le choix est enregistré dans la vision.
La durée, les recettes et les autres règles n’étant pas définies, le protocole de
fusion reste ouvert et aucun enchaînement de sorts n’est encore exécuté comme fusion.

## Ordre conseillé

Commencer par C01–C04 et C07, puis le catalogue de données, l’entrée gestuelle et
une première fusion jouable. Construire ensuite sauvegarde et grimoire pour
valider la continuité entre les parties. Les décisions C05/C06 ouvrent les tâches
sur la difficulté, les boss et la boutique. Terminer par le parcours complet V01
et la vérification de la charge de décisions V02. Cet ordre ne fixe pas le contenu
du gameplay et peut être adapté par l’utilisateur.

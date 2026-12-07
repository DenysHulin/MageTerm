# Tâches de réalisation

Référence : [vision du jeu](VISION.md). Toutes les cases ci-dessous correspondent
à du travail restant, y compris lorsqu’un prototype couvre déjà une partie du besoin.
Les tâches ne valent pas autorisation de modifier le gameplay : ses décisions et
son équilibrage restent du ressort de l’utilisateur.

## Socle existant

Le README décrit une arène, un monolithe, des vagues, un sort au clic et une fin
de partie à la destruction du monolithe. Un helper de reconnaissance de symboles
existe dans `src/input/`. Ces éléments pourront être réutilisés ; ils ne couvrent
pas encore toute la vision. Cette liste n’est pas un audit exhaustif du code.

## 1. Décisions de conception

- [ ] **C01 — Définir les commandes et le ciblage.** Choisir les boutons, le rôle
  du mage sur le plateau, le ciblage, l’annulation et la distinction clic/dessin.
  Validation : chaque action de jeu possède une commande souris sans ambiguïté.
- [ ] **C02 — Définir le protocole de fusion.** Fixer l’ordre éventuel, les délais,
  la validation, les erreurs, les combinaisons sans recette et la contribution
  des sorts simples ou déjà fusionnés.
  Validation : exemples écrits d’un sort simple, d’un sort gestuel, d’une fusion,
  d’une fusion de sort déjà fusionné et d’une tentative invalide.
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
- [ ] **T02 — Relier les entrées souris à la reconnaissance** après C01/C02.
  Réutiliser le helper existant, gérer les dessins à plusieurs traits, les délais,
  l’annulation et la perte de focus.
  Validation : clic et dessin produisent chacun l’action prévue, sans double lancement.
- [ ] **T03 — Afficher le retour de lancement** après T02.
  Montrer le tracé, la reconnaissance, la composition d’une fusion et son résultat.
  Validation : réussite, échec et annulation sont compréhensibles à la souris.
- [ ] **T04 — Assurer la lisibilité du plateau carré vu du dessus.** Vérifier les
  proportions des cellules, le monolithe central, les apparitions lointaines et
  les redimensionnements du terminal.
  Validation : la projection et le ciblage restent cohérents sans changer la simulation.
- [ ] **T05 — Préparer les écrans entre parties** après C04/C06.
  Prévoir bilan, grimoire, boutique lorsqu’elle apparaît et départ de la prochaine partie.
  Validation : navigation réalisable à la souris ; les décisions de préparation
  sont accessibles entre les parties.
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
- [ ] **V03 — Actualiser la documentation du prototype.** Décrire uniquement les
  commandes et fonctionnalités effectivement disponibles, puis mettre à jour
  les cases de ce plan à mesure des réalisations validées.

## Ordre conseillé

Commencer par C01–C04 et C07, puis le catalogue de données, l’entrée gestuelle et
une première fusion jouable. Construire ensuite sauvegarde et grimoire pour
valider la continuité entre les parties. Les décisions C05/C06 ouvrent les tâches
sur la difficulté, les boss et la boutique. Terminer par le parcours complet V01
et la vérification de la charge de décisions V02. Cet ordre ne fixe pas le contenu
du gameplay et peut être adapté par l’utilisateur.

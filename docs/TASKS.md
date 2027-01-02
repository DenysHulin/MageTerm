# Tâches de réalisation

Référence : [vision du jeu](VISION.md). Les cases cochées indiquent une décision
validée pour les tâches C ou un travail vérifié pour les autres tâches. Les cases ouvertes restent à traiter, même
lorsqu’une partie du besoin est déjà couverte. Les tâches ne valent pas autorisation
de modifier le gameplay : ses décisions et son équilibrage restent du ressort de
l’utilisateur.

## Socle existant

Le [README](../README.md) décrit une arène, un monolithe, des vagues, un sort au clic et une fin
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
  Demande du 8 décembre : l’utilisateur remplira les fiches de sorts/recettes ;
  préparer seulement le squelette paramétrable, sans recette de jeu ajoutée.
- [ ] **C03 — Définir le catalogue fini.** Lister sorts de base, effets, gestes et
  recettes ; couvrir dégâts, protection, blocage, soins et contrôle.
  Validation : chaque sort est identifiable et sa place dans les fusions est définie.
- [x] **C04 — Sources et moments des récompenses validés.** Un sort prédéfini
  hors liste initiale après la première vague survécue, puis un autre par boss
  vaincu si le monolithe survit. Attribution automatique une fois par palier et
  par partie, sans menu ni cumul des doublons. Seule la découverte persiste.
  Voir les [critères de test](SPELLS.md#paliers). Les sorts restent à choisir en C03 et les boss à définir en C05.
- [ ] **C05 — Définir la difficulté et les boss.** Choisir le rythme temporel,
  les augmentations de vie, les attaques à distance et les trajectoires.
  Validation : progression et conditions d’apparition des boss documentées.
- [ ] **C06 — Définir l’économie de fin de partie.** Fixer calcul et report du
  score, apparition de la boutique, achats, prix et durée des bonus et modalités d’acquisition.
  Validation : exemple complet de fin de partie puis de préparation de la suivante.
- [x] **C07 — Définir le périmètre de sauvegarde.** Lister les données persistantes,
  les données temporaires et décider de la reprise d’une partie interrompue.
  Validation : comportement attendu après fermeture et relance documenté.
  Décisions du 8 décembre : progression entre parties, sans reprise de simulation ;
  découverte des sorts dès leur disponibilité. Le périmètre actuel est le grimoire.
  Les données d’achats/bonus attendent l’existence de ces fonctionnalités.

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
  Le squelette `FusionSequence` fournit les composants en attente et les états
  de résolution pour le futur branchement de cet affichage.
- [x] **T04 — Assurer la lisibilité du plateau carré vu du dessus.** Vérifier les
  proportions des cellules, le monolithe central, les apparitions lointaines et
  les redimensionnements du terminal.
  T08 complète T04 pour les superpositions au contact.
  Validation : la projection et le ciblage restent cohérents sans changer la simulation.
- [ ] **T05 — Préparer les écrans entre parties** après C04/C06.
  Prévoir bilan, grimoire, boutique lorsqu’elle apparaît et départ de la prochaine partie.
  Validation : navigation réalisable à la souris ; les décisions de préparation
  sont accessibles entre les parties.
  Avancement : bilan de défaite, vague atteinte, ennemis encore vivants et boutons
  Recommencer/Quitter disponibles à la souris, aussi pendant la partie.
  Accueil Jouer/Grimoire/Quitter avant la partie et grimoire accessible depuis
  l’accueil ou le bilan. La simulation attend Jouer. Boutique et choix de
  préparation attendent toujours C06.
- [x] **T06 — Implémenter le stockage de progression** après C07/T01.
  Prévoir format versionné, emplacement documenté, écriture atomique et récupération
  d’erreurs ; conserver les découvertes et les achats/bonus selon les règles retenues.
  Validation : aller-retour de sauvegarde, fichier absent, fichier invalide et
  version incompatible traités sans écrasement silencieux de la progression.
  Réalisé pour le grimoire du prototype : format versionné, écriture atomique,
  verrou et protection contre les conflits. Voir [SAVE.md](SAVE.md).
  Les champs des achats/bonus seront ajoutés lorsque C06/G06 seront réalisés.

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
  Squelette réalisé : séquence, délai d’inactivité, ordre paramétrable, quantités,
  ambiguïtés et résultats réutilisables. Non branché au combat à la demande de
  l’utilisateur ; les recettes et effets restent à remplir dans la documentation.
- [ ] **G03 — Réaliser la progression temporelle des ennemis** après C05.
  Validation : vie, attaques à distance et déplacements moins linéaires suivent
  la progression définie, avec des ennemis qui menacent le monolithe.
- [ ] **G04 — Réaliser les boss et leurs récompenses** après C04/C05.
  Validation : tester deux boss distincts, un signal de mort répété et la
  destruction simultanée du monolithe qui interdit la récompense.
  Avancement : `Progression::onBossDefeated` traite une récompense configurée
  par rencontre et par partie. Les tests simulent les signaux de mort.
  Revue validée sur `83e54e5..79978e7` pour G04 (partiel) et T07/T08.
  Le Reviewer confirme 171/171 tests Debug, 67 tests ciblés,
  `terminal_smoke.py` et `git diff --check` sans erreur.
  V06 attend toujours le retour humain.
  T13 et G04 vérifiés sur 1 × 2 s, 2 × 1 s et 20 × 0,1 s. Une rencontre
  enregistrée garde le gain de +1 s malgré la défaite à +2 s, même traité
  tardivement. Morts simultanées sans gain. Sort fictif disponible une fois,
  découverte seule persistante. Les signaux non enregistrés restent synchrones.
  Restent les boss et leurs événements en combat (C05), puis les sorts réels (C03).
- [ ] **G05 — Réaliser l’acquisition des sorts en partie** selon C04/C08, avec G01 pour les nouveaux sorts.
  Validation : tester la première vague survécue, la défaite simultanée,
  les vagues ordinaires suivantes et les doublons. Aucun menu ni lancement
  automatique. Vérifier la disponibilité dès la saisie suivante.
  Le Reviewer a levé les deux réserves sur `3c91347` après vérification
  de `92dee62` et du bloc Prototype de `bacda16`. Le README et SPELLS.md
  décrivaient alors le gain et le geste encore diagnostique.
  Sur `dae069d`, seul le découpage en 200 pas laissait environ 45 ns.
  Avec la tolérance de la simulation, le ralentissement reste actif à
  1,999999 s et expire à 2 s en 1, 20 ou 200 pas. La revue indépendante
  confirme 78/78 tests ciblés, 175/175 tests Debug, `terminal_smoke.py`
  et `git diff --check` sans erreur.
  Le jeu accorde `water.triangle` après la première vague survécue.
  Seule la découverte persiste. Rechargement, réacquisition, ralentissement
  de marche de 30 % pendant 2 s, renouvellement sans cumul, expiration
  en cours de pas et cadence des attaques vérifiés.
  Soutien Eau relié au combat. Le triangle en un trait
  admet un écart initial-final de 10 % du plus grand côté au maximum.
  Le lancement gratuit cible une fois les centres simulés, sans arrondi,
  côtés et sommets inclus. Les sorties conservent le ralentissement et
  les entrées tardives attendent une relance. Vérifié à 0 et 12 mana,
  avec fermeture à 10 et refus à 10,1 pour un côté de 100.
  **Réserve sur le triangle plat levée.** En isolation avec le catalogue
  complet, le Reviewer confirme que (0,0) → (100,0) → (50,20) → (0,0)
  passe de trait sur `116e1b7` et `3191c03` à triangle sur `a27f621` et
  `980101c`. Dans `SymbolInputHelper.cpp` (147–156), un triangle valide
  prime sur un trait ambigu sans coordonnées spéciales.
  **Contre-revue G05 conforme.** MageReviewer ne confirme aucun défaut
  fonctionnel sur `4a1338a..06e1f00` et la fiche `cc4cc40`. La fiche,
  le README et ce suivi distinguent règles, réglages et couverture.
  Sur `4a1338a`, le retour bruité (0,0) → (100,0) → (50,1) → (1,0)
  donnait un triangle. Après arbitrage, `TriangleArea.cpp` (42–61)
  impose `10 × |cross| ≥ L²`, soit une hauteur minimale de 10 % du plus
  grand côté L, borne incluse. Ce seuil, la fermeture maximale de 10 %
  et la tolérance latérale de 8 % sont indépendants. MageReviewer a
  vérifié chaque limite à la borne et juste au-delà.
  Avec le catalogue complet, 1 % et 9 % donnent des traits, 10 %, 16 %
  et 20 % des triangles. Le trait simple, le retour colinéaire, la croix
  et le cercle Feu restent reconnus. Le clic simple ne produit aucun symbole.
  **Couverture permanente en combat conforme, sans réserve bloquante.**
  MageReviewer a examiné en lecture seule `ca389ce..f68b29e` et le
  complément `c51fc1e`. Le suivi (`TASKS.md`, 173–191 à cette révision)
  concorde avec `SPELLS.md` (154–162). Dans `WaveTest.cpp` (330–383),
  huit parties avec le catalogue complet testent chaque geste avant et
  après acquisition d’Eau. La cible se trouve sur la base à 1 % et dans
  la zone aux autres hauteurs. Le retour bruité à 1 % et le tracé fermé
  à 9 % restent des traits sans ralentissement. À 10 % inclus et à 20 %,
  le triangle affiche « Sort indisponible. » avant acquisition, sans
  substitution, changement de sélection, découverte, dépense de mana
  ni dégâts. Après acquisition, il ralentit la cible.
  Les lignes 497–519 vérifient la reconnaissance des cinq hauteurs et
  le tracé exact (0,0) → (100,0) → (50,20) → (0,0). Seul le cas à 16 %
  reste à couvrir en combat dans la suite permanente.
  `f68b29e` ne modifie que `WaveTest.cpp` et `TASKS.md`. Le code de jeu,
  les seuils, les travaux tiers et le patch ignoré sont préservés.
  En isolation, MageReviewer confirme 8/8 tests ciblés, 179/179 en Debug,
  `terminal_smoke.py` et deux `git diff --check` réussis. Aucun test
  supplémentaire pour le complément de fiche.
  La contre-revue précédente avait confirmé que deux tests de
  régression Eau échouaient avec l’ancien `TriangleArea`.
  Reste à évaluer en jeu le maintien du ralentissement par relances
  gratuites. V06 attend le retour humain. Autres récompenses selon G04.
  **Branche publiée.** Le propriétaire a autorisé la publication de
  `feat/spell-progression` le 27 décembre 2026. La branche est poussée
  sur `origin` à `0ef9c0d`, avec ce seul ajout de suivi, sans fusion
  avec `main` ni demande de fusion. Les modifications de documentation
  encore non commises localement n’en font pas partie.
  **Dégâts et gel du triangle Eau (choix du propriétaire du 27 décembre).**
  Le triangle inflige 10 dégâts d’eau avant résistances à chaque cible qui
  n’est pas encore gelée, puis la gèle : marche à 50 % pendant 2 s, sans
  conduction ni effet sur le feu, sans changement de cadence d’attaque. Une
  relance renouvelle les 2 s sans cumul ni nouveaux dégâts tant que le gel
  est actif. Le monolithe n’est pas touché et le sort reste gratuit.
  `WaveTest.cpp` vérifie la première touche, la relance, l’expiration, la
  résistance à l’eau et la fin de vague par l’eau ; `terminal_smoke.py`
  attend le nouveau message. 181/181 tests Debug, `terminal_smoke.py` et
  `git diff --check` réussis.
  **Revue du 27 décembre : approuvée avec une suggestion.** Sur
  `5c9596d..4642428` et la fiche `d61c085`, MageReviewer ne relève aucun
  défaut bloquant ni majeur et relance 181/181 tests CTest et le smoke test
  terminal. La suggestion est appliquée : le README et ce suivi précisent
  désormais « 10 dégâts d’eau avant résistances ». Restent le risque de gel
  permanent par relances gratuites et le cas à 16 % couvert en reconnaissance
  seulement.
  **Publication du 27 décembre.** Le propriétaire a autorisé la publication
  des trois commits `4642428`, `d61c085` et `874dd1a` : la branche est
  poussée sur `origin`, sans fusion avec `main`. Ce suivi est publié avec
  eux.
- [ ] **G06 — Réaliser score, boutique et bonus** après C06/T05.
  Validation : le score finance les achats autorisés ; leurs effets et leur durée
  correspondent aux règles ; un achat n’est pas appliqué deux fois.

## 4. Grimoire et continuité entre parties

- [x] **P01 — Enregistrer les découvertes** pour le prototype, puis relier G02/G04/G05.
  Validation : une nouvelle découverte est inscrite une fois et conservée après relance.
  Réalisé pour les sorts disponibles et l’API de recettes : inscription idempotente
  et persistante. Les récompenses configurées utilisent cette API. Les fusions restent à relier.
- [x] **P02 — Réaliser le grimoire entre parties** sur les écrans disponibles de T05 avec P01.
  Validation : seuls les sorts et fusions découverts apparaissent ; leurs gestes
  et les informations de recette prévues sont consultables à la souris.
  Réalisé : pages des seules entrées connues, prévisualisation des gestes,
  navigation Précédent/Suivant/Retour. Les longues recettes connues sont paginées.
  Le catalogue du prototype ne contient encore aucune fusion jouable.
- [ ] **P03 — Préparer correctement chaque nouvelle partie** selon C04/C08, avec T06/P01 et G06 pour les achats.
  Validation : réinitialiser les paliers et vérifier la réacquisition des sorts
  connus après Recommencer et après relance. Conserver les connaissances et remettre
  à zéro les données temporaires selon C04/C06/C07 ; la connaissance d’une recette
  n’accorde pas automatiquement ses composants. Vérifier les achats et bonus
  selon les règles qui seront retenues en C06.
  Avancement : aucun sort à l’accueil. Jouer et Recommencer réinitialisent
  les paliers et n’accordent que `basic` et `fire.circle`. Après redémarrage
  ou relance, le sort fictif reste connu et doit être regagné. Les achats
  et bonus restent à définir et à appliquer (C06/G06).

## 5. Validation d’ensemble

- [ ] **V01 — Jouer un parcours complet.** Défendre le monolithe, gagner des sorts,
  réaliser une fusion inconnue, éliminer un boss, terminer la partie, consulter le
  grimoire, acheter lorsqu’une boutique apparaît, relancer le jeu puis une partie.
  Validation : les découvertes persistent, les paliers sont réinitialisés et
  toutes les actions de jeu sont réalisables à la souris.
- [ ] **V02 — Vérifier l’attention demandée pendant la défense.** Observer une partie
  et relever les interruptions, menus et décisions annexes.
  Validation : ajustements approuvés par l’utilisateur pour maintenir le lancement
  de sorts et la protection du monolithe au centre de l’activité.
- [x] **V03 — Actualiser la documentation du prototype.** Décrire uniquement les
  commandes et fonctionnalités effectivement disponibles, puis mettre à jour
  les cases de ce plan à mesure des réalisations validées.
  Voir T07–T09 et V05 pour la revue des commandes décrites dans le README.


<a id="revue"></a>
## 6. Suivi de la revue du 25 décembre 2026

**Suivi de la branche locale `feat/spell-progression`.**
Les [interactions](VISION.md), la [sauvegarde](SAVE.md), la
[disponibilité C08](SPELLS.md#disponibilite) et les [paliers C04](SPELLS.md#paliers)
intègrent les décisions de conception et les critères de revue.

- **`d0a4afa` et `2d9277f` — T11 puis T10 corrigées localement.**
  Régressions reproduites avant correction dans [ProgressionTest](../tests/ProgressionTest.cpp)
  et [ViewportTest](../tests/ViewportTest.cpp). Compilation Debug, 142 tests et
  trois lancements en pseudo-terminal à 80 × 24 réussis. Le Reviewer a validé T10 et T11.
- **Complément T10 après revue de `c7d00b7`.** Deux tests vérifient que le trait
  visible disparaît dès la trame suivante, sans avancer le temps de jeu, après
  passage de 80 × 24 à 96 × 24 ou changement du rapport de 2 à 2,01 à dimensions
  d’arène constantes. Les deux échouent sans effacement du trait. Compilation
  Debug réussie, 14 tests Viewport et 144 tests au total réussis.
- **`9157d4c` — T07, T08, T09 et V04 réalisées et prêtes à relire localement.**
  Compilation Debug réussie, 135 tests réussis et scénario en
  [pseudo-terminal](../tests/terminal_smoke.py) réussi. Les cas de
  [navigation](../tests/MenuTest.cpp), de [ciblage](../tests/ViewportTest.cpp)
  et de [zone de feu](../tests/FireCircleTest.cpp) sont détaillés ci-dessous.
- **`eff9570` — G05, P03 et G04 partielles, à relire localement.**
  Compilation Debug réussie, 140 tests réussis et même scénario en
  pseudo-terminal réussi. Les cinq tests `SpellInput` de
  [FireCircleTest.cpp](../tests/FireCircleTest.cpp) vérifient les refus,
  la réacquisition, les doublons, le dernier clic et la défaite simultanée.
  Voir [GameView](../src/terminal/GameView.cpp) et
  [Progression](../src/core/progression/Progression.cpp) pour le partage
  entre saisie et attribution. Les récompenses fictives restent limitées aux tests.

### Priorité haute — commandes et ciblage

- [x] **T07 — Ignorer les glissements commencés hors des commandes et du plateau.**
  Complément vérifié sur 83e54e5 puis corrigé. Un glissement entre cellules
  du même bouton annule aussi le clic, même avec retour au départ.
  Le Reviewer a levé la réserve documentaire T07 sur `dae069d` après
  vérification statique du README et de VISION.md, sans relancer les tests.
  Règle vérifiée contre `GameView::onMouse` et
  `Menu.DragWithinButtonCancelsEvenWhenReturningToStart`.
  Dans `GameView::onMouse`, conserver l’origine de l’appui jusqu’au relâchement.
  FTXUI transmet aussi les déplacements bouton enfoncé comme des appuis.
  Validation dans `MenuTest.cpp` et `ViewportTest.cpp` — partir du fond de
  l’accueil ou du bilan, puis glisser sur Jouer ou Quitter et relâcher.
  Depuis une marge en partie, essayer Recommencer, Quitter et une cible.
  Aucun changement d’écran, redémarrage, départ de sort ou arrêt du jeu.
  Le clic suivant sur chaque commande fonctionne une seule fois.
- [x] **T08 — Garder chaque monstre ciblable au contact (complément de T04).**
  Complément vérifié sur 83e54e5 puis corrigé. La mort du voisin laisse
  sa case au survivant dont la projection reste fixe. 171 tests Debug et
  terminal_smoke.py passent pour G04, T07 et T08. V06 reste ouvert.
  Dans `GameView`, résoudre les superpositions de centres et partager les
  positions obtenues entre affichage, clic et cercle de feu.
  Validation dans `ViewportTest.cpp` — à 80 × 24 avec un rapport de 2,
  placer deux monstres aux décalages (−3, 2) et (−4, 1) du monolithe.
  Avant correction, les deux se projetaient en (−4, 1). Vérifier que chacun est
  visible et qu’un clic sur son centre ne touche que lui. Répéter avec
  12 ennemis et après redimensionnement, sans déplacer les entités simulées.
  Vérifier dans `FireCircleTest.cpp` que la zone suit les centres affichés.

### Priorité moyenne — interface, sauvegarde et préparation des parties

- [x] **T09 — Conserver les commandes souris dès 32 × 3 (complément de T05).**
  Adapter les libellés et les zones cliquables de `GameView::configureButtons`.
  À l’accueil, Quitter exigeait auparavant 41 colonnes.
  Validation dans `MenuTest.cpp` — à 32 × 3, 40 × 10 et 64 × 22, vérifier
  que les commandes applicables à l’accueil, en partie, au bilan et dans le
  grimoire sont entières, distinctes et utilisables à la souris. Tester Quitter
  depuis chaque écran et le retour à une taille jouable sans perte de partie.
- [x] **V04 — Provoquer une tentative de sauvegarde sur une version future.**
  Dans le troisième lancement de `tests/terminal_smoke.py`, revenir du
  grimoire à l’accueil, vider la sortie capturée et cliquer sur Jouer.
  Validation — observer la vague 1 et l’avertissement en partie, vérifier
  les découvertes de session après la défaite et quitter à la souris.
  Comparer les octets du fichier de version 90 avant Jouer, après le départ
  et après la sortie. Ils doivent rester identiques.
- [x] **C08 — Décision validée avec C04 sur la disponibilité.** Seuls
  `basic` et `fire.circle` sont accordés au départ. Refuser tout clic ou geste
  indisponible en conservant la sélection, sans lancement, substitution,
  coût, dégâts ni découverte. Une acquisition rend le sort utilisable dès
  la saisie suivante sans lancement automatique. La connaissance persiste,
  mais chaque autre sort doit être acquis à nouveau à chaque partie.

  **G05/P03 restent ouverts.** La liste explicite remplace le critère
  `circleDamage`. Les contrôles de `runSpells()` et les paliers sont testés
  sur données fictives. Rejouer la [matrice](SPELLS.md#disponibilite) avec
  les récompenses réelles dès leur définition.

### Priorité basse — cohérence du plan

- [x] **V05 — Réviser l’ordre conseillé et les bilans T04/V03.**
  Le README concorde avec les tests de glissement (T07), de centres affichés
  (T08/T10) et de navigation dès 32 × 3 (T09). L’arène exige au moins 64 × 22.
  Distinguer les validations historiques du périmètre actuel. Tenir compte
  de C07, T06, P01 et P02 déjà réalisés pour le prototype et du report
  volontaire des recettes. Relier T04 à T08 et V03 à T07–T09.
  Validation — comparer la section « Ordre conseillé », les cases et le
  README aux résultats des tests de glissement, de ciblage et de taille
  minimale. Aucun lot terminé ne doit être présenté comme restant à démarrer,
  ni aucune limitation ouverte comme déjà corrigée. Conserver les bilans datés.

### Priorité basse — anomalies reproduites sur `eff9570`

- [x] **T10 — Diriger le trait du sort de base vers le monstre touché.**
  Vérifié à 64 × 22 et 80 × 24. Un changement de projection efface
  le trait temporaire pour éviter de tracer vers une ancienne cellule.
  Dans `GameView`, conserver la cible affichée du tir au lieu de rechercher
  le premier monstre aux mêmes coordonnées de simulation.
  Test dans `ViewportTest.cpp` — à 64 × 22, rapport 2, ajouter huit monstres
  au décalage (−4, 0) du monolithe. Cliquer en (25, 9) puis afficher aussitôt
  la trame suivante. Vérifier que le trait part de (31, 11) vers (25, 9)
  et ne vise pas le premier centre (27, 11). Seul le monstre sélectionné
  passe de 60 à 40 PV.
- [x] **T11 — Valider les identifiants de récompense avant la partie.**
  Vérifié pour les deux paliers. `rejectedRewards()` expose les refus avant
  Jouer. `configureRewards()` permet de corriger un palier sans le réarmer.
  Dans `Progression`, contrôler dans le catalogue chaque sort configuré pour
  la première vague ou un boss. Signaler toute référence inconnue dès la
  configuration, avant de consommer un palier ou de modifier le grimoire.
  Test dans `ProgressionTest.cpp` — fournir séparément `missing` pour la
  vague puis pour un boss. Vérifier le rejet explicite avant `beginRun()`
  et la sauvegarde inchangée. Avec une configuration valide, vérifier
  qu’un signal répété ne donne qu’une attribution par palier.

  Vérification complémentaire dans [ProgressionTest.cpp](../tests/ProgressionTest.cpp)
  — six scénarios sur données fictives, vague inconnue et boss valide, inverse,
  puis deux boss distincts, chaque paire dans les deux ordres. Aucun refus
  ne provoque d’exception, ne consomme le palier ni ne modifie les découvertes
  ou la sauvegarde. La correction en cours de partie conserve le gain valide
  et accorde le second une seule fois, même après reconfiguration des deux
  paliers. Aucun bug reproduit. Debug, 17/17 tests de progression et 145/145
  tests au total. G04, G05 et P03 restent ouverts.

### Retours visuels des sorts — issues #9 et #10 (approuvées le 29 décembre 2026)

- [x] **T20 — Montrer l’issue de chaque tentative de sort.** Réussite :
  effet du sort, éclair et chiffre réel sur chaque cible, statut vert ;
  zone vide : contour seul 450 ms, statut jaune ; refus : `x` `RedLight`
  450 ms puis `.` `GrayDark` 150 ms sur le tracé ou la cellule cliquée,
  statut rouge ; annulation : `.` `GrayDark` 300 ms, « Geste annule. » ;
  diagnostic en `GrayLight` puis `GrayDark`. Triangle d’eau acquis en
  `BlueLight`. Tests à instants fixes dans `OutcomeTest.cpp`.
- [x] **T21 — Remplacer le trait du sort de base par l’effet d’impact.**
  Plus de trait depuis le monolithe : éclair 100 ms, étincelles en mode
  sprites, chiffre réel 700 ms, mort en trois temps, clics non limités.
  Tests à instants fixes dans `ImpactTest.cpp` ; T10 est remplacée.
  Seul le minimum de T14 et T16 nécessaire est réalisé.
- **Revue T20/T21.** MageReviewer a demandé des corrections sur `a660ded`,
  `59c7be8` et `235ec4d`. Deux défauts majeurs : le cercle en mode sprites
  n’avait pas d’effet intérieur, et un coup mortel n’affichait pas les
  étincelles. Un défaut mineur : le décompte de vague masquait le résultat
  du cercle. Les corrections de `63847cb` ont été approuvées avec une
  suggestion, appliquée dans `0b2eb57` (non revu). 197/197 tests CTest Debug,
  `terminal_smoke.py` et `git diff --check` réussis. L’essai en jeu par le
  propriétaire reste à faire.
- [x] **Retour du propriétaire du 29 décembre 2026 — triangle refusé.** Un
  triangle qui paraît fermé échouait s’il se terminait dans une cellule
  voisine du départ : à 2:1, une ligne vaut 2 unités, plus que les 10 %
  (fermeture) d’un triangle de 12 cellules. Antérieur à `a660ded`. La
  fermeture accepte désormais une cellule voisine, diagonale comprise (deux
  colonnes d’écart restent ouvertes) ; les côtés tolèrent une demi-diagonale
  de cellule, l’escalier d’un trait droit, sans absorber un quatrième côté.
  Un triangle d’une seule ligne de haut reste un aller-retour. Revue de
  PR #12 : refus ajoutés pour un tracé ouvert de deux colonnes et une forme
  fermée à quatre côtés. Une base qui passe d’une ligne sous ses sommets
  reste refusée (limite connue).
  Test : `Water.TerminalTriangleClosedWithinOneCellIsRecognized`.
- [x] **Décision du propriétaire du 29 décembre 2026 — cercle de feu orange.**
  Le contour et les braises d’un cercle de feu réussi passent en orange
  256 couleurs (`DarkOrange`, index 208), par exception à la règle des
  16 couleurs ; le refus reste rouge. En 16 couleurs, FTXUI le rend en jaune
  vif (`YellowLight`, 11), distinct du rouge. `docs/VISUALS.md` et
  `docs/EFFECTS.md` restent à mettre à jour par l’ArtDirector.
- **Revue de la PR #12.** MageReviewer a demandé des corrections sur
  `8160fbb` : marges du triangle trop larges (tracé ouvert de deux colonnes
  et forme à quatre côtés acceptés) et marqueurs T20/T21 en double. Corrigé
  dans `a77e821` et `0a541bd`, puis approuvé. Restent l’essai en jeu par le
  propriétaire et la fusion.
- [x] **Scintillement du cercle de feu (approuvé par le propriétaire).** Après
  la fusion de `main` (#11), le contour d’un cercle de feu réussi alterne
  `Indexed(208)` et `Indexed(214)` toutes les 125 ms, avec ou sans cible ;
  les braises restent en 208. FTXUI 5 les écrit `Palette256(208/214)`. En
  16 couleurs, les deux deviennent jaune vif (11) : pas de scintillement
  visible, mais toujours distinct du rouge. Écarts restants avec
  `docs/EFFECTS.md` §3 : contour `*` (et non `^`) sur 1,2 s, sans allumage
  `White` 0–150 ms ni extinction `.`/`,` (208 puis `GrayDark`) après 900 ms ;
  marque de brûlure `^` absente (T18). `docs/CATALOG.md` corrigé.

### Audit du 29 décembre 2026 — issue #15 (approuvée le 29 décembre 2026)

- [x] **Redimensionnement : un tracé en attente ne lance plus de sort.** La
  boucle traitait l’échéance de 500 ms, ou un nouvel appui, avant le rendu
  qui détecte le changement de projection. Taille du terminal et rapport de
  cellule sont désormais synchronisés avant chaque mise à jour et chaque
  événement souris ; une projection changée annule le geste. Tests :
  `FireCircle.ProjectionChangeBeforeDeadlineCancelsPendingCircle`,
  `FireCircle.UnchangedProjectionKeepsPendingCircle` et scénario
  `resize` de `terminal_smoke.py`. 210/210 tests CTest Debug. Restent la
  revue de la PR et l’essai en jeu par le propriétaire.

### Audit du 29 décembre 2026 — issue #16 (approuvée le 29 décembre 2026)

- [x] **Dossiers temporaires des tests fiables.** `ProgressionTest` et
  `SpellInput.FirstWaveUnlocksNextGestureAndOnlyKnowledgeSurvivesRestartAndReload`
  imposaient `/tmp` à `mkdtemp` et ne contrôlaient pas l’écriture des
  fichiers de préparation. `tests/TemporaryDirectory.hpp` crée le dossier
  sous `std::filesystem::temp_directory_path()` (donc `TMPDIR`), le supprime
  en sortie de portée, même après un `ASSERT`, et signale tout échec de
  préparation avec le chemin. Aucun code du jeu modifié. 210/210 tests CTest
  Debug, avec `/tmp` par défaut et avec un `TMPDIR` privé contenant des
  espaces et `/tmp` en lecture seule ; aucun dossier résiduel ;
  `terminal_smoke.py` OK. Reste la revue de la PR.

### Audit du 29 décembre 2026 — issue #17 (approuvée le 30 décembre 2026)

- [x] **Le bandeau du sort de base annonce les PV réellement retirés.** Il
  affichait toujours « -20 PV », même pour un coup fatal limité par les PV
  restants ou réduit par une résistance. `addHit` renvoie désormais le montant
  du chiffre d’impact (après résistance, plafonné, arrondi, au moins 1) et le
  bandeau l’utilise. Sans perte (immunité) : « Sort de base : aucun PV
  retire. », libellé modifiable par le propriétaire ; aucun monstre du jeu
  n’a de résistance aux dégâts normaux aujourd’hui. Dégâts simulés inchangés.
  Tests : `Impact.BannerAnnouncesTheLifeTheArenaNumberShows`,
  `Impact.ImmuneTargetBannerAnnouncesNoLoss` et coup fatal à -5 PV de la
  vague 2 dans `terminal_smoke.py`. 212/212 tests CTest Debug. Restent la
  revue de la PR et l’essai en jeu par le propriétaire.

### Audit du 29 décembre 2026 — issue #18 (approuvée le 30 décembre 2026)

- [x] **Les règles de Soutien Eau sont dans `Game`.** `GameView` construisait
  le sort à 10 dégâts, choisissait les premières touches et gelait les
  monstres avant `castAreaSpell`. `Game::castWaterSupport` valide désormais
  les candidats (possédés, vivants, sans doublon), gèle chacun, applique la
  touche gratuite aux seuls monstres qui n’étaient pas gelés, finalise le
  combat et compte une tentative par geste. Il renvoie les monstres gelés,
  les premières touches et le nombre touché. La vue garde la géométrie du
  triangle, le refus d’une partie perdue, le tracé, les impacts et les
  messages. Comportement observable inchangé. Tests : `WaterSupport.*` dans
  `water_support_tests`, sans FTXUI, et
  `Water.EachTriangleGestureIsOneAttemptAndALostGameIsRefused` ajouté avant
  le déplacement. 219/219 tests CTest Debug, `terminal_smoke.py` et
  `git diff --check` réussis. Reste la revue de la PR.

### Audit du 29 décembre 2026 — issue #19 (approuvée le 30 décembre 2026)

- [x] **Un cercle de feu payant distingue le manque de mana de la zone vide.**
  `Player::castSpell` renvoyait zéro aussi bien pour un solde insuffisant que
  pour une zone vide. Il renvoie désormais `CastResult` (cibles touchées et
  `insufficientMana`), transmis par `Game::castAreaSpell`. Le manque de mana
  n’est signalé que si au moins une cible vivante aurait été touchée ; une
  zone vide garde « Cercle de feu : aucune cible. ». Le refus suit la ligne
  « Échec » de `docs/EFFECTS.md` §1 : `x` `RedLight` puis `.` `GrayDark`,
  « Cercle de feu : mana insuffisant. » en rouge, sans débit ni dégâts.
  Paiement toujours centralisé dans `Player`, coût par défaut inchangé (0).
  Tests : `AreaSpell.InsufficientManaAndGameOverPreventDamage`,
  `AreaSpell.EmptyAreaReportsNoTargetWhateverTheBalance`,
  `AreaSpell.ExactBalanceResolvesEveryTargetForASingleDebit`,
  `Outcome.PaidCircleWithTargetAndTooLittleManaIsRefusedForLackOfMana` et
  `Outcome.PaidCircleKeepsNoTargetAndSucceedsWithTheExactBalance`.
  223/223 tests CTest Debug, `terminal_smoke.py` et `git diff --check`
  réussis. Reste la revue de la PR.

### Audit du 29 décembre 2026 — issue #20 (approuvée le 30 décembre 2026)

- [x] **La fin des quatre secondes d’intermission ne dépend plus du découpage
  du temps.** Quatre secondes en 41 appels laissaient un résidu d’environ
  1,5 × 10⁻⁷ s, au-dessus du seuil absolu de 10⁻⁹ s : la vague 2 arrivait un
  tour de boucle plus tard. Quand l’échéance tombe à moins d’un ulp flottant
  de `waveDelay` (environ 4,8 × 10⁻⁷ s) après la fin de l’image,
  `Game::onUpdate` prolonge désormais l’image jusqu’à elle : les événements dus
  à cet instant, comme une pulsation de brûlure, sont résolus avant le
  changement de vague (revue de la PR #25). Ordre des événements de combat,
  décès externe et gel inchangés. Tests :
  `Waves.IntermissionEndsAtFourSecondsAcrossFloatFrameSizes` (1, 41, 240 et
  400 appels donnent la vague 2 et cinq monstres ; à quatre secondes moins une
  microseconde l’intermission continue) et
  `Burn.LethalPulseAtWaveDeadlineDefeatsBeforeSpawnAcrossFrameSlicings` (une
  pulsation mortelle due à l’échéance donne la défaite en vague 1, sans
  ennemi, en 1 s comme en 1 s − 2⁻²² s puis 2⁻²² s). 221/221 tests CTest
  Debug, `terminal_smoke.py` et `git diff --check` réussis. Reste la revue de
  la PR.

### Retrait du mana — issues #27 (T22) et #28 (T23)

- [x] **T22 — Le cœur de jeu n’a plus de mana.** `Player` ne garde plus de
  solde, `Game` ne prend plus de mana initial, `Spell` et `CircleDamageEffect`
  n’ont plus de coût (`manaCost`, `getManaCost`, contrôle du catalogue
  supprimés). `Player::castSpell` et `Game::castAreaSpell` renvoient de nouveau
  le nombre de cibles touchées : le `CastResult` de l’issue #19 et le refus
  « mana insuffisant » sont retirés. La sauvegarde ne contenait pas de mana.
  Dégâts, brûlure, gel, acquisitions et reconnaissance inchangés ; les refus
  de symbole, de cible et de disponibilité restent distincts. Tests :
  `AreaSpell.SuccessiveCastsAreNeverBlocked`, `AreaSpell.EmptyAreaTouchesNothing`,
  `AreaSpell.GameOverPreventsDamage` ; les tests qui lançaient avec 0 ou 12
  mana lancent sans ressource.
- [x] **T23 — L’interface ne montre plus de mana.** La ligne « Mana : 0 » de
  la fiche du cercle de feu est retirée du grimoire ; les lignes suivantes
  remontent d’une ligne. Plus aucun message de jeu ne parle de mana. Test :
  `Grimoire.MouseNavigationShowsAvailableSpellsAndGesturePreview` vérifie
  l’absence de « Mana » et la ligne du monolithe.
  223/223 tests CTest Debug, `terminal_smoke.py`, `terminal_v06.py` et
  `git diff --check` réussis. Docs alignées sur la branche de conception
  `3f71658` pour README, SAVE, VISUALS et EFFECTS ; VISION et FUSIONS
  restent à cette branche. Reste la revue de la PR.

## Lecture des bilans datés

Les résultats ci-dessous décrivent les scénarios exécutés à leur date.
Les mentions historiques de C04 encore ouverte précèdent la validation des paliers.
Le [README](../README.md) décrit le relâchement sur le même bouton, les
marges inactives, le ciblage au contact et les commandes dès 32 × 3.
T07–T09 couvrent désormais les cas limites de la revue. V04 complète le
troisième lancement historique par une tentative d’écriture et la comparaison
des octets après Jouer et après la sortie. Le Reviewer a terminé la relecture V05
du README, des résultats des tests et du plan sur `c7d00b7`.

## Avancement du 7 décembre 2026

- **T04 réalisée.** `Terminal::ArenaViewport` ajuste un plateau carré aux
  proportions physiques des cellules, avec mesure du terminal ou rapport
  configurable (`MAGETERM_CELL_ASPECT`). Le monolithe reste au centre ; les
  marges n’acceptent pas les sorts. Les sprites passent en mode compact lorsque
  nécessaire et les monstres au contact gardent un emplacement visible et
  cliquable. La projection et le ciblage partagent les mêmes coordonnées ; les
  entités, leurs PV et les vagues ne sont pas modifiés par un redimensionnement.
- **V03 actualisée pour le prototype courant.** Le [README](../README.md) décrit les commandes,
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


## Avancement du 8 décembre 2026

- **C07 décidé :** sauvegarde de la progression entre parties, sans reprise
  d’une partie interrompue. Le périmètre actuel est constitué des identifiants
  de sorts et recettes découverts. Le reste attend les fonctionnalités correspondantes.
- **Découverte :** un sort est connu dès qu’il devient disponible. Le sort de
  base et le cercle de feu sont donc découverts au démarrage du prototype.
- **T06 et P01 réalisés pour le prototype :** sauvegarde automatique versionnée,
  temporaire synchronisé puis renommage atomique, verrou entre écrivains et
  vérification du contenu avant remplacement. Les fichiers invalides, d’une autre
  version ou contenant des identifiants inconnus restent intacts. Le jeu signale
  les découvertes non enregistrées et permet de continuer en mémoire.
- **P02 réalisé :** accès au Grimoire depuis le bilan. Seules les entrées connues
  apparaissent ; les gestes sont prévisualisés et les recettes connues sont
  paginées avec tous leurs composants. Retour au bilan et redémarrage à la souris,
  en conservant les découvertes. Les achats et la boutique ne sont pas implémentés.
- **Validation :** compilation Debug et **108 tests réussis**, dont 20 nouveaux
  tests de sauvegarde/progression/grimoire. Parcours en pseudo-terminal sur trois
  lancements isolés : création du fichier, navigation du grimoire, relance à la
  vague 1 avec 100 PV et découvertes rechargées sans réécriture, puis conservation
  exacte d’un fichier de version future avec signalement de progression non enregistrée.

T05 reste ouverte pour la boutique et la préparation. P03 reste ouverte pour
l’attribution des futurs achats/bonus. Les conditions d’acquisition et récompenses,
la première recette et les autres règles de fusion restent à définir.


### Accueil et squelette des fusions

- **T05/P03 avancent :** accueil Jouer/Grimoire/Quitter avant toute partie.
  La simulation et la disponibilité des sorts restent arrêtées jusqu’à Jouer.
  Le grimoire vide est consultable sur une installation neuve sans créer de
  sauvegarde ; au lancement suivant, les découvertes existantes sont consultables
  avant de démarrer. Retour revient à l’accueil ou au bilan selon le contexte.
- **Demande de l’utilisateur :** différer les recettes jouables et la définition
  des sorts, qu’il renseignera plus tard. Les fiches [SPELLS.md](SPELLS.md) et
  [FUSIONS.md](FUSIONS.md) décrivent l’existant et proposent les champs à remplir.
- **Squelette G02 :** `FusionSequence` reçoit explicitement un délai et un mode
  ordonné/non ordonné. Il accumule les identifiants, attend l’inactivité,
  suspend le délai pendant une saisie complète et résout une seule fois. Il
  signale un sort seul, une recette, l’absence de recette ou une ambiguïté.
  Les quantités sont conservées et un résultat peut servir de composant.
  Aucun verrou de découverte ni effet de combat n’est appliqué par ce composant.
  Aucune recette n’est ajoutée au catalogue et le lancement actuel reste inchangé.
- **Validation :** compilation Debug et **129 tests réussis**, dont 7 tests
  d’accueil et 14 tests du squelette des fusions. Le parcours réutilisable
  `python3 tests/terminal_smoke.py` vérifie trois lancements isolés : accueil et
  grimoire vide sans sauvegarde prématurée, Jouer puis combat/bilan/grimoire,
  rechargement avant une partie neuve et protection d’un fichier de version future.

C02/C03/G02 restent ouverts pour le contenu et le branchement que l’utilisateur
complétera plus tard. T05 reste ouverte pour la boutique et P03 pour les achats/bonus.

### V02 — Contrôle technique du 25 décembre 2026

Sur le binaire Debug dans un pseudo-terminal 80 × 24 avec sauvegarde isolée,
des événements souris injectés ont permis de lancer la partie et de tuer les
quatre ennemis au clic (cible puis deux clics à vide par ennemi). La vague 2
a démarré avec cinq ennemis après le décompte, sans menu ni choix obligatoire.
Recommencer et Quitter restent accessibles pendant la défense. Le trait a produit
un message de reconnaissance, le clic droit et la perte de focus un message
d’annulation. Cinq cercles centrés ont retiré chacun 20 PV au monolithe,
puis le bilan a permis de recommencer. Le grimoire est accessible à l’accueil
et au bilan.

Défaut reproduit avant correction sur le binaire et dans le test
`Menu.RestartWhileDrawingBlocksDragOntoQuitUntilRelease` : maintenir un dessin,
appuyer sur `R`, glisser sur Quitter et relâcher fermait le jeu. Depuis
`5d1e447`, le glissement est ignoré jusqu’au relâchement et le prochain clic
fonctionne. Vérifications réussies sur le binaire corrigé, avec les 146 tests
CTest et avec `python3 tests/terminal_smoke.py`.

**Suite du contrôle (`6e89afc`).** Deux défauts reproduits puis corrigés :

- Sur le binaire, après perte et retour du focus, poursuivre un dessin sur
  Quitter puis relâcher fermait le jeu. Le terminal distingue désormais le
  déplacement SGR sans appui actif d’un nouveau clic.
- Dans la vue, relâcher Quitter après destruction du monolithe mais avant le
  premier rendu du bilan activait encore le bouton. Cet appui est annulé dès
  réception de l’événement. Le prochain clic fonctionne sur le bilan.

Les 27 tests de menus et gestes et les 147 tests de la suite passent.
Deux exécutions consécutives de `python3 tests/terminal_smoke.py` en sauvegarde
temporaire ont vérifié le passage à la vague 2, l’annulation au clic droit,
le trait reconnu et l’annulation au changement de focus. Après glissement
sur Quitter, le premier clic sur Recommencer relance la vague 1. Si le
relâchement est perdu hors du terminal, le premier clic sur une cible lance
le sort de base.

**Essai propriétaire** depuis la racine après compilation Debug, dans un terminal
avec souris de 64 × 22 minimum. Cette commande vérifiée crée un dossier de
sauvegarde distinct sous `build/` à chaque essai.

```sh
d=$(mktemp -d "$PWD/build/v02.XXXXXX") && XDG_DATA_HOME="$d" ./build/debug/MageTerm
```

1. Cliquer sur Jouer, cibler un monstre puis cliquer deux fois à vide dans
   l’arène. Répéter jusqu’au changement de vague.
2. Tracer un trait, attendre le retour, essayer un zigzag puis annuler un
   dessin au clic droit. Dessiner un cercle autour d’un groupe et observer
   la zone et le compteur après 500 ms.
3. Au bilan, ouvrir le grimoire, revenir et recommencer. Relever les moments
   où il a fallu quitter le monolithe des yeux, chercher un retour ou prendre
   une décision annexe. Préciser les changements souhaités.

V02 reste ouverte pour cette observation humaine et l’approbation des ajustements.
T02/T03 restent partielles en attendant les décisions C01/C02/C03 et le
branchement des fusions. Refaire l’essai avec les acquisitions et fusions.

## Ordre conseillé

1. Poursuivre V02 avec le propriétaire sur le prototype jouable avec les commandes et retours
   actuels de T02/T03. Observer une défense à la souris et relever les
   interruptions et décisions annexes. Cette observation ne dépend pas des
   futurs sorts. Tout ajustement demande la validation de l’utilisateur.
2. Conserver les contrôles C04/C08 de G05/P03 lors de l’intégration des
   récompenses réelles. Réutiliser C07, T06, P01 et P02 pour les découvertes.
3. Compléter C01/C03 pour les nouveaux sorts, C05 pour G03 et, avec C04,
   G04. Définir C06 avant la boutique, les achats et leur persistance.
4. Quand l’utilisateur fournira les recettes, compléter C02/C03 puis intégrer
   le squelette G02 au combat et aux retours T01–T03. Ce report volontaire
   ne bloque pas les corrections ni le grimoire existant.
5. Vérifier le parcours complet V01 et reprendre V02 avec les mécaniques intégrées.

## Effets visuels — 27 décembre 2026

Propositions de l’ArtDirector, à valider. Documents de référence : `docs/VISUALS.md` et `docs/EFFECTS.md`.

- [ ] **T15 — Appliquer la palette sémantique dans l’arène.** Appliquer `docs/VISUALS.md` §4 : tracé en cours en `White`, cadre de l’arène en `GrayLight`, symbole non reconnu en `x` `RedLight` pendant 600 ms, symbole reconnu en `GrayLight`, impact du sort de base en `White` (éclair, étincelles), aperçu du grimoire dans la couleur de l’élément. Dans l’arène, le rouge reste aux monstres, le cyan au monolithe, le jaune à la sélection. Validation : tests vérifiant la couleur de chaque élément (monstre, monolithe, sélection, cadre, tracé, barre de vie) ; en 80 × 24 et 64 × 30, deux éléments de l’arène qui partagent une couleur ont des glyphes différents. Avancement : réalisé sur `DenysHulin/apply-semantic-changes-t15` (2 janvier 2027) — tracé en cours `White`, cadre de l’arène `GrayLight`, monstre sélectionné laissé `Red` (le jaune reste au cadre ou aux crochets), aperçu du grimoire en `Indexed(208)` pour le feu et `Blue` pour l’eau ; le sort de base n’a pas d’aperçu. Refus, diagnostic et impact étaient déjà livrés (T20, T21). Tests : `tests/PaletteTest.cpp`. Correction après revue de la PR #31 (approuvée par le propriétaire le 2 janvier 2027) : étincelles de l’attaque de base en `+` `White`, jamais sur le cadre ; dernière phase du chiffre de dégâts en `GrayDark` ; R3 admet le libellé `MONOLITHE` blanc ; l’attaque de base n’a pas d’aperçu au grimoire. Reste : revue, recette en jeu par le propriétaire et fusion.
- [ ] **T14 — Poser le socle des effets : couche temporisée et attributs.** Dans `Terminal`, ajouter une couche d’effets où chaque effet est une fonction pure du temps écoulé (R4 de `docs/VISUALS.md`), dessinée dans l’ordre des couches de `docs/VISUALS.md` §5. Aucun attribut n’est requis : l’extension de `RenderHelper` aux attributs gras, dim et inverse n’est pas demandée ; l’inverse n’est qu’une option pour le flash d’impact, si le Game Director valide les attributs. Ne pas utiliser le clignotement. Validation : tests dans un `ftxui::Screen` en mémoire — un effet de 400 ms est dessiné à t = 0, 100, 250 et 399 ms avec les glyphes attendus ; un effet ne masque ni le cadre de sélection ni une barre de vie ; `ctest` passe sans régression. Avancement : réalisé en partie sur `DenysHulin/t14-implement-effect-base` (2 janvier 2027) — couche `Terminal::EffectLayer` : effets temporisés, dessinés comme fonction de leur âge, sur les plans Zone, Point (sous les entités), Statut (sous la sélection) et Chiffre (au-dessus). La mort d’un monstre (400 ms) et les étincelles de l’attaque de base y sont portées, dans l’ordre des impacts, sans changement visuel ; les autres effets livrés restent en place. Aucun attribut ajouté. Tests : `tests/EffectLayerTest.cpp`. Décision du propriétaire du 2 janvier 2027 : la PR #35 se limite à la couche d’effets et à la mort d’un monstre ; le critère « un effet ne masque ni le cadre de sélection ni une barre de vie » reste ouvert pour les autres effets et passe à T16 et T17 ; l’issue #2 reste ouverte. Écarts livrés conservés jusque-là : le tracé et le contour d’un sort sont dessinés au-dessus des entités, de la sélection et des chiffres, contre §5 et R1 ; les chiffres passent au-dessus de la sélection et des barres (§5), contre R1 ; la barre de vie d’un voisin du dessous peut recouvrir le bas du cadre de sélection. Reste : revue, recette en jeu par le propriétaire et fusion.
- [ ] **T16 — Ajouter les retours de combat : flash, chiffres, mort, monolithe touché.** Appliquer `docs/EFFECTS.md` §5 : éclair de 100 ms en `White`, sans attribut ; chiffre du montant réel, 700 ms, sans valeur écrite en dur ; mort d’un monstre en 400 ms (`x` en `GrayLight`, puis `.` en `GrayDark`) ; monolithe touché : flash, chiffre `RedLight`, cadre en `RedLight` pendant 200 ms, au plus une alerte par 500 ms. Après T14. Validation : tests à instants fixes pour chaque effet ; un monstre qui meurt reste visible 400 ms puis disparaît ; deux dégâts sur la même entité en moins de 500 ms n’affichent qu’un chiffre, sauf pour les clics du joueur sur le sort de base, où chaque coup remplace le chiffre. Reprend de T14 (décision du 2 janvier 2027) : les effets ne masquent ni le cadre de sélection ni une barre de vie. Avancement : réalisé sur `DenysHulin/t16-combat-feedback` (2 janvier 2027) — tout dégât du monolithe (attaque de monstre, brûlure, cercle de feu) donne un flash de 100 ms, un chiffre `RedLight` et le cadre de l’arène en `RedLight` pendant 200 ms ; le flash, le chiffre et la mort des monstres étaient déjà livrés. Hors clics de l’attaque de base, un dégât à moins de 500 ms du précédent ne relance ni flash, ni chiffre, ni alerte : le chiffre affiché devient le total retiré depuis son apparition. Un coup mortel relance toujours le chiffre, avec ce total, et la mort ou la destruction complète ; une attaque de monstre qui détruit le monolithe retarde donc aussi le panneau de 600 ms. Un chiffre ne couvre plus un cadre de sélection ni une barre de vie (R1) : il se décale de côté, puis vers le haut, et à défaut de place n’est pas dessiné à cette image. Tests : `tests/CombatFeedbackTest.cpp`. Reste : revue, recette en jeu par le propriétaire et fusion ; pour l’issue #2 (T17), le tracé et le contour d’un sort, le `x` de refus et le point d’annulation sont encore dessinés au-dessus des entités, de la sélection et des chiffres. Ajout du 2 janvier 2027 : signe du sort à l’impact (§5.1) — `^` orange (cercle de feu) ou `o` `BlueLight` (première touche du triangle d’eau) à x±2, 100 ms puis `.` `GrayDark` 100 ms, en mode sprites, sous les entités ; à la destruction du monolithe, les `#` deviennent des `x` après le flash (§5.5). Les signes côte à côte d’une fusion viendront avec les fusions jouables. Décision du propriétaire du 2 janvier 2027 : choix d’affichage validés (total cumulé, chiffre relancé par un coup mortel, décalage ou omission du chiffre, 600 ms avant le panneau). Points que les documents laissent ouverts, à confirmer : durée et extinction du signe ; pas de signe en mode compact ; teinte `208` et `BlueLight` ; signe non soumis à la limite de 500 ms ; sur le monolithe, seul le signe de droite est visible.
- [ ] **T17 — Donner trois temps aux sorts : sort de base, cercle de feu, triangle d’eau.** Appliquer `docs/EFFECTS.md` §3 et §4 : cercle de feu en allumage, flamme, extinction ; triangle d’eau avec contour de zone, gouttes, extinction, flash et chiffre à la première touche d’un monstre non gelé, et effet de refus (`x` `RedLight`) quand le sort est indisponible. Le sort de base est traité par T21. Après T14. Le triangle d’eau est sur `feat/spell-progression` : faire cette tâche après la fusion de cette branche. Validation : tests comparant le rendu à t = 0, 75, 150, 500, 1050 et 1199 ms aux storyboards de `docs/EFFECTS.md` ; un monstre encore gelé touché à nouveau ne reçoit ni flash ni chiffre ; en mode compact, le contour reste visible sans braises ni gouttes. Reprend de T14 (décision du 2 janvier 2027) : les effets ne masquent ni le cadre de sélection ni une barre de vie. Avancement : —
- [ ] **T18 — Afficher les marques d’état : brûlure et gel.** Appliquer `docs/EFFECTS.md` §6 : marque `^` `Indexed(208)` alternant avec `Indexed(214)` toutes les 250 ms pour la brûlure, `*` `BlueLight` pour le gel, à droite de la barre de vie (ou de `[m]` en mode compact), deux au plus puis `+` ; flash et chiffre à chaque pulsation de brûlure ; étincelle de propagation à la première pulsation. Après T14 et la fusion de `feat/spell-progression`, qui porte la brûlure et le gel. Validation : tests — un monstre brûlé porte `^` pendant 3 s ; un monstre gelé porte `*` pendant 2 s, en `Blue` sur les 500 dernières millisecondes ; un monstre gelé touché à nouveau garde sa marque 2 s de plus, sans chiffre ; trois états sur un même monstre affichent deux marques et `+`. Avancement : brûlure minimale réalisée sur `DenysHulin/affichage-brulure` (décision du 29 décembre 2026) — marque `^` 208/214 toutes les 250 ms à droite de la barre de vie, de `[m]` ou du sprite du monolithe, seulement sur une case vide ; flash de 100 ms et chiffre réel à chaque pulsation ; mort habituelle si la pulsation tue ; si elle détruit le monolithe, le panneau de fin attend 600 ms (§5.5) : flash de 100 ms, puis sprite en `GrayDark` ; le chiffre `RedLight` reste visible jusqu’au panneau, monté d’une cellule à 350 ms ; jaune vif en 16 couleurs. Chiffre : PV réellement retirés, arrondis à l’entier le plus proche, au moins 1, comme pour les sorts (1,5 s’affiche `-2`). Placement : la marque ne prend qu’une case vide ; si un voisin (glyphe, sélection, barre de vie) occupe sa case, surtout en mode compact, elle n’est pas dessinée à cette image. Reste : gel (à valider), limite de deux marques et `+`, étincelle de propagation (option). Revue de la PR #14 : changements demandés sur `8c4f21b` (pulsation mortelle sur le monolithe masquée par le panneau), corrigés dans `bfce6d3`, approuvée ; restent la recette en jeu par le propriétaire et la fusion.
- [ ] **T19 — Ajouter l’option « mouvements réduits ».** Appliquer `docs/VISUALS.md` §7 : avec `MAGETERM_FX=reduced`, pas de scintillement ni de pulsation (couleur la plus claire, fixe), chiffres immobiles. Après T14. Validation : tests — avec l’option active, un effet de 1,2 s a la même couleur à toutes les images ; sans l’option, le comportement est inchangé. Avancement : —
- [ ] **V08 — Vérifier les effets dans un vrai terminal.** Étendre le scénario en pseudo-terminal du dépôt (`tests/terminal_smoke.py` sur `main`, `tests/terminal_v06.py` sur `feat/spell-progression`) pour rejouer chaque effet et vérifier ses glyphes dans la sortie, en 64 × 22 et 80 × 24. Compléter par la recette manuelle de `docs/VISUALS.md` §8 en 64 × 30 et 120 × 40. Après T16, T17, T18, T19, T20 et T21. Validation : le script passe ; la recette manuelle est faite et ses observations sont consignées ici. Avancement : —

- **T20 — Montrer l’issue de chaque tentative de sort.** Décision du Game Director du 28 décembre 2026 : toute tentative de sort se termine par une issue visible dans l’arène (réussite, réussite sans effet, échec, annulation), jamais par la couleur seule. Appliquer le tableau des issues de `docs/EFFECTS.md` §1, avec `docs/VISUALS.md` §4.1 et §6 ; aucune nouvelle entité. Refus : `x` `RedLight` 450 ms puis `.` `GrayDark` 150 ms, jamais le tracé vert. Annulation : `.` `GrayDark` 300 ms, sans `x`. Clic sans cible vivante : `x` sur la cellule cliquée, 600 ms, aucun trait. Diagnostic : `*` `GrayLight` puis `.` `GrayDark`, sans vert. Après T14. Validation : (1) triangle avant acquisition : `x` `RedLight` 450 ms puis `.` `GrayDark` 150 ms, plus jamais de tracé vert ; (2) symbole non reconnu : `x` (et non `*`), 600 ms au total ; (3) cercle valide sans cible : contour seul 450 ms, sans intérieur, sans flash ni chiffre, « Cercle de feu : aucune cible. » ; (4) cercle valide avec cibles : contour, intérieur, flash et chiffre par cible, « Cercle de feu : N cibles. » ; (5) annulation : `.` `GrayDark` 300 ms, sans `x` ; (6) clic sans cible vivante : `x` sur la cellule cliquée, 600 ms, aucun trait ; (7) diagnostic : `*` `GrayLight` puis `.` `GrayDark`, sans vert ; (8) sans couleur, réussite et échec restent distincts (glyphes et mouvement) ; (9) tests à instants fixes dans un `ftxui::Screen` en mémoire, la suite existante passe. Avancement : réalisé ; case cochée dans « Retours visuels des sorts — issues #9 et #10 ».
- **T21 — Remplacer le trait du sort de base par l’effet d’impact.** Décision du Game Director du 28 décembre 2026 : pas de mage sur le plateau, le sort de base ne part d’aucune direction ; le trait parti du monolithe est supprimé et le sort se manifeste par un petit effet sur le monstre touché. Appliquer `docs/EFFECTS.md` §2 : au relâchement du clic, éclair de 100 ms (cible dessinée en `White` ; en mode sprites, deux étincelles `*` `White` bordent le sprite à mi-hauteur), étincelles éteintes en `.` `GrayDark` pendant 100 ms, chiffre du montant réel pendant 700 ms (350 ms en position basse, 250 ms en position haute, 100 ms en `GrayLight`). Un clic sur une case vide avec une cible sélectionnée vivante produit l’effet sur cette cible. Aucun trait, aucune direction, aucune entité de mage ; `Magenta` reste réservé aux Ténèbres ; la simulation est inchangée. S’appuie sur T16 pour l’éclair, le chiffre et la mort. Après T14 et T16. Validation : (1) après un clic valide, aucune cellule n’est modifiée hors de la cible, de ses étincelles et de son chiffre : plus aucun trait ; (2) en mode sprites, deux étincelles `*` `White` bordent la cible pendant 100 ms, puis `.` `GrayDark` pendant 100 ms ; (3) les clics du joueur ne sont pas limités : chaque coup relance l’éclair et remplace le chiffre en cours ; (4) un clic sur une case vide avec cible sélectionnée vivante produit l’effet sur cette cible ; (5) la simulation est inchangée, la suite de tests passe, hors tests du trait à adapter. Avancement : réalisé ; case cochée dans « Retours visuels des sorts — issues #9 et #10 ».

Ordre conseillé : T15, T14, T16, T17, T18, T19, T20, T21, V08.

## Retour propriétaire — triangle refusé (2 janvier 2027)

- [ ] **Triangle d’eau tracé à la main souvent refusé.** Cause : les positions sont arrondies aux cellules ; les coins relevés inclinent les côtés, et des triangles exacts dépassaient la tolérance latérale (34 % de refus en 80 × 24 sur des tracés synthétiques sans tremblement). Correctif proposé par la PR #34 (`DenysHulin/investigate-mageterm-bug`) : ce seul contrôle essaie aussi chaque coin déplacé de 0,35 cellule, pour un triangle haut d’au moins 25 % de son plus grand côté et sans quatrième coin (aire à quatre points au plus 11 % au-dessus de l’aire à trois points, ajout après la revue de la PR) ; seuils de hauteur, fermeture et 8 % inchangés. Les trapèzes dont le petit côté vaut 20 % de la base restent acceptés à peu près autant qu’avant. Reste : revue, fusion et essai par le propriétaire. À décider : fermeture à 15 % ou tolérance du dépassement, tolérance latérale à 10 %.

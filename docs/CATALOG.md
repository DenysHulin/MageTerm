# Catalogue du prototype

Le catalogue est défini dans `src/core/spells/SpellCatalog.hpp` et construit par
`Core::prototypeCatalog()` dans le fichier `.cpp`. La construction vérifie les
données avant leur utilisation. Il n’y a pas encore de fichier de catalogue
externe ni de recette de fusion jouable. Les découvertes ont maintenant une
[sauvegarde versionnée](SAVE.md).

## Données

| Type | Contenu |
| --- | --- |
| `SymbolDefinition` | Identifiant stable, libellé affiché, exemples de dessins multi-traits. |
| `SpellDefinition` | Identifiant stable, libellé, symbole éventuel et effet de dégâts circulaires éventuel. |
| `CircleDamageEffect` | Dégâts typés, coût de mana et activation de la brûlure (`ignites`). |
| `RecipeDefinition` | Identifiant stable, liste des composants et identifiant du sort obtenu. |
| `SpellDiscoveries` | Identifiants des sorts et recettes connus du grimoire. |
| `RunSpellbook` | Identifiants des sorts disponibles pendant la partie. |

Un identifiant ne change pas lorsque le nom affiché change. Il est non vide,
sans espace, et unique à l’intérieur de sa catégorie. Les données de catalogue
sont consultables par `findSymbol()`, `findSpell()`, `findRecipe()` et leurs vues
constantes. `registerSymbols()` installe tous les exemples dans la capture.

Au niveau des conteneurs, modifier `RunSpellbook` seul ne modifie pas
`SpellDiscoveries`. Vider le livre de partie conserve donc le grimoire. Les opérations sont idempotentes
et refusent les identifiants inconnus. `Core::Progression` inscrit un sort au
grimoire dès sa mise à disposition dans la partie et enregistre la découverte.
Le prototype attribue uniquement `basic` et `fire.circle` au départ et vérifie
[leur disponibilité](SPELLS.md#disponibilite) avant le lancement.
`configureRewards()` écarte les sorts inconnus, consultables via `rejectedRewards()`,
sans consommer les [paliers C04](SPELLS.md#paliers). Corriger la configuration
conserve les paliers déjà attribués. Les tests emploient des récompenses fictives
en attendant C03 et C05.
`discoverRecipe()` enregistre une recette sans accorder son résultat. Ces types
n’autorisent pas de reprendre une partie interrompue.

## Contenu jouable

- `basic` : métadonnées du sort de base, au clic court gauche. Ses dégâts restent
  définis par `Core::Spell` et appliqués à la cible sélectionnée.
- `fire.circle` : symbole `cercle`, 30 dégâts de base de type `Fire`, coût de mana 0.
  La base et le coût sont éditables dans `prototypeCatalog()`. Avec un coût
  positif, un solde insuffisant et au moins une cible vivante dans la zone, le
  sort est refusé sans débit ni dégâts : « Cercle de feu : mana insuffisant. ».
  Une zone vide reste « aucune cible », quel que soit le solde.
  `CircleDamageEffect::impact` ajoute 5 dégâts par seconde de dessin valide
  une fois par lancement, avant les résistances de chaque cible.
- `trait` et `croix` : symboles de diagnostic, sans effet de combat associé.

Le cercle de feu conserve les bornes physiques du tracé reconnu. La zone est
ajustée à ces bornes ; le contour orange affiché (`Indexed(208)` alternant avec
`Indexed(214)` toutes les 125 ms) décrit la zone résolue. Le centre
affiché d’un monstre doit être dans cette zone, bord inclus, au moment de la
reconnaissance. Les positions utilisées sont celles du rendu et du clic, y compris
l’espacement visuel au contact du monolithe. Les centres sont espacés dans les cas de contact testés ([T08](TASKS.md#revue)). Les résistances au feu s’appliquent.
Aucune sélection préalable n’est requise. Le monolithe est également touché si
son centre affiché est dans la zone, avec ses propres résistances. Le lanceur
traite des `Destructible`, aussi bien monstres que monolithe, en filtrant les
cibles de la scène et en évitant les doublons. Le compteur ne retient que
les touches directes. `CircleDamageEffect::makeSpell` prépare un seul impact
par lancement. Seul un effet de feu avec `ignites` peut déclencher une brûlure.

## Brûlure et chronologie

Chaque survivant non immunisé, monolithe compris, reçoit 2 dégâts de feu
à +1, +2 et +3 secondes de simulation. La résistance est relue à chaque
pulsation. Un nouveau cercle replace les trois échéances sans cumul et
conserve le droit de transmettre uniquement s’il restait à la source.
À la première pulsation, même létale, un monstre embrasé directement
transmet la brûlure aux monstres vivants non brûlés à distance euclidienne
≤ 2 entre centres simulés à cet instant. Les positions sont continues,
indépendantes des cellules affichées. Un voisin commun reçoit une seule
brûlure, sans impact initial ni diffusion secondaire. Le monolithe est exclu
de la propagation.

`Game::onUpdate` avance jusqu’au prochain contact, à la prochaine pulsation
ou à la prochaine vague, puis consomme le temps restant. Le contact compte
si la source meurt au même instant. Une mort plus tôt empêche le contact.
La défaite prime sur la fin de vague et annule les statuts. La brûlure
du monolithe survit au décompte tant qu’il reste en vie. Recommencer
efface les statuts. Aucun minuteur n’est sauvegardé.

## Contrôles

`validateCatalog()` retourne la liste des erreurs ; le constructeur de
`SpellCatalog` lève `std::invalid_argument` si cette liste n’est pas vide.
Les contrôles couvrent :

- les identifiants en double, vides ou contenant des espaces ;
- les libellés absents et les exemples de gestes absents, dégénérés ou non finis ;
- les symboles de sorts, les composants et les résultats de recettes inconnus ;
- les recettes ayant moins de deux composants ;
- les dégâts/coûts invalides, un effet de cercle sans symbole, une zone sans deux
  axes non nuls ou plusieurs effets de cercle concurrents pour le même symbole.

Un résultat de fusion est un sort comme un autre et peut être un composant d’une
recette suivante. Le constructeur n’a aucun accès aux découvertes du joueur :
une recette encore inconnue est donc représentable. L’ordre et les répétitions
sont conservés tels qu’écrits. Aucun ordre de reconnaissance, délai de fusion,
algorithme de correspondance ou verrou de découverte n’est imposé par ces types.
Les choix C02/C03 restent nécessaires pour une fusion jouable.

## Squelette de correspondance des fusions

`FusionSequence` fournit une recherche paramétrable ordonnée ou non ordonnée,
avec attente d’inactivité, suspension pendant la capture, annulation et détection
d’ambiguïtés. Il ne lance aucun effet et ne modifie pas les découvertes ni la
disponibilité. Il n’est pas relié au combat et aucune recette n’est ajoutée au
catalogue du prototype. Voir [FUSIONS.md](FUSIONS.md) pour l’API et les fiches à remplir.

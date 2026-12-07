# Catalogue du prototype

Le catalogue est défini dans `src/core/spells/SpellCatalog.hpp` et construit par
`Core::prototypeCatalog()` dans le fichier `.cpp`. La construction vérifie les
données avant leur utilisation. Il n’y a pas encore de fichier de catalogue
externe, de sauvegarde ou de recette de fusion jouable.

## Données

| Type | Contenu |
| --- | --- |
| `SymbolDefinition` | Identifiant stable, libellé affiché, exemples de dessins multi-traits. |
| `SpellDefinition` | Identifiant stable, libellé, symbole éventuel et effet de dégâts circulaires éventuel. |
| `CircleDamageEffect` | Dégâts typés et coût de mana du lancement. |
| `RecipeDefinition` | Identifiant stable, liste des composants et identifiant du sort obtenu. |
| `SpellDiscoveries` | Identifiants des sorts et recettes connus du grimoire. |
| `RunSpellbook` | Identifiants des sorts disponibles pendant la partie. |

Un identifiant ne change pas lorsque le nom affiché change. Il est non vide,
sans espace, et unique à l’intérieur de sa catégorie. Les données de catalogue
sont consultables par `findSymbol()`, `findSpell()`, `findRecipe()` et leurs vues
constantes. `registerSymbols()` installe tous les exemples dans la capture.

Les découvertes et la disponibilité sont indépendantes : découvrir une recette
ne donne pas ses sorts, accorder un sort pour une partie ne le découvre pas, et
vider le livre de partie ne vide pas le grimoire. Les opérations sont idempotentes
et refusent les identifiants inconnus. Le prototype ne les utilise pas encore
pour décider des acquisitions ; ce choix attend C04 et la persistance attend C07.

## Contenu jouable

- `basic` : métadonnées du sort de base, au clic court gauche. Ses dégâts restent
  définis par `Core::Spell` et appliqués à la cible sélectionnée.
- `fire.circle` : symbole `cercle`, 20 dégâts de type `Fire`, coût de mana 0.
  Le montant et le coût sont éditables dans `prototypeCatalog()`.
- `trait` et `croix` : symboles de diagnostic, sans effet de combat associé.

Le cercle de feu conserve les bornes physiques du tracé reconnu. La zone est
ajustée à ces bornes ; le contour rouge affiché décrit la zone résolue. Le centre
affiché d’un monstre doit être dans cette zone, bord inclus, au moment de la
reconnaissance. Les positions utilisées sont celles du rendu et du clic, y compris
l’espacement visuel au contact du monolithe. Les résistances au feu s’appliquent.
Aucune sélection préalable n’est requise. Le monolithe est également touché si
son centre affiché est dans la zone, avec ses propres résistances. Le lanceur
traite des `Destructible`, aussi bien monstres que monolithe, en filtrant les
cibles de la scène et en évitant les doublons. Les dégâts sont instantanés, une
seule fois par cible, sans brûlure périodique. Si le monolithe est détruit, la
partie se termine et aucune nouvelle vague ne démarre.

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

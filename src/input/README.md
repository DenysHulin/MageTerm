# Reconnaissance de symboles

`SymbolInputHelper` collecte les traits du bouton gauche et attend par défaut
500 ms après le dernier relâchement pour reconnaître le dessin. Un nouvel appui
avant cette échéance ajoute un trait au même dessin. Le délai ne s'applique
jamais pendant un appui maintenu.

```cpp
#include "SymbolInputHelper.hpp"

Input::SymbolInputHelper symbols;
symbols.addSymbol("croix", {
    {{0, 5}, {10, 5}},
    {{5, 0}, {5, 10}}
});

// Appui gauche : traiter aussi le résultat éventuel du dessin précédent.
auto previous = symbols.pointerDown({float(x), float(y)});
// Déplacement pendant l'appui :
symbols.pointerMove({float(x), float(y)});
// Relâchement gauche :
symbols.pointerUp({float(x), float(y)});

// À chaque frame ou sur un timer, même sans événement souris :
if (auto result = symbols.update()) {
    if (result->match) {
        const auto& name = result->match->name;
        // À l'appelant de choisir ce que ce symbole déclenche.
    }
    // result->drawing conserve les traits, même sans correspondance.
}
```

Les lignes de cet exemple représentent des endroits distincts de la boucle
d'événements. Traiter `previous` comme le résultat de `update()` lorsqu'il
contient une valeur : un appui arrivé après le délai finalise le dessin précédent
et démarre immédiatement le suivant. `cancel()` abandonne le dessin en cours
(par exemple à la perte de focus), sans effacer les références.

La cible CMake `mageterm_input` fournit le helper et son répertoire d'inclusion.
Elle est liée à `mageterm_terminal`. L’application utilise maintenant
`LeftGestureInput` dans la boucle FTXUI : les événements `Mouse::Left` alimentent
la capture, et `update()` est appelé à chaque frame, même sans événement souris.
La molette et le bouton droit ne sont pas traités comme des relâchements gauches.

`LeftGestureInput` retourne un `Click` au relâchement d’un appui court, ou un
`SymbolResult` après le délai d’un dessin. Il ne retourne jamais les deux pour
le même appui. Ses seuils par défaut sont : 250 ms pour le maintien, 3 unités
physiques pour le déplacement et 500 ms après le dernier trait. Passer des
coordonnées X en cellules et Y multipliées par le rapport hauteur/largeur des
cellules, comme le fait `Terminal::GameView`. Les références sont exprimées dans
le même espace physique.

La vue charge ses références depuis `Core::SpellCatalog`. `trait` et `croix`
restent des diagnostics sans effet de combat. `cercle` déclenche le cercle de feu
`fire.circle`. Elle affiche les traits et le résultat, accessible également par
`getLastRecognition()` ; `match.name` est l’identifiant du symbole, distinct de
son libellé affiché. Un clic droit, Échap, une perte de focus, un changement
de projection ou une sortie du plateau pendant l’appui annule la capture.
`cancel()` ignore les mouvements suivants jusqu’au relâchement ; `reset()` permet
une nouvelle capture après une perte et un retour de focus. Les références sont
conservées lors de ces opérations.

`setInputCell()` indique la taille physique d’une cellule de saisie
(`Terminal::GameView` passe 1 × rapport des cellules). Un triangle qui se
termine dans une cellule voisine du départ, diagonale comprise, reste alors
fermé, même si une cellule dépasse 10 % de son plus grand côté ; l’écart est
mesuré par axe, donc deux colonnes restent ouvertes. L’écart toléré entre
le tracé et chaque côté est la plus grande de deux valeurs : 8 % du plus grand
côté, ou une demi-diagonale de cellule (l’escalier d’un trait droit). Ces
tolérances n’excluent pas toujours un quatrième côté court, proche de la taille
d’une cellule. Les coins relevés étant eux aussi arrondis, un tracé refusé par
ce contrôle est réessayé avec chaque coin déplacé de 0,35 cellule. Ce second
essai n’a pas lieu si le triangle est haut de moins de 25 % de son plus grand
côté, ni si quatre points du tracé enferment une aire supérieure de plus de
11 % à celle que trois points peuvent enfermer (quatrième coin). Un triangle
haut d’au plus une diagonale de cellule reste refusé. La valeur par défaut, nulle, garde les seules
tolérances relatives.

Les références sont des polylignes, sans segment entre deux traits. Plusieurs
exemples peuvent partager le même nom. Le catalogue du prototype fournit
maintenant le cercle de feu ainsi que deux références de diagnostic.
La comparaison rééchantillonne les traits puis compare leurs nuages de points,
après centrage et mise à l'échelle uniforme. Elle accepte une position, une taille,
un ordre et un sens de tracé différents. Elle conserve l'orientation et les
proportions. Elle compare la forme visible, pas la chronologie des gestes : deux
symboles qui ne diffèrent que par l'ordre des traits ne peuvent pas être distingués.

Le second argument du constructeur est la distance moyenne maximale autorisée
dans l'espace normalisé (0,08 par défaut). Une valeur plus faible est plus stricte.
Le score est la plus grande des distances moyennes dessin → référence et
référence → dessin, afin de pénaliser aussi les traits manquants. Ce score
n'est pas une probabilité ; ajuster le seuil avec de vrais
dessins et ajouter des variantes de référence si nécessaire. Les simples clics
ne correspondent à aucun symbole. Les coordonnées doivent être finies.

Dans un terminal, les cellules sont souvent plus hautes que larges : utiliser
les mêmes proportions pour les références et les entrées, ou multiplier les
coordonnées Y par le rapport hauteur/largeur des cellules des deux côtés.
Utiliser une seule boucle/thread pour les appels, avec des instants monotones
issus de `steady_clock` (fournis automatiquement par défaut).

`CircleArea::fromDrawing()` conserve les coordonnées physiques d’origine pour
le ciblage du cercle de feu. La zone est l’ellipse inscrite dans les bornes du
tracé reconnu, incluant le bord. Les traits sans longueur sont ignorés, comme
par le reconnaisseur : un clic isolé éloigné ne peut pas agrandir la zone de dégâts.

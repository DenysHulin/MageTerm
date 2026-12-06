# Reconnaissance de symboles

`SymbolInputHelper` collecte les traits du bouton gauche et attend par défaut
500 ms après le dernier relâchement pour reconnaître le dessin. Un nouvel appui
avant cette échéance ajoute un trait au même dessin. Le délai ne s'applique
jamais pendant un appui maintenu.

```cpp
#include "SymbolInputHelper.hpp"

mage::input::SymbolInputHelper symbols;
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
Elle est liée à `mageterm_terminal`. Le programme actuel affiche une image fixe
et quitte : il faudra appeler le helper depuis une boucle interactive pour lire
la souris. Avec FTXUI, router les événements `Mouse::Left` vers ces méthodes ;
ne pas traiter la molette ou le bouton droit comme un relâchement gauche.
Prévoir un timer qui appelle `update()` même sans mouvement de souris.

Les références sont des polylignes, sans segment entre deux traits. Plusieurs
exemples peuvent partager le même nom. Aucun symbole de gameplay n'est fourni.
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

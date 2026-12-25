# Fusions — squelette à compléter

Décision validée : valider automatiquement après un délai sans nouveau symbole.
Demande du 8 décembre 2026 : préparer uniquement le squelette ; les sorts et
recettes seront documentés par l’utilisateur plus tard. Le catalogue jouable
ne contient aucune recette et `FusionSequence` n’est pas branché au lancement
actuel. Le cercle de feu conserve son délai de reconnaissance habituel.

## Paramètres à définir pour le jeu

| Paramètre | Choix à renseigner |
| --- | --- |
| Délai sans nouveau symbole | À définir |
| Ordre des composants | Imposé ou libre |
| Combinaison sans recette | Comportement à définir |
| Recettes concurrentes | Comment lever une ambiguïté |
| Contribution d’un sort au bouton | Geste ou autre saisie à définir |
| Zone/cible du résultat | À définir par recette |
| Coûts et consommation des composants | À définir |

Le délai entre traits d’un seul symbole, actuellement de 500 ms, est distinct
du futur délai de validation d’une fusion. Les exemples de délai des tests ne
sont pas des valeurs décidées pour le jeu.

Décider aussi quand inscrire une recette au grimoire et si son résultat
devient disponible pour la partie. [Découvrir une recette](SAVE.md) ne donne
automatiquement ni le résultat ni les composants. La vérification de leur
[disponibilité](SPELLS.md#disponibilite) relève de l’intégration au combat.

## Fiche de recette à remplir

- Identifiant stable :
- Nom affiché :
- Sorts composants et quantités :
- Ordre éventuel :
- Gestes ou commandes de chaque composant :
- Sort obtenu :
- Effet, cible et zone :
- Coût et durée :
- Recettes ultérieures utilisant ce résultat :
- Exemple de saisie valide :
- Exemple d’erreur et retour attendu :

Ces fiches servent à la conception ; elles ne sont pas chargées automatiquement.
Les définitions exécutées sont dans `Core::SpellCatalog`. Les recettes abstraites
présentes dans les tests sont uniquement des fixtures, pas du contenu du jeu.

## Composant technique

`Core::FusionSequence` reçoit le catalogue, un délai positif, une politique
`FusionOrder::Ordered` ou `Unordered` et une limite de taille configurable
(32 composants par défaut). Le catalogue doit rester vivant tant que la séquence
est utilisée. Les appels appartiennent à la boucle d’événements de l’appelant.

| Appel | Rôle |
| --- | --- |
| `push(spellId, now)` | Ajoute un sort défini au catalogue et repart pour le délai d’inactivité. Retourne une séquence précédente si elle avait déjà expiré. |
| `update(now)` | Résout une séquence expirée une seule fois. À appeler même sans événement. |
| `beginInput(now)` | Suspend le délai pendant la saisie complète d’un symbole. Retourne une séquence déjà expirée avant cette nouvelle saisie. |
| `endInput(now)` | Reprend un délai complet après la fin de la capture/reconnaissance. |
| `cancel()` | Vide les composants, le délai et la saisie active. |
| `pending()` | Expose les identifiants en cours pour un futur affichage de composition. |

La saisie doit rester active pendant les levées de stylo appartenant au même
symbole. Ne pas la terminer au premier relâchement si le reconnaisseur attend
encore un autre trait. Une nouvelle saisie ou un nouveau sort après l’échéance
ne fait pas perdre le résultat précédent : l’appelant doit traiter la valeur
retournée avant de poursuivre.

Les identifiants inconnus et une séquence trop longue sont refusés sans modifier
les composants déjà en attente. L’ordre libre compare aussi les quantités :
répéter un composant ne revient pas à le mentionner une seule fois.

## Résolution et futurs branchements

`FusionResolution` contient les composants dans leur ordre d’origine et un état :

- `SingleSpell` : un seul sort, dont l’identifiant est retourné ;
- `Recipe` : correspondance exacte avec un identifiant de recette et de résultat ;
- `NoRecipe` : aucune correspondance, sans effet de remplacement imposé ;
- `Ambiguous` : plusieurs recettes correspondent, sans choix arbitraire.

La classe ne lance pas de sort, ne consomme pas de mana, ne découvre pas une
recette et n’accorde pas son résultat. Elle ne lit pas le grimoire : une recette
inconnue du joueur peut donc correspondre. Un résultat de fusion est un identifiant
de sort valide et peut être proposé comme composant d’une autre recette.

Lors du futur branchement, l’appelant devra vérifier la disponibilité des
composants, conserver les contextes de ciblage/tracés nécessaires, appliquer le
seul résultat choisi et enregistrer les découvertes selon les règles définies.
Il faudra remplacer le dispatch immédiat approprié, afin de ne pas lancer les
composants en plus de la fusion. Ces choix restent ouverts ; aucun enchaînement
ne change encore le combat du prototype.

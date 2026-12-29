# Sauvegarde de progression — version 1

Le périmètre validé le 8 décembre 2026 est la progression entre les parties,
sans reprise d’une partie interrompue. Un sort devient connu dès qu’il devient
disponible pendant la partie. Les découvertes de sorts et de recettes sont les
seules données persistantes actuellement implémentées. Les droits liés aux achats et bonus
attendent C06. Le score ne sera conservé que si son report est retenu.

## Emplacement

Sous Linux/POSIX :

- `$XDG_DATA_HOME/mageterm/progression.save` si `XDG_DATA_HOME` est absolu ;
- sinon `$HOME/.local/share/mageterm/progression.save` si `HOME` est absolu.

Sans emplacement utilisable, le jeu fonctionne en mémoire et signale que la
progression n’est pas enregistrée. Les tests emploient uniquement des dossiers
temporaires. Aucun dossier n’est créé à la simple lecture d’un fichier absent.

## Format

```text
MAGETERM_PROGRESS 1
SPELLS 2
"basic"
"fire.circle"
RECIPES 0
END
```

Les identifiants sont triés et entourés de guillemets. Le lecteur vérifie l’en-tête,
la version, les sections, les comptes, les doublons, les identifiants du catalogue
et la fin du fichier. Le format est limité à 256 Kio et à 10 000 entrées par section.
Une version future ou un identifiant inconnu n’est pas ignoré : le fichier reste
protégé pour éviter de perdre une progression issue d’un autre catalogue.

Il n’y a pas de PV, mana, vague, ennemi, sélection ou geste enregistré. Le livre
de sorts disponibles pour la partie est recréé ; la connaissance du grimoire est
conservée. La consultation du grimoire ne débloque pas ses sorts pour une nouvelle
partie. Les deux sorts du prototype deviennent disponibles au clic sur Jouer. L’accueil
et son grimoire restent accessibles avant la première partie ; les consulter
ne découvre rien et ne crée pas de fichier de progression sur une installation neuve.

Selon les [règles C04/C08 validées](SPELLS.md#disponibilite), Jouer et
Recommencer doivent accorder uniquement `basic` et `fire.circle`. Un autre
sort déjà découvert doit être acquis à nouveau à chaque partie. Les [paliers C04](SPELLS.md#paliers) franchis
restent propres à la partie. Seules les découvertes associées sont enregistrées.
Cette règle a été vérifiée sur des récompenses fictives dans G05/P03 et ne nécessite aucun champ de sauvegarde.

## Écriture et concurrence

`ProgressionStore::load()` doit précéder une écriture. Un fichier absent ou une
lecture valide autorise ensuite `save()`. Les fichiers invalides, incompatibles,
inaccessibles ou les liens symboliques ne sont jamais remplacés automatiquement.

Le stockage POSIX utilise un verrou non bloquant sur `progression.save.lock`,
puis vérifie que le contenu du fichier principal n’a pas changé depuis la lecture.
Un autre écrivain ou une modification extérieure provoque un refus de sauvegarde.
Le fichier `.lock` peut rester après la sortie ; c’est le verrou système, pas sa
présence, qui détermine si une autre instance écrit.

Les nouvelles données sont écrites dans un fichier voisin `progression.save.tmp.*`
créé exclusivement avec permissions privées, synchronisé puis renommé sur le
fichier principal. Une interruption avant le renommage laisse le fichier principal
précédent en place. Les fichiers temporaires abandonnés sont ignorés au chargement ;
le jeu ne les considère pas comme des découvertes ni ne supprime les fichiers
temporaires d’une autre instance. Le chemin standard et les écritures atomiques
sont actuellement pris en charge sur les plateformes POSIX.

## Erreurs et récupération

Le jeu signale les découvertes non enregistrées et garde le fichier existant.
Les découvertes de la session restent utilisables en mémoire ; elles ne sont pas
promises comme persistantes tant que l’erreur n’est pas résolue.

Fermer les autres instances pour libérer un verrou, puis réessayer par un nouveau
démarrage de partie. En cas de conflit, relancer le jeu recharge la dernière
sauvegarde. Pour une erreur de droits ou de chemin, corriger l’emplacement puis
relancer. Pour un fichier invalide ou incompatible, conserver une copie avant
toute intervention et rétablir un fichier valide avec le catalogue/la version
appropriés. Pour repartir à neuf, déplacer le fichier conservé hors de cet
emplacement ; la prochaine exécution en créera un nouveau. Le jeu ne fait aucune
réinitialisation silencieuse.

## Validation en pseudo-terminal ([V04](TASKS.md#revue))

Lire une version future et consulter le grimoire ne suffit pas à tester
un refus d’écriture. Au troisième lancement, revenir à l’accueil, vider la
capture puis cliquer sur Jouer. Vérifier la vague 1, l’avertissement et les
découvertes en mémoire au bilan. Comparer les octets du fichier de version 90
avant Jouer, après le départ et après la sortie à la souris. Ils doivent rester
identiques. Le [scénario](../tests/terminal_smoke.py) a réussi sur cette branche.

## Interfaces

- `SpellDiscoveries` : connaissance de sorts et recettes, indépendante du catalogue
  et du livre de partie.
- `ProgressionStore` : chargement/écriture et états d’erreur explicites.
- `Progression::beginRun()` : remet la disponibilité à zéro, attribue les sorts de
  départ et enregistre les nouvelles découvertes.
- `grantSpell()` : rend un sort disponible et le découvre une seule fois.
- `discoverRecipe()` : découvre une recette sans accorder son résultat.
- `flush()` : permet de réessayer une écriture, sans contourner les protections.

Les futures acquisitions et fusions devront appeler ces interfaces au moment où
les événements correspondants seront implémentés. Aucune recette de fusion n’est
encore exécutée par le prototype.

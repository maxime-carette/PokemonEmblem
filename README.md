# PokémonEmblem

Combat tactique façon Fire Emblem avec des pokémon (sprites Donjon Mystère). C++20, SFML 3, EnTT, nlohmann/json, pugixml.
Le plan de conception est dans [docs/PLAN.md](docs/PLAN.md).

## Compiler

CMake télécharge les dépendances au premier configure.

```powershell
cmake -S . -B build
cmake --build build --config Debug
```

Si le téléchargement échoue avec `SSL certificate problem: unable to get local issuer certificate`, demande à git d'utiliser les certificats Windows, uniquement pour cette console :

```powershell
$env:GIT_CONFIG_COUNT="1"; $env:GIT_CONFIG_KEY_0="http.sslBackend"; $env:GIT_CONFIG_VALUE_0="schannel"
```

## Lancer

```powershell
.\build\Debug\PokemonEmblem.exe
```

- Clic gauche sur un de tes pokémon (ombre bleue) : portée de déplacement en bleu, portée d'attaque en rouge.
- Clic sur une case bleue : il s'y déplace et a fini son tour (grisé). Clic sur sa propre case : il reste sur place.
- Quand tes 4 pokémon ont joué : phase ennemie (les ennemis ne font rien pour l'instant), puis tour suivant.
- Clic droit ou Échap : désélectionner.
- Panneau de droite : tour et phase, détails du pokémon et de la case survolés, attaques du pokémon survolé.
  Mets une police `.ttf` ou `.otf` dans `res/font/` pour afficher le texte.
- Souris au bord de la zone de carte : la caméra défile. Molette : zoom.
- F1 : grille + murs/eau du terrain par-dessus le fond.

## Tests

```powershell
.\build\Debug\pe_tests.exe
```

## Ajouter un stage

1. Dessine le fond avec `res/tools/MapMaker` : *Enregistrer* → `background.pmdmap`, *Exporter PNG* → `background.png`, dans `res/stage/XX/`.
2. Écris `res/stage/XX/map.json` (bonus, spawns joueur, ennemis) sur le modèle de `res/stage/01/map.json`.

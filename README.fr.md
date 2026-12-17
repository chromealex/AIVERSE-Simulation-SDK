<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · **Français** · [Português](README.pt-BR.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

Une boîte à outils C++20 pour des expériences sur les files d’attente et les
processus, partagée par la famille de SDK AIVERSE. Elle comporte deux couches :

- **Modèles pédagogiques** ([`Aiverse::Simulation`](docs/ecs-scenarios.md)) : en-têtes avec ECS AIVERSE.
  Le monde du moteur conserve les données de chaque guichet et de chaque allée. Comparez deux plans d’effectifs d’un
  entrepôt à partir de nombres agrégés de demandes, ou explorez un seul
  guichet d’aide universitaire.
- **Scénarios de processus** (`Aiverse::SimulationScenario`, `aiverse-sim`) : un
  format de scénario JSON et un outil en ligne de commande au-dessus du solveur
  à événements discrets du moteur AIVERSE `aiverse::lib::process` (pools de
  ressources, calendriers de capacité, priorités, comparaisons appariées). Le
  solveur n’est pas copié ici : `engine.lock.json` fixe la révision du moteur et
  CMake télécharge ces en-têtes en vérifiant chaque SHA-256. Définissez
  `AIVERSE_ROOT` sur un checkout d’AIVERSE pour les utiliser sur place et
  compiler hors ligne, ou `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` pour ne
  compiler que les modèles pédagogiques.

Le Simulation SDK est aussi un plugin d’AIVERSE Studio (Studio `>=4.0.0 <5.1.0`) : installez
**Simulation SDK** depuis le [catalogue](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins) pour
obtenir la fenêtre **Scénarios** en sandbox et les outils MCP `simulation_sdk_run`, `simulation_sdk_compare` et
`simulation_sdk_examples`. Ils exécutent le même solveur en WebAssembly. Voir [docs/studio-plugin.md](docs/studio-plugin.md).

## Exécuter en local

Utilisez CMake 3.20 ou plus récent et un compilateur C++20.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Scénarios de processus

`aiverse-sim` lit un scénario JSON (schéma 1, le format du Hospital SDK) et
affiche un rapport JSON. Les durées sont des entiers dans l’unité de votre
choix ; le suffixe `Ms` des noms de champs est conservé pour la compatibilité.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` est le guichet d’aide universitaire ci-dessous exprimé en
scénario ; il donne les mêmes attentes (moyenne 2). La comparaison fait passer
24 visiteurs par un accueil et un guichet dont la capacité baisse d’une place
pendant une pause. Le plan avec un guichet supplémentaire réduit l’attente
moyenne de 17 unités sur 20 exécutions appariées. Ce sont des résultats
synthétiques, pas des prévisions.

En C++, liez `Aiverse::SimulationScenario` et incluez
`<aiverse/simulation/scenario_json.hpp>` : `parse_text`, `parse`, `run` et
`compare`. `parse_text` rejette les clés dupliquées ; `parse` rejette les champs
inconnus, les non-entiers et les valeurs hors des limites du solveur avec
`std::invalid_argument`. `<aiverse/simulation/process.hpp>` expose le solveur
sous `aiverse::simulation::process::lib` et convertit les visites du guichet en
scénario avec `from_campus`. Un test vérifie que les deux donnent des attentes
identiques.

## Expérience d’effectifs en entrepôt

Une équipe de 24 minutes reçoit une grosse livraison dans l’allée A. Pendant les
minutes 4 à 9, six demandes arrivent chaque minute. Du personnel
supplémentaire peut-il éviter que l’allée se remplisse ? B reste équilibrée, C
suspend le service quatre minutes et D reçoit des lots périodiques. Après la
compilation, exécutez les deux scénarios :

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plan | Limite de service en A pendant la livraison | Pic de demandes hors de A | Minutes avec des demandes hors de A |
|---|---:|---:|---:|
| [Référence](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Renfort](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Seule la limite de service en A change. Ces résultats décrivent le scénario
synthétique, pas une performance mesurée d’entrepôt.

Incluez `<aiverse/simulation/warehouse.hpp>` et passez de 8 à 60 lignes de
`aiverse::simulation::warehouse::Demand` à `simulate`. Chaque ligne contient
quatre arrivées et quatre limites de service dans l’ordre A–D. Chaque allée
démarre vide. Chaque minute, le modèle ajoute les arrivées, traite jusqu’à la
limite de service, puis place au plus dix demandes en attente dans l’allée. Les
autres attendent en amont et passent à la minute suivante. Aucune demande ne
disparaît quand une allée est pleine. Tous les nombres sont agrégés. Aucun
déplacement individuel n’est modélisé.

Les lignes renvoyées exposent `completed`, `queued` et `upstream`. Les horizons
invalides et les nombres négatifs lèvent `std::invalid_argument`. Les demandes en
attente au-delà de la plage de `int` lèvent `std::overflow_error`. La version à
deux arguments `write_csv(stream, plan)` valide tout le plan avant d’émettre des
lignes. Son CSV compatible Vision ([schéma v1](docs/csv-schema.md)) commence à
la minute 0 avec l’en-tête `minute,A,B,C,D` et ne contient que les files dans
l’allée en fin de minute (0–10). Une allée à 10 peut avoir d’autres demandes en
amont. La démo affiche ce résumé sur la sortie d’erreur standard pour qu’il
n’entre pas dans le CSV.

## Guichet d’aide universitaire

Les visites d’exemple arrivent aux minutes 0, 2, 4 et 15. Le service dure
respectivement 5, 4, 3 et 2 minutes. Sortie attendue :

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Essayez de déplacer la troisième arrivée de la minute 4 à la minute 9. Avant de
relancer l’exemple, prédisez quelles attentes vont changer.

### Contrat de la bibliothèque du guichet

Liez la cible en en-têtes seuls `Aiverse::Simulation` avec `add_subdirectory`
de CMake, ou installez le projet et utilisez
`find_package(AiverseSimulation 0.3)`, puis incluez
`<aiverse/simulation/campus.hpp>`.
La fonction `aiverse::simulation::campus::simulate` prend un span de visites.
Chaque visite indique l’arrivée et la durée de service en minutes entières depuis
l’ouverture. Une seule personne sert les étudiants dans l’ordre, en conservant
l’ordre d’entrée en cas d’égalité. Il n’y a ni pauses ni interruptions.
L’attente exclut le temps de service.

Les arrivées doivent être positives ou nulles et croissantes au sens large. Les
durées doivent être strictement positives. Les valeurs invalides lèvent
`std::invalid_argument`. Un départ au-delà de la plage signée de minutes sur
64 bits lève `std::overflow_error`. Une journée vide renvoie une liste d’attentes
vide et des valeurs de synthèse nulles.

## Fixture d’occupation agrégée des allées

Lancez `./build/aisle_demo` pour afficher [le CSV d’exemple](examples/aisle_load.csv).
L’en-tête indépendant `<aiverse/simulation/aisle_load.hpp>` fournit
`aiverse::simulation::aisle_load::at(minute)` et `write_csv(stream, minutes)`.
Chaque ligne enregistre quatre nombres synthétiques de 0 à 10 inclus, à partir
de la minute 0. Le fixture se répète toutes les 24 minutes. A monte et descend
progressivement, B est une base constante, C un pic de quatre minutes et D une
charge alternée. Les nombres sont générés directement, sans entités
individuelles ni déplacement. Ces motifs artificiels testent le comportement des
prévisions, pas la précision dans un vrai entrepôt.

## Licence

MIT. Voir [LICENSE](LICENSE).

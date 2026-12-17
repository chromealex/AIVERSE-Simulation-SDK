<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

[English](README.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · **Español** · [Français](README.fr.md) · [Português](README.pt-BR.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

Un conjunto de herramientas en C++20 para experimentos con colas y procesos,
compartido por la familia de SDK de AIVERSE. Tiene dos capas:

- **Modelos didácticos** ([`Aiverse::Simulation`](docs/ecs-scenarios.md)): cabeceras con ECS de AIVERSE.
  El mundo del motor guarda el estado de cada mostrador y pasillo. Compara dos planes de personal de un almacén con
  recuentos agregados de solicitudes o explora un único mostrador de ayuda
  universitario.
- **Escenarios de procesos** (`Aiverse::SimulationScenario`, `aiverse-sim`): un
  formato de escenario JSON y una herramienta de línea de comandos sobre el
  solver de eventos discretos del motor AIVERSE `aiverse::lib::process`
  (grupos de recursos, calendarios de capacidad, prioridades, comparaciones
  emparejadas). El solver no se copia aquí: `engine.lock.json` fija la revisión
  del motor y CMake descarga esas cabeceras verificando cada SHA-256. Define
  `AIVERSE_ROOT` con un checkout de AIVERSE para usarlas en su sitio y compilar
  sin red, o `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` para compilar solo los
  modelos didácticos.

Simulation SDK también es un plugin de AIVERSE Studio (Studio `>=4.0.0 <5.1.0`): instala
**Simulation SDK** desde el [catálogo](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins) para tener
la ventana **Escenarios** en sandbox y las herramientas MCP `simulation_sdk_run`, `simulation_sdk_compare` y
`simulation_sdk_examples`. Ejecutan el mismo solver en WebAssembly. Consulta [docs/studio-plugin.md](docs/studio-plugin.md).

## Ejecutar en local

Usa CMake 3.20 o posterior y un compilador de C++20.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Escenarios de procesos

`aiverse-sim` lee JSON de escenario (esquema 1, el formato de Hospital SDK) e
imprime un informe JSON. Los tiempos son enteros en la unidad que elijas; el
sufijo `Ms` de los nombres de campo se mantiene por compatibilidad.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` es el mostrador de ayuda universitario de más abajo expresado
como escenario; da las mismas esperas (media 2). La comparación hace pasar a 24
visitantes por una recepción y una ventanilla cuya capacidad baja en un puesto
durante una pausa. El plan con ventanilla extra reduce la espera media en 17
unidades en 20 ejecuciones emparejadas. Son resultados sintéticos, no
previsiones.

Desde C++, enlaza `Aiverse::SimulationScenario` e incluye
`<aiverse/simulation/scenario_json.hpp>`: `parse_text`, `parse`, `run` y
`compare`. `parse_text` rechaza claves duplicadas; `parse` rechaza campos
desconocidos, valores no enteros y valores fuera de los límites del solver con
`std::invalid_argument`. `<aiverse/simulation/process.hpp>` expone el solver como
`aiverse::simulation::process::lib` y convierte las visitas al mostrador en un
escenario con `from_campus`. Una prueba comprueba que ambos dan esperas
idénticas.

## Experimento de personal en un almacén

Un turno de 24 minutos recibe una entrega grande en el pasillo A. Durante los
minutos 4–9 llegan seis solicitudes por minuto. ¿Puede el personal extra evitar
que el pasillo se llene? B sigue equilibrado, C pausa el servicio cuatro minutos
y D recibe lotes periódicos. Tras compilar, ejecuta ambos escenarios:

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plan | Límite de servicio en A durante la entrega | Pico de solicitudes fuera de A | Minutos con solicitudes fuera de A |
|---|---:|---:|---:|
| [Base](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Personal extra](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Solo cambia el límite de servicio en A. Estos resultados describen el escenario
sintético, no el rendimiento medido de un almacén.

Incluye `<aiverse/simulation/warehouse.hpp>` y pasa entre 8 y 60 filas de
`aiverse::simulation::warehouse::Demand` a `simulate`. Cada fila contiene cuatro
llegadas y cuatro límites de servicio en orden A–D. Cada pasillo empieza vacío.
Cada minuto el modelo añade las llegadas, completa hasta el límite de servicio y
después mete como máximo diez solicitudes pendientes en el pasillo. Las demás
esperan antes de entrar y pasan al minuto siguiente. No se pierde ninguna
solicitud cuando un pasillo se llena. Todos los recuentos son agregados. No se
modela el movimiento individual.

Las filas devueltas exponen `completed`, `queued` y `upstream`. Los horizontes no
válidos y los recuentos negativos lanzan `std::invalid_argument`. Los pendientes
fuera del rango de `int` lanzan `std::overflow_error`. La versión de dos
argumentos `write_csv(stream, plan)` valida todo el plan antes de emitir filas.
Su CSV compatible con Vision ([esquema v1](docs/csv-schema.md)) empieza en el
minuto 0 con la cabecera `minute,A,B,C,D` y contiene solo las colas dentro del
pasillo al final de cada minuto (0–10). Un pasillo con 10 puede tener más
solicitudes esperando antes de entrar. La demo imprime ese resumen en la salida
de error estándar para que no entre en el CSV.

## Mostrador de ayuda universitario

Las visitas de ejemplo llegan en los minutos 0, 2, 4 y 15. El servicio dura 5,
4, 3 y 2 minutos respectivamente. Salida esperada:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Prueba a mover la tercera llegada del minuto 4 al minuto 9. Antes de volver a
ejecutar el ejemplo, predice qué esperas cambiarán.

### Contrato de la biblioteca del mostrador

Enlaza el objetivo solo de cabeceras `Aiverse::Simulation` con
`add_subdirectory` de CMake, o instala el proyecto y usa
`find_package(AiverseSimulation 0.3)`; después incluye
`<aiverse/simulation/campus.hpp>`.
La función `aiverse::simulation::campus::simulate` recibe un span de visitas.
Cada visita indica la llegada y la duración del servicio en minutos enteros desde
la apertura. Una sola persona atiende a los estudiantes en orden y conserva el
orden de entrada en caso de empate. No hay pausas ni interrupciones. La espera no
incluye el tiempo de servicio.

Las llegadas deben ser no negativas y no decrecientes. Las duraciones deben ser
positivas. Los valores no válidos lanzan `std::invalid_argument`. Una salida
fuera del rango de minutos de 64 bits con signo lanza `std::overflow_error`. Un
día vacío devuelve una lista de esperas vacía y valores de resumen a cero.

## Fixture de ocupación agregada de pasillos

Ejecuta `./build/aisle_demo` para imprimir [el CSV de ejemplo](examples/aisle_load.csv).
La cabecera independiente `<aiverse/simulation/aisle_load.hpp>` ofrece
`aiverse::simulation::aisle_load::at(minute)` y `write_csv(stream, minutes)`.
Cada fila registra cuatro recuentos sintéticos de 0 a 10 inclusive, desde el
minuto 0. El fixture se repite cada 24 minutos. A sube y baja gradualmente, B es
una base constante, C un pico de cuatro minutos y D una carga alterna. Los
recuentos se generan directamente, sin entidades individuales ni movimiento.
Estos patrones artificiales prueban el comportamiento de la previsión, no la
precisión en un almacén real.

## Licencia

MIT. Consulta [LICENSE](LICENSE).

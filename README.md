<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/brand/on-dark.svg">
  <img src="docs/brand/on-light.svg" width="540" alt="Simulation SDK for AIVERSE ENGINE">
</picture>

**English** · [Русский](README.ru.md) · [Deutsch](README.de.md) · [Español](README.es.md) · [Français](README.fr.md) · [Português](README.pt-BR.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md)

# AIVERSE Simulation SDK

A C++20 toolkit for queueing and process experiments, shared by the AIVERSE
SDK family. It has two layers:

- **Classroom models** ([`Aiverse::Simulation`](docs/ecs-scenarios.md)): header-only with the AIVERSE ECS.
  The engine World owns each desk and warehouse aisle. Compare two warehouse staffing plans using aggregate request counts, or
  explore a single university help desk.
- **Process scenarios** (`Aiverse::SimulationScenario`, `aiverse-sim`): a JSON
  scenario format and command-line tool on top of the AIVERSE engine's
  discrete-event solver `aiverse::lib::process` (resource pools, capacity
  calendars, priorities, paired comparisons). The solver is not copied here:
  `engine.lock.json` pins the engine revision and CMake fetches those headers,
  verifying each SHA-256. Set `AIVERSE_ROOT` to an AIVERSE checkout to use it
  in place and build offline, or `-DAIVERSE_SIMULATION_WITH_PROCESS=OFF` to build
  only the classroom models.

The Simulation SDK is also an AIVERSE Studio plugin (Studio `>=4.0.0 <5.1.0`): install
**Simulation SDK** from the [catalog](https://github.com/chromealex/AIVERSE-PACKAGES/tree/main/plugins) to get
the sandboxed **Scenarios** window and the MCP tools `simulation_sdk_run`, `simulation_sdk_compare` and
`simulation_sdk_examples`. They run the same solver in WebAssembly. See [docs/studio-plugin.md](docs/studio-plugin.md).

## Run locally

Use CMake 3.20 or newer and a C++20 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/campus_demo
```

## Process scenarios

`aiverse-sim` reads scenario JSON (schema 1, the format the Hospital SDK uses)
and prints a JSON report. Times are integers in one unit of your choice; the
`Ms` suffix in field names is kept for compatibility.

```sh
./build/aiverse-sim run examples/scenarios/help_desk.json
./build/aiverse-sim compare examples/scenarios/baseline.json \
    examples/scenarios/extra_counter.json --repeats 20 --seed 7
```

`help_desk.json` is the university help desk below expressed as a scenario; it
reports the same waits (mean 2). The comparison sends 24 visitors through an
intake desk and a service counter whose capacity drops by one slot for a break.
The extra counter plan lowers mean wait by 17 units over 20 paired runs. These
are synthetic results, not forecasts.

From C++, link `Aiverse::SimulationScenario` and include
`<aiverse/simulation/scenario_json.hpp>`: `parse_text`, `parse`, `run` and
`compare`. `parse_text` rejects duplicate keys; `parse` rejects unknown fields,
non-integers and values outside the solver limits with `std::invalid_argument`.
`<aiverse/simulation/process.hpp>` exposes the solver as
`aiverse::simulation::process::lib` and converts help desk visits into a
scenario with `from_campus`. A test checks that both give identical waits.

## Warehouse staffing experiment

A 24-minute shift receives a bulk delivery in aisle A. During minutes 4–9,
six requests arrive each minute. Can extra staff prevent the aisle from
filling up? B remains balanced, C pauses service for four minutes and D sees
periodic batches. Run both scenarios after building:

```sh
./build/warehouse_demo > build/baseline.csv
./build/warehouse_demo --extra-staff > build/staffed.csv
```

| Plan | A service limit during delivery | Peak requests outside A | Minutes with requests outside A |
|---|---:|---:|---:|
| [Baseline](examples/warehouse.csv) | 3/min | 8 | 6 |
| [Extra staff](examples/warehouse_staffed.csv) | 5/min | 0 | 0 |

Only the service limit in A changes. These results describe the synthetic
scenario, not measured warehouse performance.

Include `<aiverse/simulation/warehouse.hpp>` and pass 8–60 rows of
`aiverse::simulation::warehouse::Demand` to `simulate`. Each row contains
four arrivals and four service limits in A–D order. Each aisle starts empty.
Each minute the model adds arrivals, completes up to the service limit,
then puts at most ten pending requests inside the aisle. Remaining requests
wait upstream and carry over to the next minute. No requests disappear
when an aisle fills. All counts are aggregate. No individual movement is modeled.

The returned rows expose `completed`, `queued` and `upstream`. Invalid horizons
and negative counts raise `std::invalid_argument`. Pending counts beyond the
range of `int` raise `std::overflow_error`. The two-argument
`write_csv(stream, plan)` validates the whole plan before emitting any rows.
Its Vision-compatible CSV ([schema v1](docs/csv-schema.md)) starts at minute 0 with header `minute,A,B,C,D`
and contains only the end-of-minute in-aisle queues (0–10). An aisle reading
10 may have additional requests upstream. The demo prints the upstream
summary on standard error so it stays out of the CSV.

## University help desk

The example visits start arriving at minutes 0, 2, 4 and 15. Service takes
5, 4, 3 and 2 minutes respectively. Expected output:

```text
Minutes waiting at the university help desk: 0 3 5 0
Mean: 2, longest: 5, last departure: 17
```

Try moving the third arrival from minute 4 to minute 9. Predict which waits
will change before rerunning the example.

### Help desk library contract

Link the header-only target `Aiverse::Simulation` with CMake's
`add_subdirectory`, or install the project and use
`find_package(AiverseSimulation 0.3)`, then include
`<aiverse/simulation/campus.hpp>`.
The function `aiverse::simulation::campus::simulate` takes a span of visits.
Each visit specifies arrival and service duration in whole minutes from opening.
One staff member serves students in order, preserving input order for ties.
There are no breaks or interruptions. Wait excludes service time.

Arrivals must be nonnegative and nondecreasing. Durations must be positive.
Invalid values raise `std::invalid_argument`. Departure beyond the signed
64-bit minute range raises `std::overflow_error`. An empty day returns an
empty list of waits and zero summary values.

## Aggregate aisle occupancy fixture

Run `./build/aisle_demo` to print [the sample CSV](examples/aisle_load.csv).
The independent header `<aiverse/simulation/aisle_load.hpp>` provides
`aiverse::simulation::aisle_load::at(minute)` and `write_csv(stream, minutes)`.
Each row records four synthetic counts from 0 to 10 inclusive, starting at minute 0.
The fixture repeats every 24 minutes. Use A for a gradual rise and fall, B for
a constant baseline, C for a four-minute surge and D for alternating loads.
The counts are generated directly with no individual entities or movement.
These artificial patterns test forecast behavior, not real warehouse accuracy.

## License

MIT. See [LICENSE](LICENSE).

# ECS scenarios in Simulation SDK 0.3.1

The installed classroom target uses the AIVERSE `World` header. The process
target also uses the engine's discrete-event solver. Set `AIVERSE_ROOT` to an
engine checkout for local builds. Without it CMake checks every downloaded
header against `engine.lock.json`. Turning off
`AIVERSE_SIMULATION_WITH_PROCESS` needs only `engine/core/ECS.h`.
The exported classroom target installs this dependency with its MIT notice.

## Two hosts in one World

```cpp
#include <aiverse/simulation/campus.hpp>
#include <aiverse/simulation/warehouse.hpp>
#include <aiverse/simulation/scenario_ecs.hpp>

void model(aiverse::World& world) {
    namespace sdk = aiverse::simulation;
    const auto desk = sdk::campus::open(world);
    const auto site = sdk::warehouse::open(world);
    const auto wait = sdk::campus::serve(world, desk, {0, 3});
    const auto row = sdk::warehouse::advance(world, site, {{12, 0, 0, 1}, {1, 0, 0, 1}});
    const auto plan = sdk::scenario::install(world, {50, {{1, 1}}, {{1, 0, {{1, 3}}}}});
    const auto result = sdk::scenario::run(world, plan, 7);
    (void)wait;
    (void)row;
    (void)result;
    sdk::scenario::erase(world, plan);
    sdk::warehouse::close(world, site);
    world.destroy(desk);
}
```

- A desk remembers the previous arrival and departure. Process visits in input order.
  A rejected visit does not advance the queue.
- Each warehouse owns four aisle entities. Advance once per minute for up to 60
  minutes. All four columns validate before the minute commits. The batch API
  retains its 8 to 60 minute bound. Reports and CSV rows are derived values.
- Each plan owns ordered links to job and pool entities. Edit a `JobSpec` or
  `PoolSpec` on its entity. A run reads these links, checks generation and
  ownership, and passes a temporary value to the engine solver. Compare two
  plans with `scenario::compare(world, first, second, repeats, seed)`.
  Reports and `scenario::snapshot` are exports. Editing a returned value has
  no effect on future runs. Choose the seed as part of the call.
- The model APIs also work with the existing JSON adapters. The report
  schema, integer time units, sample pairing and CSV v1 stay unchanged.
  Inputs describe synthetic scenarios.

## Save and rollback

Use `World` snapshots for standalone rewind. Release references before
structural changes and snapshot boundaries. Retain the handles in the
owning world and use `close` or `erase` for aggregate cleanup.

For an engine host include `<aiverse/simulation/native_ecs.hpp>` from a
full API 5 checkout and call `aiverse::simulation::native::register_scenarios(sim)`
once during module setup. This registers six versioned component schemas
and a staged load validator. Declare system writes explicitly. The host
decides when to submit visits and demand, and records external changes
through commands. `tests/ecs_native.cpp` shows deterministic setup, a
capacity edit, checksum comparison, save, rollback and replay.
Live jobs must fit the engine's persistent ECS payload and entity bounds.
The one-shot analytical solver does not persist in-flight event heaps.
This SDK does not convert 4.x engine saves.

No second numerical solver is introduced. ECS ownership, archive I/O,
input validation and adapter projections are control work. Existing
classroom queue rules and the engine's process scheduling are unchanged.

## Focused tests

With a full engine checkout and the SDK configured with testing enabled,
run the following from the SDK root.

```sh
cmake -S . -B "$NATIVE" -DAIVERSE_ROOT="$ENGINE" -DCMAKE_BUILD_TYPE=Release
cmake --build "$NATIVE" -j1 --target ecs_scenario_tests ecs_native_tests
ctest --test-dir "$NATIVE" -j1 --output-on-failure --no-tests=error -R '^(ecs_scenarios|ecs_native_restore)$'
```

For the floating-point engine build, use another build tree and set
`-DCMAKE_CXX_FLAGS=-DAIVERSE_NUMERIC_FLOAT=1`. Scenario durations and
arrival timestamps use integer units in both modes. Within a mode, the
tests check identical checksums after replay and restore.

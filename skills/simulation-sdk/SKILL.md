---
name: simulation-sdk
description: Run and compare queue/process scenarios (staffing, shifts, priorities) with the AIVERSE Simulation SDK from Studio MCP, the aiverse-sim CLI or C++.
---

# Simulation SDK

Discrete-event process scenarios on the AIVERSE engine solver `aiverse::lib::process`. Use it to answer "what
happens to waiting times if we add a counter / change the shift / reprioritize" on synthetic scenarios. Results
describe the model, never measured operations: say so when you report them.

## Pick the entry point

| Where you are | Use |
|---|---|
| Agent with Studio running and the Simulation SDK plugin enabled | MCP tools `simulation_sdk_run`, `simulation_sdk_compare`, `simulation_sdk_examples` |
| Shell, CI, headless MCP without Studio | `aiverse-sim run|compare` (build with CMake, see README) |
| C++ host (Hospital SDK and others) | `Aiverse::SimulationScenario`, `<aiverse/simulation/scenario_json.hpp>` |
| A person in Studio | Window → Scenarios |

All four give identical numbers for the same scenario and seed (native/WebAssembly parity is tested).
Check that the plugin runs with the `studio_plugin_runtime` MCP tool; calls fail after 60 s if Studio does not answer.

## Scenario (schema 1)

```json
{"horizonMs": 240,
 "pools": [{"id": 1, "capacity": 1},
           {"id": 2, "capacity": 2, "calendar": [{"atMs": 60, "capacity": 1}, {"atMs": 90, "capacity": 2}]}],
 "jobs": [{"id": 1, "arrivalMs": 0, "priority": 0,
           "steps": [{"pool": 1, "durationMs": 3, "jitterMs": 2}, {"pool": 2, "durationMs": 12, "jitterMs": 4}]}]}
```

Times are integers in one unit of your choice (the `Ms` suffix is historical). Unknown fields, duplicate keys,
non-integers and values outside solver limits are rejected with an error message; fix the scenario, do not retry.

## Workflow

1. `simulation_sdk_examples` → start from `baseline.json` / `extra_counter.json` instead of writing from scratch.
2. `simulation_sdk_run {scenario, seed}` → check `completed`, `queued`, `meanObservedWaitMs`, pool `utilizationPermille`
   and `maxQueue` to see where the bottleneck is.
3. Change one thing in a copy (capacity, calendar, priorities) and call
   `simulation_sdk_compare {baseline, variant, repeats: 20, seed}`. Report `meanWaitDeltaMs` with the
   `p05WaitDeltaMs…p95WaitDeltaMs` range; a range crossing 0 means no clear effect. `meanCompletedDelta` ≠ 0 means
   the horizon cut work off.
4. Keep seeds fixed when comparing iterations, so differences come from the scenario, not the randomness.

## ECS ownership in 5.0

Use one host `aiverse::World`. Open desks with `campus::open` and submit ordered
visits through `campus::serve`. Call `warehouse::advance` once per minute on
a warehouse returned by `warehouse::open`. Release the warehouse and its
aisles with `warehouse::close`. For process plans use `scenario::install`,
`scenario::run`, `scenario::compare` and `scenario::erase` from
`scenario_ecs.hpp`. Store handles, release mutable references before
copying a World, and use reports only for presentation. For a full API 5 host call
`native::register_scenarios(sim)` once in setup. Run the `ecs_scenarios` and
`ecs_native_restore` tests. See the [host example](../../docs/ecs-scenarios.md).

## Rules

- Never write a second solver; the engine owns the algorithm. Extend the scenario layer in this repository.
- Vision SDK reads `warehouse/aisle_load.csv` in CSV schema v1 (`minute,A,B,C,D`): keep it unchanged.
- Data stays synthetic: no real patient, staff or customer records in scenarios.

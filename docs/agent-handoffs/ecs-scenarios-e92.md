# E9.2 · Simulation SDK

Branch `codex/e92-simulation-ecs` starts at the confirmed default branch
`origin/codex/simulation-campus` at `639d1aaf81e6eb18a2c43836229ac250dc25e6f0`.
No open PRs or AGENTS.md in this SDK. The independent supply and network
work at `29768733799193133b63cf1a82718b179cfd53ea` stays in its own tree.
Check coexistence on an isolated copy. No changes to other SDKs.

Engine reference `08bcf4323df35bcc79960bf6eb946b77d1edd8e0`. Solver,
optimizer, validation, random and hash primitives match the existing
lock. Add the actual engine ECS header. Keep the process solver transient
and make authoritative scenario state inspectable in an existing World.

## Local result · 2026-12-17

Planning commit `e54fb427b7c70d8e0ca86106e47db0c45ee27cc8`.
Implementation `5b649a88048f26bca27d6057ef0a101a1942295a`.
The SDK remote HEAD was checked again after the implementation commit
and still points to the base above. Local only. No CI or publication.

### Scope

- `include/aiverse/simulation/{campus,warehouse,process,scenario,scenario_ecs}.hpp`
  keep queue state, aisle balances, plan order, pools and jobs on entities.
  Batch APIs create a temporary World. Solver inputs and reports are
  transient values. JSON schema 1 and Vision CSV v1 are preserved.
  The process horizon is checked before adding the final time unit.
- `include/aiverse/simulation/native_ecs.hpp` registers six versioned
  component schemas. Staged loads reject broken ownership, duplicate
  roles and invalid plans before replacing live state.
  See `tests/ecs_native.cpp`, `tests/ecs_scenarios.cpp`,
  `docs/ecs-scenarios.md` and `skills/simulation-sdk/SKILL.md`.
- `CMakeLists.txt`, `cmake/AiverseProcess.cmake`, `engine.lock.json`
  and all nine README files cover the ECS dependency. The classroom
  installation includes the engine header and matching MIT notice.
- `studio/plugin.json`, `studio/test/sandbox.mjs`,
  `tools/check_plugin_manifest.py` and `docs/studio-plugin.md` cover
  the proposed SDK 0.3.1 compatibility range. Retain the sandbox and
  existing permissions. The new upper bound supersedes the old 4.x
  range in this branch only. The API header at the pinned revision
  reports 5.0 while the engine package version is still 4.2.0.

### Local evidence

- AppleClang 17, macOS x86_64, single-job targets, warnings as errors.
  All 12 selected native CTests passed. The full engine host uses the
  same simulation, replay and ECS sources as the pin. The independent
  `LocalInputHistory.h` change is outside the tested dependency graph.
  Both snapshot modes reproduced the 18-tick run with a pending command,
  matching checksums, saved capacity, replay and no access violations.
  A truncated payload, trailing data and forged links left the live
  checksum unchanged. The final regression also checks a repeated job
  entity and a job reused as a desk. The same ecs_native_restore test
  passed separately with AIVERSE_NUMERIC_FLOAT=1 (1/1).
- All six header digests were checked against Git objects. With only
  the pinned ECS header prefilled in the cache and the process option
  off, 3/3 tests passed. A separate CMake consumer linked the locally
  installed `Aiverse::Simulation` with `find_package(AiverseSimulation 0.3)`
  and ran the classroom ECS tests. The documented host example compiled.
- Compared to the remote base, both demos and 12 CLI cases produced
  byte-identical stdout and stderr. The three examples used seeds 1,
  7 and 2147483647. Comparisons used repeats/seed 1/1, 20/7 and 100/3.
  `wasm/parity.mjs` passed 13/13, including invalid input.
- The two versions of `tools/studio-plugins/manager.py` verified the
  manifest and digest. The initial isolated fixture needed the package
  manager imports and an explicit cached Chromium executable. After
  resolving those, each real frame bootstrap (v4.2.0, shared API 5.0)
  passed 30/30 checks across English and Russian with simulated host RPC.
- Native Studio 4.2 and its own MCP server ran in a temporary profile
  with a synthetic project. Adapted the independent branch's
  `studio/test/native.py` in scratch space to use baseline and extra_counter.
  Two launches did not reach a running page. Retrying under a shorter
  temporary root reached `running`. The examples operation succeeded.
  Complete run and comparison JSON matched the CLI at seed 7 with
  20 paired runs. The test stopped both child processes.
- The locally packaged Studio ZIP was 138616 bytes with SHA-256
  `e21c0083302aeab50300472ab915d9d79afac13caafa8b00e1fac3133114b2ac`.
  Checked both entries, embedded Wasm, README links and both logo
  references. No binaries added to Git.

### Integration

`git merge-tree` with `2976873` indicated overlaps requiring resolution
in `engine.lock.json`, `include/aiverse/simulation/scenario.hpp` and
`skills/simulation-sdk/SKILL.md`. Keep one pinned ECS header and preserve
the supply fields, timetable and network report. In a disposable copy
the combined adapter installed scenarios for run_summary and both
comparison inputs. The network host registered the E9.2 schemas alongside
its own and installed the process plan. The network, native network
simulation and route closure tests passed. The first local link warned
about different macOS targets. Rechecking native integration at the
same deployment target after the validator changes passed cleanly.
This test combined source files only. Neither branch was merged.

Next, coordinate the SDK merge and reconcile the supply branch if it is
also selected for release. Recheck the combined plugin and native Studio
5 with live MCP on a matching desktop build. No such packaged 5.0 host
was available here. Windows, Linux, CI, full engine gates and release
publication were outside this run. No migration of old engine saves or
serialization of transient solver heaps is provided.

### Local Studio 5.0 integration plan

The first current-tree compile of f8e1b87 plus Studio range changes failed
in tests/ecs_native.cpp. GameModule is now a final SystemRegistration and
the virtual test host is no longer valid. Keep the existing typed callbacks
and choose the fixture base at compile time. No scenario storage changes.

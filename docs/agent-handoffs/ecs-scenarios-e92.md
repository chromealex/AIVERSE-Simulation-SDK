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

### Local E9.2 and Studio compatibility result

Integration a1711ebf5b5d3979d1307cbecae486be41b131c9 on codex/e92-studio50
combines f8e1b87ca898c7bd644c082284654c07d2c4af2f and
1aca9d7b21b07207011e439f542ad54f9cf45528. No changes to the independent
supply branch, catalog or remotes.

- studio/plugin.json, tools/check_plugin_manifest.py, docs/studio-plugin.md
  and all nine README files keep Studio >=4.0.0 <5.1.0, shared API 5.0
  with legacy sandbox support. studio/test/sandbox.mjs retains portable
  file URLs and CRLF support. The permission list remains empty.
- engine.lock.json retains published 78c8b660945627e04f0d2ea17ec678a91e88b6ba.
  Checked all six SHA-256 values against Git sources. The candidate has
  a different ECS.h. Its native host registers a concrete system.
  tests/ecs_native.cpp selects the fixture base at compile time. No
  changes to production components, registration or assertions.
- AppleClang, Debug, -g0 -Wall -Wextra -Werror, offline CMake build with
  two jobs and local JSON headers. Ninja was unavailable, so used Unix
  Makefiles. After fixing the initial host compile failure, CTest passed
  12/12 with AIVERSE_ROOT at the published pin and 12/12 at
  fb8fc269dc78b6305498776c074472bd88abe7f0. Includes restore, replay
  and access checks. Candidate and pinned CLI agreed byte for byte
  on baseline and comparison with extra_counter at seed 7, repeats 20.
- Emscripten Release on the pin, wasm/parity.mjs versus the candidate
  CLI passed 13/13 including rejection of an unknown JSON field.
  studio/test/sandbox.mjs passed all 30 checks per bootstrap in Chromium
  with simulated RPC on v4.2.0 and the candidate API 5.0.
- Packaged studio/build.mjs output via tools/package_plugin.py. Initial
  verification used a generic directory and expected bare ZIP names.
  The package uses the simulation-sdk directory. Studio manager.verify
  passed there. Scanned both ZIP entries and decoded embedded Wasm for
  private paths. Local 0.3.1 ZIP 138619 bytes, SHA-256
  0ace34f59774c0ec04f3efff8c31319c25c769eebf735129c13c30d7a07a9e90.
- Actual linked Linux ARM64 WebKitGTK 2.50.6 under Xvfb, offline two-CPU
  container, isolated temporary triggerlab copy and plugin home. Used
  a temporary adaptation of the Studio smoke harness for Linux paths
  and baseline.json plus extra_counter.json. The plugin reached running.
  simulation_sdk_examples returned both inputs. simulation_sdk_run
  and simulation_sdk_compare matched full CLI JSON, seed 7, repeats 20.
  Host source 0de4a67e522f6d867a3ba666e2b1b7960d6e98a3 plus the three
  hierarchy files in the engine handoff docs/handoff/studio-html5/gtk-effects-50.md.
  The host reports package 4.2.0 and shared API 5.0.

Next, repeat the live plugin check after the package version changes to 5.0.0.
No CI, Windows, catalog publication or final release package verification.

The Studio compatibility branch integrates 1a531c22b1e7de981c5d7fc41b14ac389f7bd2a2.
The engine pin stays at 78c8b66094 with the ECS header included in the lock.
The plugin keeps the Studio range >=4.0.0 <5.1.0. This branch is for
integration tests. No release tag or catalog archive is attached to it.

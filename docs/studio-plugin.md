# Studio plugin

The Simulation SDK ships as a sandboxed AIVERSE Studio plugin (`aiverse-studio-plugin-1`, Studio `>=4.0.0 <6.0.0`)
that adds the **Scenarios** window: edit a baseline and a variant scenario (schema 1), run the baseline, compare the
two over paired runs, see the mean wait change with its p05…p95 range and the wait of every paired run, and copy the
report. The numbers come from the same engine solver as `aiverse-sim` ([WebAssembly module](wasm.md)).

The plugin declares shared API 5.0. Studio 5 checks this minimum and sends a
version string. Legacy Studio 4.2 predates this field and sends numeric 1.
The UI uses the common sandbox operations and requests no additional permissions.
Each run constructs an isolated ECS world. No project entities are edited.

## Build

```sh
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build-wasm --target aiverse_sim_plugin_wasm
node studio/build.mjs build-wasm/aiverse_sim_plugin_wasm.mjs build-plugin
```

`python3 tools/package_plugin.py build-plugin SimulationSDK-<version>-studio.zip` packs it for the catalog
(`simulation-sdk/plugin.json` + files, fixed timestamps, prints size and SHA-256; catalog target
`aiverse-studio-plugin-1`). The AIVERSE Studio plugin manager installs that ZIP from a catalog entry.

`build-plugin/` then holds `plugin.json` ([studio/plugin.json](../studio/plugin.json) plus file hashes) and
`main.js`. A sandboxed frame receives exactly one ES module, so `main.js` contains the single-file WebAssembly module,
the [example scenarios](../examples/scenarios) and [studio/ui.js](../studio/ui.js). Edit `ui.js`, never `main.js`.

## MCP operations

While the plugin runs in Studio, agents call these as MCP tools (`contributes.ops`, Studio plugins P5a). The background
frame runs them with the same WebAssembly solver; results are the same JSON reports `aiverse-sim` prints.

| Operation | Arguments | Returns |
|---|---|---|
| `simulation_sdk_run` | `scenario` (object or JSON text), `seed` 0…2147483647 (default 1) | run report |
| `simulation_sdk_compare` | `baseline`, `variant`, `repeats` 1…100 (default 20), `seed` | compare report |
| `simulation_sdk_examples` | — | `{file name: scenario}` of the bundled examples |

Invalid input returns the parser's error. Outside a linked Studio use the `aiverse-sim` CLI. Agent guidance:
[skills/simulation-sdk/SKILL.md](../skills/simulation-sdk/SKILL.md).

## Sandbox and permissions

The window runs in Studio's opaque-origin frame (`sandbox="allow-scripts"`). It declares no permissions: it does not
read or change the project. It uses only `windows.register`, `ops.register`, `locale()` and plugin `storage` (scenario texts, seed and
run count). Controls are ordinary buttons, selects and text fields, so no InputFlow context is needed.

## Test

`node studio/test/sandbox.mjs build-plugin <AIVERSE checkout> <aiverse-sim>` takes Studio's frame document from
`apps/studio-web/src/pluginSandbox.ts`, runs the plugin in a sandboxed iframe in Chromium (English and Russian) and
checks: the window and the three operations are registered, the operations return the CLI's reports and reject
invalid input, both frames start, Run and Compare show the same numbers as the native CLI, the
paired chart has a point per run and series, and an invalid scenario shows an error. CI runs it in the `wasm` job.

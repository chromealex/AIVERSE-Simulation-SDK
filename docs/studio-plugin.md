# Studio plugin

The Simulation SDK ships as a sandboxed AIVERSE Studio plugin (`aiverse-studio-plugin-1`, Studio `>=4.1.0 <5.0.0`)
that adds the **Scenarios** window: edit a baseline and a variant scenario (schema 1), run the baseline, compare the
two over paired runs, see the mean wait change with its p05…p95 range and the wait of every paired run, and copy the
report. The numbers come from the same engine solver as `aiverse-sim` ([WebAssembly module](wasm.md)).

## Build

```sh
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build-wasm --target aiverse_sim_plugin_wasm
node studio/build.mjs build-wasm/aiverse_sim_plugin_wasm.mjs build-plugin
```

`build-plugin/` then holds `plugin.json` ([studio/plugin.json](../studio/plugin.json) plus file hashes) and
`main.js`. A sandboxed frame receives exactly one ES module, so `main.js` contains the single-file WebAssembly module,
the [example scenarios](../examples/scenarios) and [studio/ui.js](../studio/ui.js). Edit `ui.js`, never `main.js`.

## Sandbox and permissions

The window runs in Studio's opaque-origin frame (`sandbox="allow-scripts"`). It declares no permissions: it does not
read or change the project. It uses only `windows.register`, `locale()` and plugin `storage` (scenario texts, seed and
run count). Controls are ordinary buttons, selects and text fields, so no InputFlow context is needed.

## Test

`node studio/test/sandbox.mjs build-plugin <AIVERSE checkout> <aiverse-sim>` takes Studio's frame document from
`apps/studio-web/src/pluginSandbox.ts`, runs the plugin in a sandboxed iframe in Chromium (English and Russian) and
checks: the window is registered, both frames start, Run and Compare show the same numbers as the native CLI, the
paired chart has a point per run and series, and an invalid scenario shows an error. CI runs it in the `wasm` job.

# WebAssembly module

The Studio plugin runs scenarios in the browser through `aiverse_sim_wasm`, built from
[wasm/aiverse_sim_wasm.cpp](../wasm/aiverse_sim_wasm.cpp). It compiles the same headers as the
`aiverse-sim` CLI: the scenario layer and the engine solver `aiverse::lib::process` pinned by
`engine.lock.json`. There is no second solver.

```sh
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build-wasm --target aiverse_sim_wasm
```

Emscripten 6.0.13 (the version the AIVERSE web build uses). Output: `aiverse_sim_wasm.mjs` (ES module,
factory `createAiverseSim`) and `aiverse_sim_wasm.wasm`. It uses WebAssembly exceptions, so it needs a
browser or Node.js released after 2022.

## API

```js
import createAiverseSim from './aiverse_sim_wasm.mjs';
const sim = await createAiverseSim();
const run = sim.cwrap('aiverse_sim_run', 'string', ['string', 'number']);
const compare = sim.cwrap('aiverse_sim_compare', 'string', ['string', 'string', 'number', 'number']);
const ok = sim.cwrap('aiverse_sim_ok', 'number', []);
const text = run(scenarioJson, 1);           // report JSON text, or the error message
if (ok()) console.log(JSON.parse(text));
```

| Function | Arguments | Returns |
|---|---|---|
| `aiverse_sim_run` | scenario JSON text, seed | report text (`aiverse-sim run`) or error |
| `aiverse_sim_compare` | baseline JSON, variant JSON, repeats 1–100, seed | report text (`aiverse-sim compare`) or error |
| `aiverse_sim_ok` | | 1 if the last call succeeded |
| `aiverse_sim_version` | | SDK version |

Reports are the exact text the CLI prints, without its final newline.

## Parity

`node wasm/parity.mjs <aiverse_sim_wasm.mjs> <aiverse-sim> examples/scenarios [extra.json ...]` runs every example
through the native CLI and the module (three seeds per scenario, three compare settings, rejected inputs) and
requires byte-identical reports and the same accept/reject decision. CI runs it in the `wasm` job.

// Native/WebAssembly parity for the Simulation SDK (stage Q1).
// node wasm/parity.mjs <aiverse_sim_wasm.mjs> <aiverse-sim CLI> <examples/scenarios dir>
// Runs every case through the CLI and the WebAssembly module and requires byte-identical reports
// and the same accept/reject decision.
import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const [modulePath, cli, dir] = process.argv.slice(2);
const factory = (await import(pathToFileURL(resolve(modulePath)).href)).default;
const m = await factory();
const run = m.cwrap('aiverse_sim_run', 'string', ['string', 'number']);
const compare = m.cwrap('aiverse_sim_compare', 'string', ['string', 'string', 'number', 'number']);
const lastOk = m.cwrap('aiverse_sim_ok', 'number', []);

function native(args) {
  try {
    return { ok: true, text: execFileSync(cli, args, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'] }) };
  } catch (e) {
    return { ok: false, text: String(e.stderr) };
  }
}

const file = (name) => join(dir, name);
const text = (name) => readFileSync(file(name), 'utf8');
const cases = [];
for (const name of ['help_desk.json', 'baseline.json', 'extra_counter.json'])
  for (const seed of [1, 7, 2147483647])
    cases.push([`run ${name} seed ${seed}`, ['run', file(name), '--seed', String(seed)], () => run(text(name), seed)]);
for (const [repeats, seed] of [[1, 1], [20, 7], [100, 3]])
  cases.push([`compare repeats ${repeats} seed ${seed}`,
    ['compare', file('baseline.json'), file('extra_counter.json'), '--repeats', String(repeats), '--seed', String(seed)],
    () => compare(text('baseline.json'), text('extra_counter.json'), repeats, seed)]);
for (const extra of process.argv.slice(5))
  cases.push([`run ${extra}`, ['run', extra], () => run(readFileSync(extra, 'utf8'), 1)]);

let failed = 0;
for (const [label, args, wasm] of cases) {
  const a = native(args);
  const out = wasm();
  const ok = lastOk() === 1;
  const same = a.ok === ok && (!ok || a.text === out + '\n');
  console.log((same ? 'ok   ' : 'FAIL ') + label);
  if (!same) failed++;
}
console.log(failed ? `${failed} of ${cases.length} cases differ` : `all ${cases.length} cases identical`);
process.exit(failed ? 1 : 0);

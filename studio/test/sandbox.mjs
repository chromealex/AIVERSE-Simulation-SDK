// End-to-end check of the plugin entry inside Studio's real sandbox frame.
//
//   node studio/test/sandbox.mjs <dist dir> <AIVERSE checkout> <aiverse-sim CLI> [screenshot.png]
//
// Takes FRAME_BOOTSTRAP from the AIVERSE checkout (apps/studio-web/src/pluginSandbox.ts), opens it in an
// iframe with sandbox="allow-scripts" (opaque origin, as Studio does), answers the frame's RPC the way
// Studio's handler does for this plugin, then: activate registers the window; mount renders it; Run and
// Compare produce the same numbers as the native CLI; an invalid scenario shows an error.
import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
const { chromium } = createRequire(import.meta.url)('playwright'); // CI: npm i playwright; locally NODE_PATH may point at a global install

const [dist, aiverse, cli, shot] = process.argv.slice(2);
const source = readFileSync(join(aiverse, 'apps/studio-web/src/pluginSandbox.ts'), 'utf8').replaceAll('\r\n', '\n');
const bootstrap = source.match(/export const FRAME_BOOTSTRAP = `([\s\S]*?)`;\n/)[1];
const script = readFileSync(join(dist, 'main.js'), 'utf8');
const manifest = JSON.parse(readFileSync(join(dist, 'plugin.json'), 'utf8'));
// The shared API version belongs to the selected host, independent of CMake's package version.
const shared = source.includes('engineApiVersion: m.engineApiVersion');
const api = shared ? readFileSync(join(aiverse, 'engine/core/ApiVersion.h'), 'utf8')
  .match(/kApiVersionString\s*=\s*"(\d+\.\d+)"/)[1] : null;
if (shared && (manifest.minApiVersion !== '5.0' || !api.startsWith('5.')))
  throw new Error('Expected the Simulation SDK shared API 5 contract');
console.log('Studio sandbox', api || 'legacy');
const examples = join(fileURLToPath(new URL('../..', import.meta.url)), 'examples/scenarios');
const cliJson = args => JSON.parse(execFileSync(cli, args, { encoding: 'utf8' }));
const expectedRun = cliJson(['run', join(examples, 'baseline.json'), '--seed', '1']);
const expectedCompare = cliJson(['compare', join(examples, 'baseline.json'), join(examples, 'extra_counter.json'), '--repeats', '20', '--seed', '1']);

const host = `<!DOCTYPE html><html><body style="margin:0;background:#111a27">
<div id="bg" hidden></div><div id="win" style="width:1100px;height:900px"></div>
<script>
window.log = [];
const storage = new Map();
const opWaiters = new Map();
let opSeq = 0;
window.callOp = (name, args) => new Promise((resolve, reject) => {
  const { frame, token } = window.bgFrame;
  const call = ++opSeq;
  opWaiters.set(call, { resolve, reject });
  frame.contentWindow.postMessage({ type: 'aiverse-plugin-op', token, call, name, args }, '*');
});
function open(parent, mode, extra) {
  const frame = document.createElement('iframe');
  frame.setAttribute('sandbox', 'allow-scripts');
  frame.style.cssText = 'border:0;width:100%;height:100%';
  frame.srcdoc = window.BOOT;
  const token = 't' + Math.random();
  if (mode === 'background') window.bgFrame = { frame, token };
  addEventListener('message', e => {
    const m = e.data;
    if (e.source !== frame.contentWindow || !m || m.token !== token) return;
    if (m.type === 'aiverse-plugin-ready') window.log.push(mode + ':ready');
    else if (m.type === 'aiverse-plugin-error') window.log.push(mode + ':error:' + m.error);
    else if (m.type === 'aiverse-plugin-rpc') {
      let result = null, error;
      const a = m.args || {};
      if (m.op === 'window.register') { window.log.push('window.register:' + a.window); result = 1; }
      else if (m.op === 'op.register') { window.log.push('op.register:' + a.name); result = 2; }
      else if (m.op === 'op.result') {
        const w = opWaiters.get(a.call); opWaiters.delete(a.call);
        if (w) ('error' in a) ? w.resolve({ error: a.error }) : w.resolve({ result: a.result });
      }
      else if (m.op === 'storage.get') result = storage.has(a.key) ? storage.get(a.key) : null;
      else if (m.op === 'storage.set') storage.set(a.key, a.value);
      else if (m.op === 'storage.remove') storage.delete(a.key);
      else if (m.op === 'dispose') result = null;
      else error = 'Permission denied';
      frame.contentWindow.postMessage(error ? { type: 'aiverse-plugin-reply', token, id: m.id, error } : { type: 'aiverse-plugin-reply', token, id: m.id, result }, '*');
    }
  });
  frame.addEventListener('load', () => frame.contentWindow.postMessage(Object.assign({ type: 'aiverse-plugin-init', token, mode,
    apiVersion: window.API || 1, engineApiVersion: window.API || undefined,
    script: window.SCRIPT, locale: window.LOCALE, plugin: window.PLUGIN }, extra), '*'), { once: true });
  parent.appendChild(frame);
}
window.start = () => { open(document.getElementById('bg'), 'background', {}); open(document.getElementById('win'), 'window', { window: 'scenarios' }); };
</script></body></html>`;

const browser = await chromium.launch({ executablePath: process.env.PLAYWRIGHT_CHROMIUM_EXECUTABLE_PATH });
const failures = [];
const check = (ok, what) => { console.log((ok ? 'ok   ' : 'FAIL ') + what); if (!ok) failures.push(what); };
try {
  for (const locale of ['en', 'ru']) {
    const page = await browser.newPage({ viewport: { width: 1100, height: 900 }, deviceScaleFactor: shot && locale === 'ru' ? 2 : 1 });
    page.on('pageerror', e => failures.push('page error: ' + e.message));
    await page.setContent(host);
    await page.evaluate(([boot, s, p, l, version]) => { window.API = version; window.BOOT = boot; window.SCRIPT = s; window.PLUGIN = p; window.LOCALE = l; window.start(); },
      [bootstrap, script, { id: manifest.id, version: manifest.version, title: manifest.title }, locale, api]);
    await page.waitForFunction(() => window.log.filter(x => x.endsWith(':ready') || x.includes(':error:')).length >= 2, null, { timeout: 20000 });
    const log = await page.evaluate(() => window.log);
    check(log.includes('window.register:scenarios'), `${locale}: activate registers the scenarios window`);
    check(log.includes('background:ready') && log.includes('window:ready'), `${locale}: both frames ready (${log.join(', ')})`);
    for (const op of manifest.contributes.ops)
      check(log.includes('op.register:' + op.name), `${locale}: activate registers op ${op.name}`);
    const opRun = await page.evaluate(s => window.callOp('simulation_sdk_run', { scenario: JSON.parse(s), seed: 1 }),
      readFileSync(join(examples, 'baseline.json'), 'utf8'));
    check(JSON.stringify(opRun.result) === JSON.stringify(expectedRun), `${locale}: op simulation_sdk_run equals CLI report`);
    const opCompare = await page.evaluate(([a, b]) => window.callOp('simulation_sdk_compare', { baseline: a, variant: b, repeats: 20, seed: 1 }),
      [readFileSync(join(examples, 'baseline.json'), 'utf8'), readFileSync(join(examples, 'extra_counter.json'), 'utf8')]);
    check(JSON.stringify(opCompare.result) === JSON.stringify(expectedCompare), `${locale}: op simulation_sdk_compare equals CLI report`);
    const opExamples = await page.evaluate(() => window.callOp('simulation_sdk_examples', {}));
    check(opExamples.result && Object.keys(opExamples.result).length >= 3, `${locale}: op simulation_sdk_examples lists ${Object.keys(opExamples.result || {}).join(', ')}`);
    const opBad = await page.evaluate(() => window.callOp('simulation_sdk_run', { scenario: { horizonMs: 1, pools: [], jobs: [], extra: 1 } }));
    check(typeof opBad.error === 'string' && opBad.error.length > 0, `${locale}: op rejects an invalid scenario (${opBad.error})`);
    const opBadSeed = await page.evaluate(() => window.callOp('simulation_sdk_run', { scenario: '{}', seed: -1 }));
    check(/seed/.test(opBadSeed.error || ''), `${locale}: op rejects a bad seed`);
    const frame = page.frameLocator('#win iframe');
    const sandboxed = await page.evaluate(() => document.querySelector('#win iframe').getAttribute('sandbox'));
    check(sandboxed === 'allow-scripts', `${locale}: frame is sandboxed allow-scripts`);

    await frame.locator('button.primary').first().click();
    await frame.locator('.tile b').first().waitFor({ timeout: 20000 });
    const tiles = await frame.locator('.tile b').allTextContents();
    check(tiles[0] === String(expectedRun.result.completed) && tiles[2].startsWith(String(expectedRun.result.meanObservedWaitMs) + ' '),
      `${locale}: Run matches CLI (completed ${tiles[0]}, mean wait ${tiles[2]})`);

    await frame.locator('button.primary').nth(1).click();
    await frame.locator('.hero b').waitFor({ timeout: 20000 });
    const hero = (await frame.locator('.hero b').textContent()).replace('−', '-').replace('+', '');
    check(parseInt(hero, 10) === expectedCompare.meanWaitDeltaMs, `${locale}: Compare matches CLI (mean wait delta ${hero})`);
    const dots = await frame.locator('.chart circle').count();
    check(dots === 2 * expectedCompare.runs.length, `${locale}: paired chart has ${dots} dots`);
    if (shot && locale === 'ru') await page.screenshot({ path: shot });

    await frame.locator('textarea').first().fill('{"horizonMs": 10, "pools": [], "jobs": [], "extra": 1}');
    await frame.locator('button.primary').first().click();
    await frame.locator('.status.error').waitFor({ timeout: 10000 });
    check(true, `${locale}: invalid scenario shows an error`);
    await page.close();
  }
} finally {
  await browser.close();
}
console.log(failures.length ? `${failures.length} failure(s)` : 'sandbox e2e: all checks passed');
process.exit(failures.length ? 1 : 0);

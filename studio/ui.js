// Scenarios window of the Simulation SDK Studio plugin (sandboxed, aiverse-studio-plugin-1).
//
// studio/build.mjs concatenates the single-file WebAssembly module (factory `createAiverseSim`), the example
// scenarios (`EXAMPLES`) and this file into dist/main.js, the plugin's only entry. The frame is an opaque-origin
// sandbox: no files, no Studio page access; everything the window needs is inside that one module.
//
// Controls are ordinary buttons, selects and text fields (no device bindings), so no InputFlow context is involved.

const STRINGS = {
  en: {
    baseline: 'Baseline', variant: 'Variant', example: 'Example', seed: 'Seed', repeats: 'Paired runs',
    run: 'Run baseline', compare: 'Compare', running: 'Running…', ready: 'Ready', invalid: 'Invalid scenario',
    completed: 'Completed', queued: 'Still queued', meanWait: 'Mean wait', horizon: 'Horizon',
    pool: 'Pool', capacity: 'Capacity', utilization: 'Utilization', maxQueue: 'Max queue',
    meanDelta: 'mean wait change, variant minus baseline', range: 'p05…p95', completedDelta: 'completed change',
    perRun: 'Wait per paired run', runN: 'Run', copy: 'Copy report', copied: 'Copied',
    synthetic: 'Synthetic scenario: results describe the model, not measured operations.',
    units: 'units',
  },
  ru: {
    baseline: 'Базовый', variant: 'Вариант', example: 'Пример', seed: 'Seed', repeats: 'Парных прогонов',
    run: 'Запустить базовый', compare: 'Сравнить', running: 'Считаю…', ready: 'Готово', invalid: 'Ошибка в сценарии',
    completed: 'Выполнено', queued: 'Осталось в очереди', meanWait: 'Среднее ожидание', horizon: 'Горизонт',
    pool: 'Пул', capacity: 'Мощность', utilization: 'Загрузка', maxQueue: 'Макс. очередь',
    meanDelta: 'изменение среднего ожидания, вариант минус базовый', range: 'p05…p95', completedDelta: 'изменение выполненных',
    perRun: 'Ожидание в каждом парном прогоне', runN: 'Прогон', copy: 'Копировать отчёт', copied: 'Скопировано',
    synthetic: 'Синтетический сценарий: результаты описывают модель, а не измеренную работу.',
    units: 'ед.',
  },
};

const COLORS = { baseline: '#6E9BE0', variant: '#D97A3E' }; // validated for CVD on the dark Studio surface #111a27

const CSS = `
:root{color-scheme:dark}
*{box-sizing:border-box}
body{padding:12px;overflow:auto}
.sim{display:grid;gap:12px;max-width:1100px}
.bar{display:flex;flex-wrap:wrap;gap:8px;align-items:end}
.bar label{display:grid;gap:4px;font-size:11px;color:#9fb0c7}
select,input,textarea,button{font:inherit;color:#dfe6f3;background:#172335;border:1px solid #2a3a52;border-radius:6px}
select,input{height:28px;padding:0 8px}
input[type=number]{width:96px}
button{height:28px;padding:0 12px;cursor:pointer}
button.primary{background:#2d5fa8;border-color:#2d5fa8}
button:disabled{opacity:.5;cursor:default}
.editors{display:grid;grid-template-columns:1fr 1fr;gap:12px}
.editor{display:grid;gap:4px}
.editor h3{margin:0;font-size:12px;font-weight:600;display:flex;align-items:center;gap:6px}
.swatch{width:10px;height:10px;border-radius:2px;display:inline-block}
textarea{width:100%;height:220px;padding:8px;font:12px/1.4 ui-monospace,SFMono-Regular,Menlo,monospace;resize:vertical}
.status{font-size:12px;color:#9fb0c7;min-height:16px}
.status.error{color:#f08080;white-space:pre-wrap}
.tiles{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:8px}
.tile{background:#172335;border-radius:8px;padding:10px 12px}
.tile b{display:block;font-size:22px;font-weight:650}
.tile span{font-size:11px;color:#9fb0c7}
.hero b{font-size:32px}
table{border-collapse:collapse;width:100%;font-size:12px}
th,td{padding:6px 8px;text-align:right;border-bottom:1px solid #22324a}
th:first-child,td:first-child{text-align:left}
th{color:#9fb0c7;font-weight:500}
.chart{background:#172335;border-radius:8px;padding:10px 12px;position:relative}
.chart h4{margin:0 0 6px;font-size:12px;font-weight:600}
.legend{display:flex;gap:14px;font-size:11px;color:#c5d0e0;margin-bottom:4px}
.legend span{display:flex;align-items:center;gap:6px}
.tip{position:absolute;pointer-events:none;background:#0b111b;border:1px solid #2a3a52;border-radius:6px;padding:6px 8px;font-size:11px;white-space:nowrap;display:none}
.note{font-size:11px;color:#7f90a8}
@media (max-width:640px){.editors{grid-template-columns:1fr}}
`;

const el = (tag, attrs = {}, ...kids) => {
  const node = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs)) {
    if (k === 'class') node.className = v;
    else if (k.startsWith('on')) node.addEventListener(k.slice(2), v);
    else node.setAttribute(k, v);
  }
  for (const kid of kids.flat()) if (kid != null) node.append(kid);
  return node;
};
const svg = (tag, attrs = {}) => {
  const node = document.createElementNS('http://www.w3.org/2000/svg', tag);
  for (const [k, v] of Object.entries(attrs)) node.setAttribute(k, v);
  return node;
};
const pct = permille => (permille / 10).toFixed(1) + '%';
const signed = n => (n > 0 ? '+' : n < 0 ? '−' : '') + Math.abs(n);

let simPromise = null;
function simulator() {
  simPromise ??= createAiverseSim().then(m => ({
    run: m.cwrap('aiverse_sim_run', 'string', ['string', 'number']),
    compare: m.cwrap('aiverse_sim_compare', 'string', ['string', 'string', 'number', 'number']),
    ok: m.cwrap('aiverse_sim_ok', 'number', []),
    version: m.cwrap('aiverse_sim_version', 'string', []),
  }));
  return simPromise;
}

// Operations agents call as MCP tools while the plugin runs in Studio (contributes.ops in plugin.json).
const scenarioText = (value, field) => {
  if (typeof value === 'string') return value;
  if (value && typeof value === 'object') return JSON.stringify(value);
  throw new Error(field + ' must be a scenario object or its JSON text');
};
const intArg = (value, fallback, min, max, field) => {
  if (value === undefined || value === null) return fallback;
  if (!Number.isInteger(value) || value < min || value > max) throw new Error(`${field} must be an integer ${min}..${max}`);
  return value;
};
async function report(call) {
  const sim = await simulator();
  const text = call(sim);
  if (!sim.ok()) throw new Error(text);
  return JSON.parse(text);
}
export const OPS = {
  simulation_sdk_run: args => report(sim => sim.run(scenarioText(args.scenario, 'scenario'),
    intArg(args.seed, 1, 0, 2147483647, 'seed'))),
  simulation_sdk_compare: args => report(sim => sim.compare(scenarioText(args.baseline, 'baseline'),
    scenarioText(args.variant, 'variant'), intArg(args.repeats, 20, 1, 100, 'repeats'), intArg(args.seed, 1, 0, 2147483647, 'seed'))),
  simulation_sdk_examples: async () => Object.fromEntries(Object.entries(EXAMPLES).map(([name, text]) => [name, JSON.parse(text)])),
};

export async function activate(studio) {
  await studio.windows.register('scenarios');
  for (const [name, handler] of Object.entries(OPS)) await studio.ops.register(name, handler);
}

export async function mount(window, element, studio) {
  const t = STRINGS[String(studio.locale?.() ?? 'en').split('-')[0]] ?? STRINGS.en;
  document.head.append(el('style', {}, CSS));

  const load = async (key, fallback) => (await studio.storage.get(key)) ?? fallback;
  const baselineText = el('textarea', { spellcheck: 'false', 'aria-label': t.baseline });
  const variantText = el('textarea', { spellcheck: 'false', 'aria-label': t.variant });
  baselineText.value = await load('baseline', EXAMPLES['baseline.json']);
  variantText.value = await load('variant', EXAMPLES['extra_counter.json']);
  for (const [area, key] of [[baselineText, 'baseline'], [variantText, 'variant']])
    area.addEventListener('change', () => studio.storage.set(key, area.value));

  const exampleFor = target => el('select', {
    'aria-label': t.example,
    onchange: e => { if (e.target.value) { target.value = EXAMPLES[e.target.value]; target.dispatchEvent(new Event('change')); e.target.value = ''; } },
  }, el('option', { value: '' }, t.example + '…'), ...Object.keys(EXAMPLES).map(name => el('option', { value: name }, name)));

  const seed = el('input', { type: 'number', min: '0', max: '2147483647', step: '1', value: await load('seed', '1') });
  const repeats = el('input', { type: 'number', min: '1', max: '100', step: '1', value: await load('repeats', '20') });
  seed.addEventListener('change', () => studio.storage.set('seed', seed.value));
  repeats.addEventListener('change', () => studio.storage.set('repeats', repeats.value));

  const status = el('div', { class: 'status', role: 'status' });
  const results = el('div', { class: 'results', 'aria-live': 'polite' });
  let lastReport = '';
  const copy = el('button', { disabled: 'true', onclick: async () => {
    try { await navigator.clipboard.writeText(lastReport); status.textContent = t.copied; } catch { status.textContent = lastReport ? '' : status.textContent; }
  } }, t.copy);
  const runButton = el('button', { class: 'primary', onclick: () => go('run') }, t.run);
  const compareButton = el('button', { class: 'primary', onclick: () => go('compare') }, t.compare);

  async function go(kind) {
    runButton.disabled = compareButton.disabled = true;
    status.className = 'status';
    status.textContent = t.running;
    try {
      const sim = await simulator();
      const s = Math.max(0, Math.min(2147483647, Math.trunc(Number(seed.value) || 0)));
      const r = Math.max(1, Math.min(100, Math.trunc(Number(repeats.value) || 20)));
      const text = kind === 'run' ? sim.run(baselineText.value, s) : sim.compare(baselineText.value, variantText.value, r, s);
      if (!sim.ok()) {
        status.className = 'status error';
        status.textContent = t.invalid + ': ' + text;
        return;
      }
      lastReport = text;
      copy.removeAttribute('disabled');
      const report = JSON.parse(text);
      results.replaceChildren(kind === 'run' ? runView(report, t) : compareView(report, t));
      status.textContent = t.ready + ' · Simulation SDK ' + sim.version();
    } catch (e) {
      status.className = 'status error';
      status.textContent = String(e && e.message ? e.message : e);
    } finally {
      runButton.disabled = compareButton.disabled = false;
    }
  }

  const editor = (title, color, area) => el('div', { class: 'editor' },
    el('h3', {}, el('span', { class: 'swatch', style: 'background:' + color }), title, exampleFor(area)), area);

  element.append(el('div', { class: 'sim' },
    el('div', { class: 'bar' },
      el('label', {}, t.seed, seed), el('label', {}, t.repeats, repeats), runButton, compareButton, copy),
    el('div', { class: 'editors' },
      editor(t.baseline, COLORS.baseline, baselineText), editor(t.variant, COLORS.variant, variantText)),
    status, results, el('p', { class: 'note' }, t.synthetic)));
}

function runView(report, t) {
  const r = report.result;
  const tile = (value, label) => el('div', { class: 'tile' }, el('b', {}, String(value)), el('span', {}, label));
  return el('div', { class: 'sim' },
    el('div', { class: 'tiles' },
      tile(r.completed, t.completed), tile(r.queued, t.queued),
      tile(r.meanObservedWaitMs + ' ' + t.units, t.meanWait), tile(report.horizonMs + ' ' + t.units, t.horizon)),
    el('table', {},
      el('thead', {}, el('tr', {}, ...[t.pool, t.capacity, t.utilization, t.maxQueue].map(h => el('th', {}, h)))),
      el('tbody', {}, ...r.pools.map(p => el('tr', {},
        el('td', {}, '#' + p.id), el('td', {}, String(p.capacity)),
        el('td', {}, pct(p.utilizationPermille)), el('td', {}, String(p.maxQueue)))))));
}

function compareView(report, t) {
  const hero = el('div', { class: 'tile hero' },
    el('b', {}, signed(report.meanWaitDeltaMs) + ' ' + t.units),
    el('span', {}, t.meanDelta + ' · ' + t.range + ': ' + signed(report.p05WaitDeltaMs) + '…' + signed(report.p95WaitDeltaMs)));
  const done = el('div', { class: 'tile' }, el('b', {}, signed(report.meanCompletedDelta)), el('span', {}, t.completedDelta));
  return el('div', { class: 'sim' }, el('div', { class: 'tiles' }, hero, done), pairedChart(report.runs, t));
}

// Paired dot chart: one column per run, baseline and variant wait joined by a thin rule.
function pairedChart(runs, t) {
  const W = Math.max(480, Math.min(1080, (document.body.clientWidth || 720) - 48)), H = 220, L = 40, R = 12, T = 10, B = 28;
  const max = Math.max(1, ...runs.flatMap(r => [r.baselineWaitMs, r.variantWaitMs]));
  const step = niceStep(max);
  const top = Math.ceil(max / step) * step;
  const x = i => L + (runs.length === 1 ? (W - L - R) / 2 : (i * (W - L - R)) / (runs.length - 1));
  const y = v => T + (H - T - B) * (1 - v / top);
  const chart = svg('svg', { viewBox: `0 0 ${W} ${H}`, width: W, height: H, role: 'img', 'aria-label': t.perRun });
  for (let v = 0; v <= top; v += step) {
    chart.append(svg('line', { x1: L, x2: W - R, y1: y(v), y2: y(v), stroke: '#dfe6f3', 'stroke-opacity': v ? 0.08 : 0.3 }));
    const label = svg('text', { x: L - 6, y: y(v) + 4, 'text-anchor': 'end', fill: '#9fb0c7', 'font-size': 11 });
    label.textContent = String(v);
    chart.append(label);
  }
  const box = el('div', { class: 'chart' });
  const tip = el('div', { class: 'tip' });
  runs.forEach((r, i) => {
    const g = svg('g');
    g.append(svg('line', { x1: x(i), x2: x(i), y1: y(r.baselineWaitMs), y2: y(r.variantWaitMs), stroke: '#dfe6f3', 'stroke-opacity': 0.25, 'stroke-width': 2 }));
    for (const [key, value] of [['baseline', r.baselineWaitMs], ['variant', r.variantWaitMs]])
      g.append(svg('circle', { cx: x(i), cy: y(value), r: 4.5, fill: COLORS[key], stroke: '#172335', 'stroke-width': 2 }));
    const hit = svg('rect', { x: x(i) - 12, y: T, width: 24, height: H - T - B, fill: 'transparent' });
    hit.addEventListener('mouseenter', () => {
      tip.textContent = `${t.runN} ${i + 1}: ${t.baseline} ${r.baselineWaitMs} · ${t.variant} ${r.variantWaitMs}`;
      tip.style.display = 'block';
      tip.style.left = Math.min(x(i) + 12, W - 220) + 'px';
      tip.style.top = '28px';
    });
    hit.addEventListener('mouseleave', () => { tip.style.display = 'none'; });
    g.append(hit);
    chart.append(g);
    if (runs.length <= 25 || i % 5 === 4 || i === 0) {
      const label = svg('text', { x: x(i), y: H - 10, 'text-anchor': 'middle', fill: '#9fb0c7', 'font-size': 10 });
      label.textContent = String(i + 1);
      chart.append(label);
    }
  });
  const legend = el('div', { class: 'legend' },
    el('span', {}, el('i', { class: 'swatch', style: 'background:' + COLORS.baseline }), t.baseline),
    el('span', {}, el('i', { class: 'swatch', style: 'background:' + COLORS.variant }), t.variant));
  box.append(el('h4', {}, t.perRun + ' (' + t.units + ')'), legend, chart, tip);
  return box;
}

function niceStep(max) {
  const raw = max / 4;
  const p = 10 ** Math.floor(Math.log10(raw));
  return [1, 2, 5, 10].map(m => m * p).find(s => s >= raw);
}

import { useSyncExternalStore } from 'react';
import { PARAMS, PARAM_IDS } from './params';
import { onParamChange, registerStateGetter, subscribeHost } from './bridge';

// ── Parâmetros ────────────────────────────────────────────────────
const clamp = (v: number, a: number, b: number) => Math.min(b, Math.max(a, v));

function quantize(id: string, raw: number): number {
  const p = PARAMS[id];
  let v = clamp(raw, p.min, p.max);
  if (p.step) v = clamp(p.min + Math.round((v - p.min) / p.step) * p.step, p.min, p.max);
  return Math.round(v * 1e6) / 1e6;
}

const values: Record<string, number> = {};
for (const id of PARAM_IDS) values[id] = PARAMS[id].def;

const paramListeners = new Set<() => void>();
const subscribeParams = (l: () => void) => {
  paramListeners.add(l);
  return () => {
    paramListeners.delete(l);
  };
};

export const getParam = (id: string) => values[id];
export const useParam = (id: string) => useSyncExternalStore(subscribeParams, () => values[id]);

interface SetOpts {
  /** veio do host: não ecoa de volta e não suja o preset */
  fromHost?: boolean;
  /** não marca o preset como alterado (usado ao carregar preset) */
  keepClean?: boolean;
}

export function setParam(id: string, raw: number, opts: SetOpts = {}) {
  const p = PARAMS[id];
  if (!p) {
    console.warn(`[nectar] parâmetro desconhecido: ${id}`);
    return;
  }
  const v = quantize(id, raw);
  if (values[id] === v) return;
  values[id] = v;
  paramListeners.forEach((l) => l());
  if (!opts.fromHost) onParamChange(id, v);
  if (!opts.fromHost && !opts.keepClean && !meta.dirty) setMeta({ dirty: true });
}

export const resetParam = (id: string) => setParam(id, PARAMS[id].def);

subscribeHost((id, v) => setParam(id, v, { fromHost: true }));
registerStateGetter(() => ({ ...values }));

// ── Presets ───────────────────────────────────────────────────────
export interface Preset {
  name: string;
  values: Record<string, number>;
  factory?: boolean;
}
export interface Meta {
  presets: Preset[];
  current: string;
  dirty: boolean;
}

const FACTORY: Preset[] = [
  { name: 'Init', factory: true, values: {} },
  {
    name: 'Rain Love',
    factory: true,
    values: {
      'amp.select': 0, 'amp1.gain': 3.5, 'amp1.reverb': 4.2,
      'pedal.coconut.on': 1, 'pedal.coconut.comp': 4,
      'pedal.cassette.on': 1, 'pedal.cassette.depth': 3,
      'pedal.2am.on': 1, 'pedal.2am.time': 5.5, 'pedal.2am.space': 6.5, 'pedal.2am.repeat': 3.5,
    },
  },
  {
    name: 'Midwest Crunch',
    factory: true,
    values: {
      'amp.select': 1, 'amp2.gain': 6.5, 'amp2.mode': 1, 'amp2.mid': 6,
      'pedal.yuzu.on': 1, 'pedal.yuzu.gain': 5.5, 'pedal.yuzu.tone': 6,
      'pedal.solstice.on': 1, 'pedal.solstice.bloom': 3,
    },
  },
  {
    name: 'Night Drive',
    factory: true,
    values: {
      'amp.select': 2, 'amp3.gain1': 6, 'amp3.gain2': 7, 'amp3.reverb': 5.5,
      'pedal.dragonfruit.on': 1, 'pedal.dragonfruit.drive': 6.5,
      'pedal.2am.on': 1, 'pedal.2am.repeat': 5,
    },
  },
];

const LS_KEY = 'nectar.userPresets.v1';

function loadUserPresets(): Preset[] {
  try {
    const raw = localStorage.getItem(LS_KEY);
    if (!raw) return [];
    const arr = JSON.parse(raw);
    return Array.isArray(arr) ? arr.filter((p) => p && typeof p.name === 'string' && p.values) : [];
  } catch {
    return [];
  }
}

function persistUserPresets() {
  try {
    localStorage.setItem(LS_KEY, JSON.stringify(meta.presets.filter((p) => !p.factory)));
  } catch {
    /* WebView sem localStorage: ignora */
  }
}

let meta: Meta = { presets: [...FACTORY, ...loadUserPresets()], current: 'Rain Love', dirty: false };
const metaListeners = new Set<() => void>();
function setMeta(patch: Partial<Meta>) {
  meta = { ...meta, ...patch };
  metaListeners.forEach((l) => l());
}
const subscribeMeta = (l: () => void) => {
  metaListeners.add(l);
  return () => {
    metaListeners.delete(l);
  };
};
export const useMeta = () => useSyncExternalStore(subscribeMeta, () => meta);

// estado inicial = preset "Rain Love" (sem emitir ao host)
for (const [id, v] of Object.entries(FACTORY[1].values)) if (PARAMS[id]) values[id] = quantize(id, v);

function snapshot(): Record<string, number> {
  const o: Record<string, number> = {};
  for (const id of PARAM_IDS) if (PARAMS[id].preset !== false) o[id] = values[id];
  return o;
}

export function loadPreset(name: string) {
  const p = meta.presets.find((x) => x.name === name);
  if (!p) return;
  for (const id of PARAM_IDS) {
    if (PARAMS[id].preset === false) continue;
    setParam(id, p.values[id] ?? PARAMS[id].def, { keepClean: true });
  }
  setMeta({ current: name, dirty: false });
}

export function stepPreset(dir: 1 | -1) {
  const i = meta.presets.findIndex((p) => p.name === meta.current);
  const n = meta.presets.length;
  loadPreset(meta.presets[(i + dir + n) % n].name);
}

export const isFactory = (name: string) => !!meta.presets.find((p) => p.name === name)?.factory;

/** Salva por cima do preset atual. Retorna false se o atual é de fábrica (use "Save As"). */
export function savePreset(): boolean {
  const p = meta.presets.find((x) => x.name === meta.current);
  if (!p || p.factory) return false;
  setMeta({ presets: meta.presets.map((x) => (x === p ? { ...x, values: snapshot() } : x)), dirty: false });
  persistUserPresets();
  return true;
}

export function savePresetAs(rawName: string): string | null {
  let name = rawName.trim();
  if (!name) return null;
  if (isFactory(name)) name = `${name} (user)`;
  const others = meta.presets.filter((p) => p.name !== name);
  setMeta({ presets: [...others, { name, values: snapshot() }], current: name, dirty: false });
  persistUserPresets();
  return name;
}

export function deleteCurrentPreset() {
  const p = meta.presets.find((x) => x.name === meta.current);
  if (!p || p.factory) return;
  setMeta({ presets: meta.presets.filter((x) => x !== p) });
  persistUserPresets();
  loadPreset('Init');
}

export function resetAll() {
  for (const id of PARAM_IDS) setParam(id, PARAMS[id].def, { keepClean: true });
  setMeta({ current: 'Init', dirty: false });
}

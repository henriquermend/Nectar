/**
 * Definição de TODOS os parâmetros da suíte. Os ids são o contrato com o motor de áudio.
 * Para adicionar um controle novo: declare o parâmetro aqui e use <Knob id="..."/> na UI.
 */
export interface ParamDef {
  id: string;
  label: string;
  min: number;
  max: number;
  def: number;
  step?: number;
  unit?: string;
  decimals?: number;
  signed?: boolean;
  /** false = não entra em presets (transporte, MIDI, tempo) */
  preset?: boolean;
}

export const PARAM_LIST: ParamDef[] = [];
export const PARAMS: Record<string, ParamDef> = {};

const add = (p: ParamDef) => {
  PARAM_LIST.push(p);
  PARAMS[p.id] = p;
};
const knob10 = (id: string, label: string, def = 5) =>
  add({ id, label, min: 0, max: 10, def, decimals: 1 });
const sw = (id: string, label: string, def = 0, preset = true) =>
  add({ id, label, min: 0, max: 1, def, step: 1, decimals: 0, preset });

// ── Globais (moldura) ─────────────────────────────────────────────
add({ id: 'input.gain', label: 'Input', min: -24, max: 24, def: 0, unit: 'dB', decimals: 1 });
add({ id: 'gate.threshold', label: 'Gate', min: -96, max: 0, def: -60, unit: 'dB', decimals: 1 });
sw('gate.on', 'Gate On', 1);
add({ id: 'transpose', label: 'Transpose', min: -12, max: 12, def: 0, step: 1, unit: 'st', decimals: 0, signed: true });
sw('doubler.on', 'Doubler On', 0);
add({ id: 'doubler.time', label: 'Doubler', min: 0, max: 20, def: 6, unit: 'ms', decimals: 2 });
add({ id: 'output.gain', label: 'Output', min: -24, max: 12, def: 0, unit: 'dB', decimals: 1 });
add({ id: 'tempo.bpm', label: 'BPM', min: 40, max: 240, def: 120, decimals: 1, preset: false });
sw('metronome.on', 'Metronome', 0, false);
sw('midi.on', 'MIDI', 1, false);
add({ id: 'amp.select', label: 'Amp', min: 0, max: 2, def: 0, step: 1, decimals: 0 });

// ── Amps ──────────────────────────────────────────────────────────
for (const [k, l] of [['gain', 'Gain'], ['bass', 'Bass'], ['mid', 'Mid'], ['treble', 'Treble'], ['reverb', 'Reverb'], ['master', 'Master']] as const)
  knob10(`amp1.${k}`, l);

knob10('amp2.gain', 'Gain');
add({ id: 'amp2.mode', label: 'CH/Mode', min: 0, max: 1, def: 0, step: 1, decimals: 0 });
for (const [k, l] of [['bass', 'Bass'], ['mid', 'Mid'], ['treble', 'Treble'], ['master', 'Master']] as const)
  knob10(`amp2.${k}`, l);

for (const [k, l] of [['gain1', 'Gain 1'], ['gain2', 'Gain 2'], ['bass', 'Bass'], ['mid', 'Mid'], ['treble', 'Treble'], ['reverb', 'Reverb'], ['master', 'Master']] as const)
  knob10(`amp3.${k}`, l);

// ── Pedais ────────────────────────────────────────────────────────
// pré-amp
sw('pedal.coconut.on', 'Coconut');
knob10('pedal.coconut.comp', 'Comp');
knob10('pedal.coconut.blend', 'Blend', 10);
knob10('pedal.coconut.level', 'Level');
sw('pedal.yuzu.on', 'Yuzu');
knob10('pedal.yuzu.gain', 'Gain');
knob10('pedal.yuzu.tone', 'Tone');
knob10('pedal.yuzu.vol', 'Vol');
sw('pedal.dragonfruit.on', 'Dragon Fruit');
knob10('pedal.dragonfruit.drive', 'Drive');
knob10('pedal.dragonfruit.clarity', 'Clarity');
knob10('pedal.dragonfruit.out', 'Out');
// pós-amp
sw('pedal.cassette.on', 'Cassette');
knob10('pedal.cassette.rate', 'Rate');
knob10('pedal.cassette.depth', 'Depth');
knob10('pedal.cassette.warp', 'Warp', 3);
sw('pedal.solstice.on', 'Solstice');
knob10('pedal.solstice.bloom', 'Bloom');
knob10('pedal.solstice.reverse', 'Reverse');
knob10('pedal.solstice.decay', 'Decay');
sw('pedal.2am.on', '2AM');
knob10('pedal.2am.time', 'Time');
knob10('pedal.2am.space', 'Space');
knob10('pedal.2am.repeat', 'Repeat');

// ── Cab / Mic (posição normalizada 0..1 sobre o gabinete) ─────────
add({ id: 'cab.mic1.x', label: 'Mic 1 X', min: 0, max: 1, def: 0.45, decimals: 2 });
add({ id: 'cab.mic1.y', label: 'Mic 1 Y', min: 0, max: 1, def: 0.42, decimals: 2 });
add({ id: 'cab.mic2.x', label: 'Mic 2 X', min: 0, max: 1, def: 0.62, decimals: 2 });
add({ id: 'cab.mic2.y', label: 'Mic 2 Y', min: 0, max: 1, def: 0.6, decimals: 2 });

// ── EQ gráfico 9 bandas ───────────────────────────────────────────
export const EQ_FREQS = ['63', '125', '250', '500', '1k', '2k', '4k', '8k', '16k'];
EQ_FREQS.forEach((f, i) =>
  add({ id: `eq.band${i}`, label: `EQ ${f}`, min: -12, max: 12, def: 0, unit: 'dB', decimals: 1, signed: true }), 
);
add({ id: 'eq.hpf', label: 'HPF', min: 20, max: 500, def: 20, unit: 'Hz', decimals: 0 });
add({ id: 'eq.lpf', label: 'LPF', min: 2000, max: 20000, def: 20000, unit: 'Hz', decimals: 0 });

export const PARAM_IDS = PARAM_LIST.map((p) => p.id);

export function formatValue(p: ParamDef, v: number): string {
  const s = v.toFixed(p.decimals ?? 1);
  const signed = p.signed && v > 0 ? `+${s}` : s;
  return p.unit ? `${signed} ${p.unit}` : signed;
}

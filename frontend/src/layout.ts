import type { SyntheticEvent } from 'react';
import type { KnobVariant } from './components/Knob';

/** Caminho de um asset em /public/assets (funciona com base './' em WebView). */
export const asset = (name: string) => `${import.meta.env.BASE_URL}assets/${name}`;

export const DEFAULT_CAB_SRC = asset('cab-clean.png');
export const DEFAULT_CAB_FRONT_SRC = asset('cab-front.png');

/** Aplica fallback seguro em <img> caso o asset específico ainda não exista. */
export function onImageFallback(fallbackSrc?: string) {
  return (e: SyntheticEvent<HTMLImageElement>) => {
    const img = e.currentTarget;
    if (fallbackSrc && !img.dataset.fallbackApplied) {
      img.dataset.fallbackApplied = '1';
      img.src = fallbackSrc;
      return;
    }
    img.style.visibility = 'hidden';
  };
}

export type Screen = 'pre' | 'amp' | 'cab' | 'post' | 'eq';

export const SCREENS: { id: Screen; title: string }[] = [
  { id: 'pre', title: 'Pedais pré-amp' },
  { id: 'amp', title: 'Amplificador' },
  { id: 'cab', title: 'Cab / Mic' },
  { id: 'post', title: 'Pedais pós-amp' },
  { id: 'eq', title: 'EQ' },
];

export const spread = (n: number, from: number, to: number) =>
  Array.from({ length: n }, (_, i) => (n === 1 ? (from + to) / 2 : from + ((to - from) * i) / (n - 1)));

// ── Amps ──────────────────────────────────────────────────────────
// Posições dos controles são % da imagem do cabeçote. Ajuste aqui quando trocar o PNG.
export type AmpControl =
  | { kind: 'knob'; param: string; label: string }
  | { kind: 'switch'; param: string; label: string; options: string[] };

export type AmpKey = 'clean' | 'crunch' | 'night';

export interface AmpSpec {
  id: string;
  key: AmpKey;
  name: string;
  mode: string;
  headSrc: string;
  cabSrc: string;
  cabFrontSrc: string;
  variant: KnobVariant;
  ink: string; // cor dos rótulos
  led: string;
  color: string; // cor do ícone ativo
  icon: 'drop' | 'bolt' | 'moon';
  controls: AmpControl[];
  /** faixa horizontal (%) onde os controles são distribuídos */
  from: number;
  to: number;
  /** linha vertical (%) dos controles */
  y: number;
}

const k = (id: string, param: string, label: string): AmpControl => ({ kind: 'knob', param: `${id}.${param}`, label });

export const AMPS: AmpSpec[] = [
  {
    id: 'amp1', key: 'clean', name: 'Clean', mode: 'Clean',
    headSrc: asset('amp-clean.png'), cabSrc: asset('cab-clean.png'), cabFrontSrc: asset('cab-clean-front.png'),
    variant: 'silver', ink: '#3a4553', led: '#ff7a59', color: '#8fc4e8', icon: 'drop', from: 30, to: 77, y: 81,
    controls: [k('amp1', 'gain', 'GAIN'), k('amp1', 'bass', 'BASS'), k('amp1', 'mid', 'MID'),
      k('amp1', 'treble', 'TREBLE'), k('amp1', 'reverb', 'REVERB'), k('amp1', 'master', 'MASTER')],
  },
  {
    id: 'amp2', key: 'crunch', name: 'Crunch', mode: 'Crunch',
    headSrc: asset('amp-crunch.png'), cabSrc: asset('cab-crunch.png'), cabFrontSrc: asset('cab-crunch-front.png'),
    variant: 'cream', ink: '#5b4f2e', led: '#ff8a3d', color: '#f1dc8a', icon: 'bolt', from: 30, to: 77, y: 81,
    controls: [k('amp2', 'gain', 'GAIN'),
      { kind: 'switch', param: 'amp2.mode', label: 'CH/MODE', options: ['CH1', 'CH2'] },
      k('amp2', 'bass', 'BASS'), k('amp2', 'mid', 'MID'), k('amp2', 'treble', 'TREBLE'), k('amp2', 'master', 'MASTER')],
  },
  {
    id: 'amp3', key: 'night', name: 'Night', mode: 'Night / Lead',
    headSrc: asset('amp-night.png'), cabSrc: asset('cab-night.png'), cabFrontSrc: asset('cab-night-front.png'),
    variant: 'black', ink: '#cbc6e8', led: '#b79cff', color: '#b9a7ff', icon: 'moon', from: 29, to: 78, y: 81,
    controls: [k('amp3', 'gain1', 'GAIN 1'), k('amp3', 'gain2', 'GAIN 2'), k('amp3', 'bass', 'BASS'),
      k('amp3', 'mid', 'MID'), k('amp3', 'treble', 'TREBLE'), k('amp3', 'reverb', 'REVERB'), k('amp3', 'master', 'MASTER')],
  },
];

export const clampAmpIndex = (index: number) => Math.min(AMPS.length - 1, Math.max(0, Math.round(index)));

export function getActiveAmp(ampSelect: number): AmpSpec {
  return AMPS[clampAmpIndex(ampSelect)];
}

/** Resolve o gabinete ativo pelo amp selecionado, respeitando override manual se informado. */
export function getAmpCab(ampSelect: number, cabOverride?: number | null) {
  const amp = getActiveAmp(ampSelect);
  const hasOverride = typeof cabOverride === 'number' && Number.isFinite(cabOverride);
  const cabOwner = hasOverride ? getActiveAmp(cabOverride) : amp;
  return {
    amp,
    cabSrc: cabOwner.cabSrc || DEFAULT_CAB_SRC,
    cabFrontSrc: cabOwner.cabFrontSrc || DEFAULT_CAB_FRONT_SRC,
  };
}

// ── Pedais ────────────────────────────────────────────────────────
export interface PedalSpec {
  key: string; // usado em pedal.<key>.<param>
  name: string;
  kind: string;
  image: string;
  accent: string; // cor de fundo (fallback se o PNG não carregar)
  ink: string; // cor dos rótulos
  led: string;
  knobs: { param: string; label: string }[];
}

export const PRE_PEDALS: PedalSpec[] = [
  { key: 'coconut', name: 'Coconut', kind: 'Compressor', image: 'pedal-coconut.png', accent: '#a9d3e8', ink: '#1f4f73', led: '#5b86ff',
    knobs: [{ param: 'comp', label: 'COMP' }, { param: 'blend', label: 'BLEND' }, { param: 'level', label: 'LEVEL' }] },
  { key: 'yuzu', name: 'Yuzu', kind: 'Overdrive leve', image: 'pedal-yuzu.png', accent: '#f5cc66', ink: '#7a4f00', led: '#ff9d2e',
    knobs: [{ param: 'gain', label: 'GAIN' }, { param: 'tone', label: 'TONE' }, { param: 'vol', label: 'VOL' }] },
  { key: 'dragonfruit', name: 'Dragon Fruit', kind: 'Drive / Fuzz', image: 'pedal-dragonfruit.png', accent: '#ef8fae', ink: '#7b1f42', led: '#ff3d66',
    knobs: [{ param: 'drive', label: 'DRIVE' }, { param: 'clarity', label: 'CLARITY' }, { param: 'out', label: 'OUT' }] },
];

export const POST_PEDALS: PedalSpec[] = [
  { key: 'cassette', name: 'Cassette', kind: 'Chorus / Vibrato Lo-Fi', image: 'pedal-cassette.png', accent: '#bda6e0', ink: '#43286d', led: '#b383ff',
    knobs: [{ param: 'rate', label: 'RATE' }, { param: 'depth', label: 'DEPTH' }, { param: 'warp', label: 'WARP' }] },
  { key: 'solstice', name: 'Solstice', kind: 'Swell / Reverse', image: 'pedal-capo.png', accent: '#e58a5a', ink: '#6e2d0f', led: '#ffa42e',
    knobs: [{ param: 'bloom', label: 'BLOOM' }, { param: 'reverse', label: 'REVERSE' }, { param: 'decay', label: 'DECAY' }] },
  { key: '2am', name: '2AM', kind: 'Delay / Reverb', image: 'pedal-2am.png', accent: '#4b4b8f', ink: '#d7d9ff', led: '#8f8bff',
    knobs: [{ param: 'time', label: 'TIME' }, { param: 'space', label: 'SPACE' }, { param: 'repeat', label: 'REPEAT' }] },
];

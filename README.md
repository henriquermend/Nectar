# Nectar — UI (React + TypeScript + Vite)

Somente frontend, sem DSP. `npm install && npm run dev` (ou `npm run build`, com `base: './'` para WebView JUCE/Tauri).

## Estrutura
- `src/params.ts` — **todos os parâmetros** (id, faixa, padrão, unidade). É o contrato com o motor de áudio.
- `src/store.ts` — estado dos parâmetros + presets (factory + usuário em `localStorage`).
- `src/bridge.ts` — ponte com o back-end (veja abaixo).
- `src/layout.ts` — amps, pedais e **posição dos knobs (em % da imagem)**.
- `src/components/` — `Knob`, `Footswitch`, `Toggle`, `MiniSwitch`, barras superior/inferior, modais.
- `src/screens/` — Amp, Pedais (pré/pós), Cab/Mic, EQ.
- `public/assets/` — PNGs **placeholder** gerados; troque pelos seus (mesmos nomes).

## Assets (troque pelos finais)
`amp-clean.png`, `amp-crunch.png`, `amp-night.png` (cabeçotes, proporção ~2.3:1) · `cab.png` (gabinete da tela de amp) ·
`cab-front.png` (visão frontal, proporção 7:6; o cone do alto-falante é desenhado por cima) ·
`pedal-coconut|yuzu|dragonfruit|cassette|capo|2am.png` (proporção ~215:440).
Se o novo PNG tiver knobs em outras posições, ajuste `from/to/y` em `AMPS` (`src/layout.ts`) e `KNOB_X` em `PedalScreen.tsx`.

## Interação
Arrastar knob na vertical (Shift = fino) · roda do mouse · duplo clique = valor padrão · setas/Home/End no teclado ·
footswitch liga/desliga com LED · mics arrastáveis · EQ com sliders arrastáveis (duplo clique = 0 dB).

## Bridge
```ts
// UI -> host (chamado a cada movimento)           src/bridge.ts
onParamChange(paramId, value)       // ex.: onParamChange('amp1.gain', 6.5)
// host -> UI
window.nectar.setParamFromHost('amp1.gain', 7)     // não ecoa de volta ao host
window.nectar.getState()                           // { [paramId]: value } completo
window.nectar.setTransport(msg => ...)             // seu canal nativo (senão: auto-detecta JUCE 8 / Tauri v2 / WebView2 / wry)
```
Também dispara os eventos `nectar:param-change` e `nectar:param-from-host` em `window`.

### IDs de parâmetros
- Globais: `input.gain` `gate.threshold` `gate.on` `transpose` `doubler.on` `doubler.time` `output.gain` `tempo.bpm` `metronome.on` `midi.on` `amp.select` (0..2)
- Amp 1: `amp1.{gain,bass,mid,treble,reverb,master}` · Amp 2: `amp2.{gain,mode,bass,mid,treble,master}` · Amp 3: `amp3.{gain1,gain2,bass,mid,treble,reverb,master}`
- Pedais: `pedal.coconut.{on,comp,blend,level}` `pedal.yuzu.{on,gain,tone,vol}` `pedal.dragonfruit.{on,drive,clarity,out}` `pedal.cassette.{on,rate,depth,warp}` `pedal.capo.{on,voices,track,mix}` `pedal.2am.{on,time,space,repeat}`
- Cab: `cab.mic1.{x,y}` `cab.mic2.{x,y}` (0..1 sobre o gabinete) · EQ: `eq.band0..band8` (63 Hz … 16 kHz, ±12 dB)

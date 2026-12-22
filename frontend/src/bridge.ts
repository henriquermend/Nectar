/**
 * Ponte UI <-> motor de áudio (C++/JUCE, Tauri, WebView2...).
 *
 * UI -> host:  onParamChange(paramId, value)    (chamada a cada movimento de controle)
 * host -> UI:  setParamFromHost(paramId, value) (também em window.nectar.setParamFromHost)
 * host -> UI:  setTunerFromHost(payload)        (também em window.nectar.setTunerFromHost)
 *
 * Os valores são sempre os "reais" do parâmetro (dB, 0..10, 0/1...), conforme src/params.ts.
 */

export type ParamListener = (paramId: string, value: number) => void;
export type ParamMessage = { type: 'param'; id: string; value: number };
export type Transport = (msg: ParamMessage) => void;

export type TunerPayload = {
  hasSignal: boolean;
  locked: boolean;
  hz: number;
  cents: number;
  midiNote: number;
  note: string;
  octave: number;
};

export type TunerListener = (payload: TunerPayload) => void;

const hostListeners = new Set<ParamListener>();
const tunerListeners = new Set<TunerListener>();
let transport: Transport | null = null;
let stateGetter: (() => Record<string, number>) | null = null;
let logging = true;

/** Registre o seu canal nativo. Sem isso, tenta auto-detectar JUCE / Tauri / WebView2. */
export function setTransport(t: Transport | null) {
  transport = t;
}

export function setBridgeLogging(on: boolean) {
  logging = on;
}

/** Usado pelo store para que o host possa ler o estado completo (window.nectar.getState()). */
export function registerStateGetter(fn: () => Record<string, number>) {
  stateGetter = fn;
}

/** Chamada pela UI sempre que um controle muda. Conecte seu motor de áudio aqui. */
export function onParamChange(paramId: string, value: number) {
  if (logging) console.log(`[nectar] ui -> host  ${paramId} = ${value}`);
  window.dispatchEvent(new CustomEvent('nectar:param-change', { detail: { paramId, value } }));

  const msg: ParamMessage = { type: 'param', id: paramId, value };
  if (transport) {
    transport(msg);
    return;
  }

  const w = window as any;
  try {
    if (w.__JUCE__?.backend?.emitEvent) w.__JUCE__.backend.emitEvent('nectar-param', msg); // JUCE 8
    else if (w.__TAURI_INTERNALS__?.invoke) w.__TAURI_INTERNALS__.invoke('param_change', { id: paramId, value }); // Tauri v2
    else if (w.chrome?.webview?.postMessage) w.chrome.webview.postMessage(msg); // WebView2
    else if (w.ipc?.postMessage) w.ipc.postMessage(JSON.stringify(msg)); // wry
  } catch (err) {
    console.warn('[nectar] falha ao enviar ao host', err);
  }
}

/** O host chama isto para atualizar a UI (automação, recall de preset, MIDI...). */
export function setParamFromHost(paramId: string, value: number) {
  if (logging) console.log(`[nectar] host -> ui  ${paramId} = ${value}`);
  hostListeners.forEach((l) => l(paramId, value));
  window.dispatchEvent(new CustomEvent('nectar:param-from-host', { detail: { paramId, value } }));
}

/** O host chama isto a ~30 Hz com a leitura do afinador. */
export function setTunerFromHost(payload: TunerPayload) {
  tunerListeners.forEach((l) => l(payload));
  window.dispatchEvent(new CustomEvent('nectar:tuner-from-host', { detail: payload }));
}

/** Usado internamente pelo store para receber mudanças do host. */
export function subscribeHost(l: ParamListener) {
  hostListeners.add(l);
  return () => {
    hostListeners.delete(l);
  };
}

/** Usado pelo componente do afinador para receber leituras do host. */
export function subscribeTuner(l: TunerListener) {
  tunerListeners.add(l);
  return () => {
    tunerListeners.delete(l);
  };
}

// Acesso global para o host:  window.nectar.setParamFromHost('amp1.gain', 7)
(window as any).nectar = {
  onParamChange,
  setParamFromHost,
  setTunerFromHost,
  setTransport,
  getState: () => (stateGetter ? stateGetter() : {}),
};
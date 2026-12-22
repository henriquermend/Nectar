import { useRef, type CSSProperties, type PointerEvent } from 'react';
import { onParamChange } from '../bridge';
import { PARAMS } from '../params';
import { getParam, resetParam, setParam, useParam } from '../store';
import { AMPS } from '../layout';
import { IconBolt, IconDrop, IconLogo, IconMoon, IconPlay, IconStop } from './Icons';

const AMP_ICONS = { drop: <IconDrop />, bolt: <IconBolt />, moon: <IconMoon /> };

function BpmField() {
  const bpm = useParam('tempo.bpm');
  const d = useRef<{ y: number; v: number } | null>(null);
  const def = PARAMS['tempo.bpm'];
  const move = (e: PointerEvent<HTMLButtonElement>) => {
    if (!d.current) return;
    d.current.v += (d.current.y - e.clientY) * (e.shiftKey ? 0.05 : 0.4);
    d.current.y = e.clientY;
    setParam('tempo.bpm', Math.min(def.max, Math.max(def.min, d.current.v)));
  };
  return (
    <button
      className="bb-bpm"
      title="Arraste para ajustar o BPM (duplo clique = 120)"
      onPointerDown={(e) => {
        e.currentTarget.setPointerCapture(e.pointerId);
        d.current = { y: e.clientY, v: getParam('tempo.bpm') };
      }}
      onPointerMove={move}
      onPointerUp={() => (d.current = null)}
      onPointerCancel={() => (d.current = null)}
      onDoubleClick={() => resetParam('tempo.bpm')}
    >
      {bpm.toFixed(1)} <small>BPM</small>
    </button>
  );
}

export function BottomBar({
  onPickAmp,
  onSettings,
  onTuner,
  tunerOpen = false,
}: {
  onPickAmp: (i: number) => void;
  onSettings: () => void;
  onTuner: () => void;
  tunerOpen?: boolean;
}) {
  const amp = Math.round(useParam('amp.select'));
  const metro = useParam('metronome.on') > 0.5;
  const bpm = useParam('tempo.bpm');
  const taps = useRef<number[]>([]);

  const tap = () => {
    const now = performance.now();
    const t = taps.current;
    if (t.length && now - t[t.length - 1] > 2000) t.length = 0;
    t.push(now);
    if (t.length > 5) t.shift();
    if (t.length >= 2) setParam('tempo.bpm', 60000 / ((t[t.length - 1] - t[0]) / (t.length - 1)));
  };

  const handleOpenTuner = () => {
    try {
      setParam('tuner.on', 1);
    } catch {
      onParamChange('tuner.on', 1);
    }
    onTuner();
  };

  return (
    <footer className="bottombar">
      <div className="bb-left">
        <button
          type="button"
          className={`bb-item${tunerOpen ? ' is-on' : ''}`}
          onClick={handleOpenTuner}
          aria-pressed={tunerOpen}
          title="Afinador cromático"
        >
          <i className="bb-dot" />TUNER
        </button>
        <span className="bb-sep" />
        <button className="bb-item" onClick={tap} title="Tap tempo">TAP</button>
        <BpmField />
        <span className="bb-sep" />
        <button
          className={`bb-item${metro ? ' is-on' : ''}`}
          onClick={() => setParam('metronome.on', metro ? 0 : 1)}
          aria-pressed={metro}
        >
          METRONOME
          <span className="bb-play">{metro ? <IconStop /> : <IconPlay />}</span>
          {metro && <i key={bpm.toFixed(0)} className="bb-beat" style={{ '--beat': `${60 / bpm}s` } as CSSProperties} />}
        </button>
        <span className="bb-sep" />
        <button className="bb-item" onClick={onSettings}>SETTINGS</button>
      </div>

      <div className="bb-amps">
        {AMPS.map((a, i) => (
          <button
            key={a.id}
            className={`bb-amp${amp === i ? ' is-active' : ''}`}
            style={{ '--c': a.color } as CSSProperties}
            title={`Amp ${i + 1} — ${a.mode}`}
            aria-label={`Amp ${i + 1} — ${a.mode}`}
            aria-pressed={amp === i}
            onClick={() => onPickAmp(i)}
          >
            {AMP_ICONS[a.icon]}
          </button>
        ))}
      </div>

      <div className="bb-right">
        <span className="logo"><IconLogo />NECTAR</span>
      </div>
    </footer>
  );
}
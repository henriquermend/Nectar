import { useRef, type CSSProperties, type KeyboardEvent, type PointerEvent } from 'react';
import { Knob } from '../components/Knob';
import { EQ_FREQS, PARAMS, formatValue } from '../params';
import { getParam, resetParam, setParam, useParam } from '../store';

const COLORS = ['#a9d6e5', '#b5e2c9', '#e4e3a0', '#f5d0a0', '#f2b8b0', '#f2a8c8', '#d4b3e8', '#b7b6f0', '#a8c4f2'];
const EQ_RACKS: Record<number, string> = {
  0: 'eq-rack-clean.png',
  1: 'eq-rack-crunch.png',
  2: 'eq-rack-night.png',
};

const pctOf = (db: number) => (1 - (db + 12) / 24) * 100;

function EqSlider({ i }: { i: number }) {
  const id = `eq.band${i}`;
  const v = useParam(id);
  const ref = useRef<HTMLDivElement>(null);
  const on = useRef(false);

  const fromPointer = (e: PointerEvent<HTMLDivElement>) => {
    const r = ref.current!.getBoundingClientRect();
    const ratio = (e.clientY - r.top) / r.height;
    let db = (1 - ratio) * 24 - 12;
    if (Math.abs(db) < 0.35) db = 0;
    setParam(id, db);
  };

  const onKey = (e: KeyboardEvent<HTMLDivElement>) => {
    const s = e.shiftKey ? 2 : 0.5;
    if (e.key === 'ArrowUp') setParam(id, getParam(id) + s);
    else if (e.key === 'ArrowDown') setParam(id, getParam(id) - s);
    else if (e.key === 'Delete' || e.key === 'Backspace') resetParam(id);
    else return;
    e.preventDefault();
  };

  const yPct = pctOf(v);

  return (
    <div
      ref={ref}
      className="eqs"
      style={{ '--c': COLORS[i] } as CSSProperties}
      role="slider"
      tabIndex={0}
      aria-label={`EQ ${EQ_FREQS[i]} Hz`}
      aria-valuemin={-12}
      aria-valuemax={12}
      aria-valuenow={v}
      aria-valuetext={formatValue(PARAMS[id], v)}
      title="Duplo clique = 0 dB"
      onPointerDown={(e) => {
        e.currentTarget.setPointerCapture(e.pointerId);
        on.current = true;
        e.currentTarget.focus({ preventScroll: true });
        fromPointer(e);
      }}
      onPointerMove={(e) => on.current && fromPointer(e)}
      onPointerUp={() => (on.current = false)}
      onPointerCancel={() => (on.current = false)}
      onDoubleClick={() => resetParam(id)}
      onKeyDown={onKey}
    >
      <span className="eqs__thumb" style={{ top: `${yPct}%` }} />
    </div>
  );
}

function FilterReadout({ id, fallback }: { id: string; fallback: string }) {
  const v = useParam(id);
  const text = PARAMS[id] ? formatValue(PARAMS[id], v) : fallback;
  return <span className="eq__filter-val">{v <= 0 ? 'OFF' : text}</span>;
}

function BandDb({ i }: { i: number }) {
  const v = useParam(`eq.band${i}`);
  const label = Math.abs(v) < 0.05 ? '0.0 dB' : `${v > 0 ? '+' : ''}${v.toFixed(1)} dB`;
  return <span>{label}</span>;
}

export function EqScreen() {
  const ampIndex = Math.round(useParam('amp.select'));
  const rackFile = EQ_RACKS[ampIndex] ?? EQ_RACKS[0];

  return (
    <div className="eq" data-amp={ampIndex}>
      <div className="eq__head">
        <div>
          <b>GRAPHIC EQ</b>
          <span>9 bandas · ±12 dB</span>
        </div>
        <button className="txtbtn" onClick={() => EQ_FREQS.forEach((_, i) => resetParam(`eq.band${i}`))}>
          FLAT
        </button>
      </div>

      <div className="eq__panel eq__panel--clean">
        <div className="eq__rack-wrap">
          <img
            className="eq__rack-img"
            src={`/assets/${rackFile}`}
            alt=""
            aria-hidden
            draggable={false}
          />

          <div className="eq__overlay">
            <div className="eq__top-readouts">
              <FilterReadout id="eq.hpf" fallback="OFF" />
              <div className="eq__db-row">
                {EQ_FREQS.map((_, i) => (
                  <BandDb key={i} i={i} />
                ))}
              </div>
              <FilterReadout id="eq.lpf" fallback="OFF" />
            </div>

            <div className="eq__rack-knob eq__rack-knob--left">
              <Knob id="eq.hpf" />
            </div>

            <div className="eq__plot eq__plot--rack">
              <div className="eq__cols">
                {EQ_FREQS.map((_, i) => (
                  <EqSlider key={i} i={i} />
                ))}
              </div>
            </div>

            <div className="eq__rack-knob eq__rack-knob--right">
              <Knob id="eq.lpf" />
            </div>

            <div className="eq__freqs eq__freqs--rack">
              {EQ_FREQS.map((f, i) => (
                <div key={f} style={{ '--c': COLORS[i] } as CSSProperties}>
                  <b>{f}</b>
                </div>
              ))}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}
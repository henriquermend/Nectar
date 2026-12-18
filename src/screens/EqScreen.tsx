import { useRef, type CSSProperties, type KeyboardEvent, type PointerEvent } from 'react';
import { EQ_FREQS, PARAMS, formatValue } from '../params';
import { getParam, resetParam, setParam, useParam } from '../store';

const H = 300; // altura lógica da área dos sliders
const PAD = 14;
const COLORS = ['#a9d6e5', '#b5e2c9', '#e4e3a0', '#f5d0a0', '#f2b8b0', '#f2a8c8', '#d4b3e8', '#b7b6f0', '#a8c4f2'];
const DB_TICKS = [12, 6, 0, -6, -12];

const yOf = (db: number) => PAD + (1 - (db + 12) / 24) * (H - 2 * PAD);

function EqSlider({ i }: { i: number }) {
  const id = `eq.band${i}`;
  const v = useParam(id);
  const ref = useRef<HTMLDivElement>(null);
  const on = useRef(false);

  const fromPointer = (e: PointerEvent<HTMLDivElement>) => {
    const r = ref.current!.getBoundingClientRect();
    const y = ((e.clientY - r.top) / r.height) * H;
    let db = (1 - (y - PAD) / (H - 2 * PAD)) * 24 - 12;
    if (Math.abs(db) < 0.35) db = 0; // imã no zero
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

  const y = yOf(v);
  const y0 = yOf(0);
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
      onPointerDown={(e) => { e.currentTarget.setPointerCapture(e.pointerId); on.current = true; e.currentTarget.focus({ preventScroll: true }); fromPointer(e); }}
      onPointerMove={(e) => on.current && fromPointer(e)}
      onPointerUp={() => (on.current = false)}
      onPointerCancel={() => (on.current = false)}
      onDoubleClick={() => resetParam(id)}
      onKeyDown={onKey}
    >
      <span className="eqs__track" style={{ top: PAD, bottom: PAD }} />
      <span className="eqs__fill" style={{ top: Math.min(y, y0), height: Math.abs(y - y0) }} />
      <span className="eqs__thumb" style={{ top: y }} />
    </div>
  );
}

function smooth(pts: [number, number][]): string {
  let d = `M${pts[0][0]} ${pts[0][1]}`;
  for (let i = 0; i < pts.length - 1; i++) {
    const p0 = pts[i - 1] ?? pts[i];
    const p1 = pts[i];
    const p2 = pts[i + 1];
    const p3 = pts[i + 2] ?? p2;
    d += ` C${p1[0] + (p2[0] - p0[0]) / 6} ${p1[1] + (p2[1] - p0[1]) / 6} ${p2[0] - (p3[0] - p1[0]) / 6} ${p2[1] - (p3[1] - p1[1]) / 6} ${p2[0]} ${p2[1]}`;
  }
  return d;
}

function Curve() {
  const vals = EQ_FREQS.map((_, i) => useParam(`eq.band${i}`));
  const pts = vals.map((v, i) => [50 + i * 100, yOf(v)] as [number, number]);
  return (
    <svg className="eq__svg" viewBox={`0 0 900 ${H}`} preserveAspectRatio="none" aria-hidden>
      <defs>
        <linearGradient id="eqg" x1="0" x2="1">
          {COLORS.map((c, i) => <stop key={c} offset={i / (COLORS.length - 1)} stopColor={c} />)}
        </linearGradient>
      </defs>
      {DB_TICKS.map((t) => (
        <line key={t} x1="0" x2="900" y1={yOf(t)} y2={yOf(t)} className={t === 0 ? 'eq__zero' : 'eq__grid'} vectorEffect="non-scaling-stroke" />
      ))}
      <path d={smooth(pts)} fill="none" stroke="url(#eqg)" strokeWidth="2.5" strokeLinecap="round" vectorEffect="non-scaling-stroke" opacity=".9" />
    </svg>
  );
}

export function EqScreen() {
  return (
    <div className="eq">
      <div className="eq__head">
        <div><b>GRAPHIC EQ</b><span>9 bandas · ±12 dB</span></div>
        <button className="txtbtn" onClick={() => EQ_FREQS.forEach((_, i) => resetParam(`eq.band${i}`))}>FLAT</button>
      </div>
      <div className="eq__panel">
        <div className="eq__scale" style={{ height: H }}>
          {DB_TICKS.map((t) => <span key={t} style={{ top: yOf(t) }}>{t > 0 ? `+${t}` : t}</span>)}
        </div>
        <div className="eq__plot" style={{ height: H }}>
          <Curve />
          <div className="eq__cols">{EQ_FREQS.map((_, i) => <EqSlider key={i} i={i} />)}</div>
        </div>
        <div />
        <div className="eq__freqs">
          {EQ_FREQS.map((f, i) => <Freq key={f} f={f} i={i} />)}
        </div>
      </div>
    </div>
  );
}

function Freq({ f, i }: { f: string; i: number }) {
  const v = useParam(`eq.band${i}`);
  return (
    <div style={{ '--c': COLORS[i] } as CSSProperties}>
      <b>{f}</b>
      <span>{v > 0 ? '+' : ''}{v.toFixed(1)}</span>
    </div>
  );
}

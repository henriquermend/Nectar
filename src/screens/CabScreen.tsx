import { useRef, useState, type CSSProperties, type PointerEvent, type RefObject } from 'react';
import { DEFAULT_CAB_FRONT_SRC, getAmpCab, onImageFallback } from '../layout';
import { getParam, resetParam, setParam, useParam } from '../store';

const clamp01 = (n: number) => Math.min(1, Math.max(0, n));
const MIC_COLORS = { 1: '#f3e19a', 2: '#f2a9c6' } as const;

/** Cone do alto-falante desenhado por cima da imagem do gabinete. */
function Cone() {
  return (
    <svg className="cabfront__cone" viewBox="0 0 700 600" aria-hidden>
      <defs>
        <radialGradient id="cone" cx="50%" cy="45%" r="55%">
          <stop offset="0" stopColor="#3a3a40" />
          <stop offset="1" stopColor="#17171a" />
        </radialGradient>
      </defs>
      <circle cx="350" cy="300" r="262" fill="#101012" stroke="#2c2c31" strokeWidth="6" />
      <circle cx="350" cy="300" r="238" fill="url(#cone)" stroke="#3a3a41" strokeWidth="3" />
      {[200, 160, 120, 84].map((r) => (
        <circle key={r} cx="350" cy="300" r={r} fill="none" stroke="#ffffff" strokeOpacity=".07" strokeWidth="2" />
      ))}
      <circle cx="350" cy="300" r="52" fill="#26262a" stroke="#45454c" strokeWidth="3" />
      <circle cx="350" cy="300" r="52" fill="none" stroke="#ffffff" strokeOpacity=".08" strokeWidth="10" strokeDasharray="2 12" />
      {Array.from({ length: 8 }, (_, i) => {
        const a = (i * Math.PI) / 4;
        return <circle key={i} cx={350 + Math.cos(a) * 250} cy={300 + Math.sin(a) * 250} r="5" fill="#55555c" />;
      })}
    </svg>
  );
}

function Mic({ n, boxRef }: { n: 1 | 2; boxRef: RefObject<HTMLDivElement> }) {
  const ix = `cab.mic${n}.x`;
  const iy = `cab.mic${n}.y`;
  const x = useParam(ix);
  const y = useParam(iy);
  const [drag, setDrag] = useState(false);
  const off = useRef({ dx: 0, dy: 0 });

  const move = (e: PointerEvent<HTMLDivElement>) => {
    const r = boxRef.current?.getBoundingClientRect();
    if (!r) return;
    setParam(ix, clamp01((e.clientX - off.current.dx - r.left) / r.width));
    setParam(iy, clamp01((e.clientY - off.current.dy - r.top) / r.height));
  };

  return (
    <div
      className={`mic${drag ? ' is-drag' : ''}`}
      style={{ left: `${x * 100}%`, top: `${y * 100}%`, '--c': MIC_COLORS[n] } as CSSProperties}
      role="slider"
      aria-label={`Microfone ${n}`}
      aria-valuetext={`X ${x.toFixed(2)}, Y ${y.toFixed(2)}`}
      tabIndex={0}
      title={`Mic ${n} — arraste (duplo clique = padrão)`}
      onPointerDown={(e) => {
        const r = boxRef.current?.getBoundingClientRect();
        if (!r) return;
        e.currentTarget.setPointerCapture(e.pointerId);
        off.current = { dx: e.clientX - (r.left + getParam(ix) * r.width), dy: e.clientY - (r.top + getParam(iy) * r.height) };
        setDrag(true);
      }}
      onPointerMove={(e) => drag && move(e)}
      onPointerUp={() => setDrag(false)}
      onPointerCancel={() => setDrag(false)}
      onDoubleClick={() => { resetParam(ix); resetParam(iy); }}
      onKeyDown={(e) => {
        const s = e.shiftKey ? 0.05 : 0.01;
        if (e.key === 'ArrowLeft') setParam(ix, getParam(ix) - s);
        else if (e.key === 'ArrowRight') setParam(ix, getParam(ix) + s);
        else if (e.key === 'ArrowUp') setParam(iy, getParam(iy) - s);
        else if (e.key === 'ArrowDown') setParam(iy, getParam(iy) + s);
        else return;
        e.preventDefault();
      }}
    >
      <svg viewBox="0 0 48 48" aria-hidden>
        <circle cx="24" cy="24" r="21" fill="#141416" stroke="var(--c)" strokeWidth="3" />
        <circle cx="24" cy="24" r="15" fill="#232327" />
        {[-8, -3, 2, 7].map((o) => <path key={o} d={`M${12} ${24 + o}h24`} stroke="#ffffff" strokeOpacity=".12" />)}
        <text x="24" y="29" textAnchor="middle" fontSize="15" fontWeight="700" fill="var(--c)">{n}</text>
      </svg>
    </div>
  );
}

function Readout({ n }: { n: 1 | 2 }) {
  const x = useParam(`cab.mic${n}.x`);
  const y = useParam(`cab.mic${n}.y`);
  const off = Math.min(1, Math.hypot(x - 0.5, y - 0.5) / 0.5);
  return (
    <div className="readout" style={{ '--c': MIC_COLORS[n] } as CSSProperties}>
      <b>MIC {n}</b>
      <span>X {x.toFixed(2)}</span>
      <span>Y {y.toFixed(2)}</span>
      <span>OFF-AXIS {Math.round(off * 100)}%</span>
    </div>
  );
}

export function CabScreen() {
  const box = useRef<HTMLDivElement>(null);
  const { amp, cabFrontSrc } = getAmpCab(useParam('amp.select'));
  return (
    <div className="cab-screen">
      <div className="cabfront" ref={box}>
        <img
          key={cabFrontSrc}
          className="cabfront__img"
          src={cabFrontSrc}
          alt={`Gabinete ${amp.name} (visão frontal)`}
          draggable={false}
          onError={onImageFallback(DEFAULT_CAB_FRONT_SRC)}
        />
        <Cone />
        <Mic n={1} boxRef={box} />
        <Mic n={2} boxRef={box} />
      </div>
      <div className="cab-readout">
        <Readout n={1} />
        <Readout n={2} />
        <button className="txtbtn" onClick={() => ['cab.mic1.x', 'cab.mic1.y', 'cab.mic2.x', 'cab.mic2.y'].forEach(resetParam)}>RESET MICS</button>
      </div>
    </div>
  );
}

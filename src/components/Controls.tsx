import { PARAMS } from '../params';
import { getParam, setParam, useParam } from '../store';

export function Led({ on }: { on: boolean }) {
  return <span className={`led${on ? ' is-on' : ''}`} />;
}

/** Interruptor pequeno (GATE / DOUBLER). */
export function Toggle({ id, label }: { id: string; label?: string }) {
  const on = useParam(id) > 0.5;
  return (
    <button
      className={`tgl${on ? ' is-on' : ''}`}
      role="switch"
      aria-checked={on}
      aria-label={label ?? PARAMS[id].label}
      onClick={() => setParam(id, on ? 0 : 1)}
    />
  );
}

/** Footswitch clicável: liga/desliga o pedal. O LED fica no pedal. */
export function Footswitch({ id }: { id: string }) {
  const on = useParam(id) > 0.5;
  return (
    <button
      className={`fsw${on ? ' is-on' : ''}`}
      aria-pressed={on}
      aria-label={`${PARAMS[id].label} ${on ? 'ligado' : 'desligado'}`}
      onClick={() => setParam(id, on ? 0 : 1)}
    >
      <span className="fsw__nut" />
      <span className="fsw__cap" />
    </button>
  );
}

/** Chave de 2+ posições (CH/MODE do Amp 2). */
export function MiniSwitch({ id, options }: { id: string; options: string[] }) {
  const i = Math.round(useParam(id));
  const last = options.length - 1;
  return (
    <button
      className="mswitch"
      aria-label={PARAMS[id].label}
      onClick={() => setParam(id, (getParam(id) + 1) % options.length)}
      title={`${PARAMS[id].label}: ${options[i]}`}
    >
      <span className="mswitch__track">
        <span className="mswitch__lever" style={{ top: `${(i / last) * 100}%` }} />
      </span>
      <span className="mswitch__labels">
        {options.map((o, n) => (
          <span key={o} className={n === i ? 'is-sel' : ''}>{o}</span>
        ))}
      </span>
    </button>
  );
}

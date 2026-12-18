import type { CSSProperties } from 'react';
import { asset, type PedalSpec } from '../layout';
import { useParam } from '../store';
import { Knob } from '../components/Knob';
import { Footswitch, Led } from '../components/Controls';

const KNOB_X = [24, 50, 76];

function Pedal({ spec }: { spec: PedalSpec }) {
  const on = useParam(`pedal.${spec.key}.on`) > 0.5;
  const style = { '--accent': spec.accent, '--ink': spec.ink, '--led': spec.led } as CSSProperties;
  return (
    <div className="pedal-wrap" style={style}>
      <div className={`pedal ${on ? 'is-on' : 'is-off'}`}>
        <img
          className="pedal__img"
          src={asset(spec.image)}
          alt={`Pedal ${spec.name}`}
          draggable={false}
          onError={(e) => (e.currentTarget.style.visibility = 'hidden')}
        />
        <div className="abs" style={{ left: '50%', top: '5.5%' }}><Led on={on} /></div>
        {spec.knobs.map((k, i) => (
          <div key={k.param} className="abs" style={{ left: `${KNOB_X[i]}%`, top: '15.5%' }}>
            <Knob id={`pedal.${spec.key}.${k.param}`} label={k.label} variant="silver" size={38} />
          </div>
        ))}
        <div className="abs" style={{ left: '50%', top: '87.5%' }}>
          <Footswitch id={`pedal.${spec.key}.on`} />
        </div>
      </div>
      <div className="pedal__kind"><b>{spec.name}</b> · {spec.kind}</div>
    </div>
  );
}

export function PedalScreen({ pedals }: { pedals: PedalSpec[] }) {
  return (
    <div className="pedals">
      {pedals.map((p) => <Pedal key={p.key} spec={p} />)}
    </div>
  );
}

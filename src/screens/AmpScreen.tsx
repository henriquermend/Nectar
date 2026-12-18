import type { CSSProperties, SyntheticEvent } from 'react';
import { AMPS, asset, spread, type AmpSpec } from '../layout';
import { useParam } from '../store';
import { Knob } from '../components/Knob';
import { Led, MiniSwitch } from '../components/Controls';

const hide = (e: SyntheticEvent<HTMLImageElement>) => {
  e.currentTarget.style.visibility = 'hidden';
};

function AmpHead({ spec }: { spec: AmpSpec }) {
  const xs = spread(spec.controls.length, spec.from, spec.to);
  const style = { '--ink': spec.ink, '--led': spec.led } as CSSProperties;
  return (
    <div className="amp" style={style}>
      <img className="amp__img" src={asset(spec.image)} alt={`Amp ${spec.name}`} draggable={false} onError={hide} />
      {/* entrada, LED piloto: sobrepostos para funcionar com qualquer PNG */}
      <div className="abs" style={{ left: '7.5%', top: `${spec.y}%` }}><span className="jack" /></div>
      <div className="abs amp__pilot" style={{ left: '86%', top: `${spec.y}%` }}><Led on /><i /></div>
      {spec.controls.map((c, i) => (
        <div key={c.param} className="abs" style={{ left: `${xs[i]}%`, top: `${spec.y}%` }}>
          {c.kind === 'knob' ? (
            <Knob id={c.param} label={c.label} variant={spec.variant} size={42} />
          ) : (
            <>
              <MiniSwitch id={c.param} options={c.options} />
              <span className="knob__label knob__label--below">{c.label}</span>
            </>
          )}
        </div>
      ))}
    </div>
  );
}

/** Um cabeçote por vez sobre o gabinete fixo; troca via ícones do rodapé. */
export function AmpScreen() {
  const sel = Math.min(AMPS.length - 1, Math.max(0, Math.round(useParam('amp.select'))));
  return (
    <div className="amp-screen">
      <div className="cabinet">
        <img src={asset('cab.png')} alt="Gabinete" draggable={false} onError={hide} />
      </div>
      <AmpHead key={AMPS[sel].id} spec={AMPS[sel]} />
    </div>
  );
}

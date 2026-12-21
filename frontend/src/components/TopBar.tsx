import { useEffect, useRef, useState } from 'react';
import { PARAMS, formatValue } from '../params';
import { deleteCurrentPreset, isFactory, loadPreset, savePreset, stepPreset, useMeta, useParam } from '../store';
import { SCREENS, type Screen } from '../layout';
import { Knob } from './Knob';
import { Toggle } from './Controls';
import { IconAmp, IconArrow, IconCab, IconChevron, IconEq, IconPedal } from './Icons';

const NAV_ICONS: Record<Screen, JSX.Element> = {
  pre: <IconPedal arrow="in" />,
  amp: <IconAmp />,
  cab: <IconCab />,
  post: <IconPedal arrow="out" />,
  eq: <IconEq />,
};

/** Ícones de navegação centralizados, acima da barra de controles. */
export function NavBar({ screen, onChange }: { screen: Screen; onChange: (s: Screen) => void }) {
  return (
    <nav className="nav" aria-label="Telas">
      {SCREENS.map((s) => (
        <button key={s.id} className={`nav__btn${screen === s.id ? ' is-active' : ''}`} title={s.title} aria-label={s.title} onClick={() => onChange(s.id)}>
          {NAV_ICONS[s.id]}
          <i />
        </button>
      ))}
    </nav>
  );
}

/** Coluna: rótulo (+ toggle opcional) / knob escuro com anel / valor. */
function TbKnob({ id, label, toggleId, dimWhenOff }: { id: string; label: string; toggleId?: string; dimWhenOff?: boolean }) {
  const v = useParam(id);
  const toggleVal = useParam(toggleId ?? id);
  const on = toggleId ? toggleVal > 0.5 : true;
  return (
    <div className="tbk">
      <div className="tbk__head">
        <span>{label}</span>
        {toggleId && <Toggle id={toggleId} label={`${label} on/off`} />}
      </div>
      <Knob id={id} label={label} labelPos="none" showValue="none" variant="dark" size={42} disabled={dimWhenOff && !on} />
      <span className="tbk__value">{formatValue(PARAMS[id], v)}</span>
    </div>
  );
}

function PresetSelect() {
  const meta = useMeta();
  const [open, setOpen] = useState(false);
  const ref = useRef<HTMLDivElement>(null);

  useEffect(() => {
    if (!open) return;
    const close = (e: globalThis.PointerEvent) => {
      if (!ref.current?.contains(e.target as Node)) setOpen(false);
    };
    document.addEventListener('pointerdown', close);
    return () => document.removeEventListener('pointerdown', close);
  }, [open]);

  return (
    <div className="preset" ref={ref}>
      <button className="preset__btn" onClick={() => setOpen((o) => !o)} aria-haspopup="listbox" aria-expanded={open}>
        <span>{meta.dirty ? '* ' : ''}{meta.current}</span>
        <IconChevron />
      </button>
      {open && (
        <ul className="preset__menu" role="listbox">
          {meta.presets.map((p) => (
            <li key={p.name}>
              <button
                role="option"
                aria-selected={p.name === meta.current}
                className={p.name === meta.current ? 'is-sel' : ''}
                onClick={() => {
                  loadPreset(p.name);
                  setOpen(false);
                }}
              >
                {p.name}
                {p.factory && <em>factory</em>}
              </button>
            </li>
          ))}
        </ul>
      )}
    </div>
  );
}

export function TopBar({ onSaveAs }: { onSaveAs: () => void }) {
  const meta = useMeta();
  const factory = isFactory(meta.current);
  return (
    <header className="topbar">
      <div className="tb-group tb-left">
        <TbKnob id="input.gain" label="INPUT" />
        <span className="tb-sep" />
        <TbKnob id="gate.threshold" label="GATE" toggleId="gate.on" />
        <TbKnob id="transpose" label="TRANSPOSE" />
      </div>

      <div className="tb-center">
        <div className="tb-actions">
          <button className="txtbtn icon" onClick={() => stepPreset(-1)} aria-label="Preset anterior" title="Preset anterior"><IconArrow dir="left" /></button>
          <button className="txtbtn icon" onClick={() => stepPreset(1)} aria-label="Próximo preset" title="Próximo preset"><IconArrow dir="right" /></button>
          <span className="grow" />
          <button className="txtbtn" disabled={factory} onClick={deleteCurrentPreset}>DELETE</button>
          <button className="txtbtn" disabled={!meta.dirty && !factory ? true : false} onClick={() => (savePreset() ? undefined : onSaveAs())}>SAVE</button>
          <button className="txtbtn" onClick={onSaveAs}>SAVE AS</button>
        </div>
        <PresetSelect />
      </div>

      <div className="tb-group tb-right">
        <TbKnob id="doubler.time" label="DOUBLER" toggleId="doubler.on" dimWhenOff />
        <span className="tb-sep" />
        <TbKnob id="output.gain" label="OUTPUT" />
      </div>
    </header>
  );
}

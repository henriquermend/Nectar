import type { CSSProperties, KeyboardEvent, PointerEvent } from 'react';
import { useEffect, useRef, useState } from 'react';
import { PARAMS, formatValue } from '../params';
import { getParam, resetParam, setParam, useParam } from '../store';

export type KnobVariant = 'silver' | 'cream' | 'black' | 'dark';

interface KnobProps {
  id: string;
  label?: string;
  size?: number;
  variant?: KnobVariant;
  labelPos?: 'above' | 'below' | 'none';
  /** 'drag' = balão com o valor enquanto arrasta; 'always' = valor fixo abaixo */
  showValue?: 'always' | 'drag' | 'none';
  disabled?: boolean;
}

const clamp01 = (n: number) => Math.min(1, Math.max(0, n));

/**
 * Knob rotativo. Arrastar na vertical ajusta (Shift = fino), roda do mouse também,
 * duplo clique volta ao valor padrão, setas do teclado funcionam.
 */
export function Knob({ id, label, size = 44, variant = 'silver', labelPos = 'below', showValue = 'drag', disabled = false }: KnobProps) {
  const def = PARAMS[id];
  const v = useParam(id);
  const range = def.max - def.min;
  const norm = (v - def.min) / range;
  const ref = useRef<HTMLDivElement>(null);
  const drag = useRef<{ y: number; n: number } | null>(null);
  const [active, setActive] = useState(false);
  const text = formatValue(def, v);

  useEffect(() => {
    const el = ref.current;
    if (!el) return;
    const onWheel = (e: WheelEvent) => {
      if (disabled) return;
      e.preventDefault();
      const unit = def.step ?? range / (e.shiftKey ? 500 : 100);
      setParam(id, getParam(id) + (e.deltaY < 0 ? 1 : -1) * unit);
    };
    el.addEventListener('wheel', onWheel, { passive: false });
    return () => el.removeEventListener('wheel', onWheel);
  }, [id, disabled, def.step, range]);

  const onPointerDown = (e: PointerEvent<HTMLDivElement>) => {
    if (disabled || e.button !== 0) return;
    e.currentTarget.setPointerCapture(e.pointerId);
    drag.current = { y: e.clientY, n: (getParam(id) - def.min) / range };
    setActive(true);
    e.currentTarget.focus({ preventScroll: true });
    e.preventDefault();
  };
  const onPointerMove = (e: PointerEvent<HTMLDivElement>) => {
    const d = drag.current;
    if (!d) return;
    d.n = clamp01(d.n + (d.y - e.clientY) * (e.shiftKey ? 0.001 : 0.005));
    d.y = e.clientY;
    setParam(id, def.min + d.n * range);
  };
  const endDrag = (e: PointerEvent<HTMLDivElement>) => {
    if (!drag.current) return;
    drag.current = null;
    setActive(false);
    if (e.currentTarget.hasPointerCapture(e.pointerId)) e.currentTarget.releasePointerCapture(e.pointerId);
  };
  const onKeyDown = (e: KeyboardEvent<HTMLDivElement>) => {
    if (disabled) return;
    const unit = (def.step ?? range / 100) * (e.shiftKey ? 5 : 1);
    if (e.key === 'ArrowUp' || e.key === 'ArrowRight') setParam(id, getParam(id) + unit);
    else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') setParam(id, getParam(id) - unit);
    else if (e.key === 'Home') setParam(id, def.min);
    else if (e.key === 'End') setParam(id, def.max);
    else if (e.key === 'Delete' || e.key === 'Backspace') resetParam(id);
    else return;
    e.preventDefault();
  };

  const style = { '--size': `${size}px`, '--rot': `${-135 + norm * 270}deg` } as CSSProperties;

  return (
    <div className={`knob knob--${variant}${active ? ' is-active' : ''}${disabled ? ' is-disabled' : ''}`} style={style}>
      {labelPos === 'above' && label && <span className="knob__label knob__label--above">{label}</span>}
      <div
        ref={ref}
        className="knob__body"
        role="slider"
        tabIndex={disabled ? -1 : 0}
        aria-label={label ?? def.label}
        aria-valuemin={def.min}
        aria-valuemax={def.max}
        aria-valuenow={v}
        aria-valuetext={text}
        title={`${def.label}: ${text}  (duplo clique = padrão)`}
        onPointerDown={onPointerDown}
        onPointerMove={onPointerMove}
        onPointerUp={endDrag}
        onPointerCancel={endDrag}
        onDoubleClick={() => !disabled && resetParam(id)}
        onKeyDown={onKeyDown}
      >
        {variant === 'dark' && (
          <svg className="knob__ring" viewBox="0 0 100 100" aria-hidden>
            <circle cx="50" cy="50" r="46" pathLength="100" strokeDasharray="75 100" transform="rotate(135 50 50)" className="knob__track" />
            <circle cx="50" cy="50" r="46" pathLength="100" strokeDasharray={`${75 * norm} 100`} transform="rotate(135 50 50)" className="knob__fill" />
          </svg>
        )}
        <span className="knob__cap" />
        <span className="knob__ind" />
      </div>
      {labelPos === 'below' && label && <span className="knob__label knob__label--below">{label}</span>}
      {showValue === 'always' && <span className="knob__value">{text}</span>}
      {showValue === 'drag' && active && <span className="knob__bubble">{text}</span>}
    </div>
  );
}

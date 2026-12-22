import { useEffect, useState } from 'react';
import { onParamChange, subscribeTuner, type TunerPayload } from '../bridge';
import { setParam, useParam } from '../store';

const EMPTY_TUNER: TunerPayload = {
  hasSignal: false,
  locked: false,
  hz: 0,
  cents: 0,
  midiNote: -1,
  note: '--',
  octave: 0,
};

interface TunerModalProps {
  onClose: () => void;
}

export function TunerModal({ onClose }: TunerModalProps) {
  const tunerMute = useParam('tuner.mute') > 0.5;
  const [tuner, setTuner] = useState<TunerPayload>(EMPTY_TUNER);

  useEffect(() => {
    return subscribeTuner((payload) => {
      setTuner(payload);
    });
  }, []);

  const notifyParam = (id: string, value: number) => {
    try {
      setParam(id, value);
    } catch {
      onParamChange(id, value);
    }
  };

  const toggleMute = () => {
    notifyParam('tuner.mute', tunerMute ? 0 : 1);
  };

  const clampedCents = Math.max(-50, Math.min(50, tuner.cents));
  const markerLeft = `${50 + clampedCents}%`;
  const centsText = tuner.hasSignal
    ? `${tuner.cents >= 0 ? '+' : ''}${tuner.cents.toFixed(0)} ct`
    : '0 ct';

  const statusText = !tuner.hasSignal
    ? 'Sem sinal'
    : tuner.locked
      ? 'Afinado'
      : tuner.cents < 0
        ? 'Baixo (flat)'
        : 'Alto (sharp)';

  return (
    <div
      className="modal-backdrop"
      onClick={onClose}
      style={{
        position: 'fixed',
        inset: 0,
        background: 'rgba(0, 0, 0, 0.58)',
        display: 'flex',
        alignItems: 'center',
        justifyContent: 'center',
        zIndex: 1200,
      }}
    >
      <div
        className="tuner-modal"
        role="dialog"
        aria-label="Tuner"
        onClick={(e) => e.stopPropagation()}
        style={{
          width: 620,
          maxWidth: '92vw',
          background: '#191a1d',
          border: '1px solid rgba(255, 255, 255, 0.12)',
          borderRadius: 6,
          boxShadow: '0 24px 60px rgba(0, 0, 0, 0.75)',
          color: '#f3f4f6',
          overflow: 'hidden',
        }}
      >
        <div
          style={{
            display: 'flex',
            alignItems: 'center',
            justifyContent: 'space-between',
            padding: '14px 20px',
            borderBottom: '1px solid rgba(255, 255, 255, 0.08)',
            fontSize: 14,
            fontWeight: 500,
          }}
        >
          <span>Tuner</span>
          <button
            type="button"
            onClick={onClose}
            aria-label="Fechar Tuner"
            style={{
              background: 'transparent',
              border: 'none',
              color: '#9ca3af',
              fontSize: 20,
              lineHeight: 1,
              cursor: 'pointer',
            }}
          >
            ×
          </button>
        </div>

        <div
          style={{
            display: 'flex',
            alignItems: 'center',
            justifyContent: 'space-between',
            padding: '16px 24px',
            borderBottom: '1px solid rgba(255, 255, 255, 0.08)',
            gap: 16,
          }}
        >
          <div style={{ display: 'flex', alignItems: 'center', gap: 12 }}>
            <span style={{ fontSize: 11, letterSpacing: '0.08em', color: '#9ca3af' }}>
              REF A4
            </span>
            <span
              style={{
                padding: '6px 12px',
                background: '#121316',
                border: '1px solid rgba(255, 255, 255, 0.12)',
                borderRadius: 4,
                fontSize: 13,
                fontVariantNumeric: 'tabular-nums',
              }}
            >
              440.0 Hz
            </span>
          </div>

          <span style={{ fontSize: 12, color: tuner.locked ? '#34d399' : '#9ca3af' }}>
            {statusText}
          </span>

          <button
            type="button"
            onClick={toggleMute}
            aria-pressed={tunerMute}
            style={{
              padding: '7px 16px',
              borderRadius: 4,
              border: tunerMute
                ? '1px solid rgba(239, 68, 68, 0.7)'
                : '1px solid rgba(255, 255, 255, 0.16)',
              background: tunerMute ? '#7f1d1d' : '#24262b',
              color: '#f9fafb',
              fontSize: 12,
              fontWeight: 600,
              letterSpacing: '0.06em',
              cursor: 'pointer',
            }}
          >
            {tunerMute ? 'MUTED' : 'MUTE'}
          </button>
        </div>

        <div style={{ padding: '28px 28px 32px' }}>
          <div
            style={{
              display: 'flex',
              alignItems: 'baseline',
              justifyContent: 'center',
              gap: 18,
              marginBottom: 24,
            }}
          >
            <span
              style={{
                fontSize: 64,
                fontWeight: 600,
                lineHeight: 1,
                letterSpacing: '-0.03em',
                color: tuner.locked ? '#34d399' : '#f9fafb',
              }}
            >
              {tuner.hasSignal ? `${tuner.note}${tuner.octave}` : '--'}
            </span>
            <div style={{ display: 'flex', flexDirection: 'column', gap: 4 }}>
              <span style={{ fontSize: 15, fontVariantNumeric: 'tabular-nums', color: '#e5e7eb' }}>
                {tuner.hasSignal ? `${tuner.hz.toFixed(1)} Hz` : '0.0 Hz'}
              </span>
              <span style={{ fontSize: 12, fontVariantNumeric: 'tabular-nums', color: '#9ca3af' }}>
                {centsText}
              </span>
            </div>
          </div>

          <div
            style={{
              position: 'relative',
              height: 54,
              background: '#121316',
              border: '1px solid rgba(255, 255, 255, 0.1)',
              borderRadius: 6,
              padding: '0 16px',
              display: 'flex',
              alignItems: 'center',
            }}
          >
            <div
              style={{
                position: 'relative',
                width: '100%',
                height: '100%',
                display: 'flex',
                alignItems: 'center',
                justifyContent: 'space-between',
              }}
            >
              {Array.from({ length: 21 }).map((_, idx) => {
                const isCenter = idx === 10;
                const isMajor = idx % 5 === 0;
                return (
                  <span
                    key={idx}
                    style={{
                      width: isCenter ? 2 : 1,
                      height: isCenter ? '76%' : isMajor ? '52%' : '28%',
                      background: isCenter
                        ? '#e5e7eb'
                        : 'rgba(255, 255, 255, 0.18)',
                    }}
                  />
                );
              })}

              <div
                style={{
                  position: 'absolute',
                  top: '10%',
                  bottom: '10%',
                  left: markerLeft,
                  width: 10,
                  transform: 'translateX(-50%)',
                  borderRadius: 3,
                  background: tuner.locked ? '#34d399' : '#f59e0b',
                  boxShadow: tuner.locked
                    ? '0 0 14px rgba(52, 211, 153, 0.65)'
                    : '0 0 10px rgba(245, 158, 11, 0.45)',
                  transition: 'left 60ms linear',
                }}
              />
            </div>
          </div>

          <div
            style={{
              display: 'flex',
              justifyContent: 'space-between',
              marginTop: 8,
              fontSize: 11,
              color: '#6b7280',
              fontVariantNumeric: 'tabular-nums',
            }}
          >
            <span>-50</span>
            <span>-25</span>
            <span>0</span>
            <span>+25</span>
            <span>+50</span>
          </div>
        </div>
      </div>
    </div>
  );
}
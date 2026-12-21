import { useEffect, useRef, useState, type ReactNode } from 'react';
import { resetAll, savePresetAs, useMeta } from '../store';
import { setBridgeLogging } from '../bridge';

export function Modal({ title, onClose, children }: { title: string; onClose: () => void; children: ReactNode }) {
  useEffect(() => {
    const h = (e: KeyboardEvent) => e.key === 'Escape' && onClose();
    window.addEventListener('keydown', h);
    return () => window.removeEventListener('keydown', h);
  }, [onClose]);
  return (
    <div className="modal-backdrop" onPointerDown={(e) => e.target === e.currentTarget && onClose()}>
      <div className="modal" role="dialog" aria-label={title}>
        <h2>{title}</h2>
        {children}
      </div>
    </div>
  );
}

export function SaveAsDialog({ onClose }: { onClose: () => void }) {
  const meta = useMeta();
  const [name, setName] = useState(meta.current === 'Init' ? '' : meta.current);
  const input = useRef<HTMLInputElement>(null);
  useEffect(() => input.current?.focus(), []);
  const submit = () => {
    if (savePresetAs(name)) onClose();
  };
  return (
    <Modal title="Salvar preset como…" onClose={onClose}>
      <input
        ref={input}
        className="field"
        value={name}
        placeholder="Nome do preset"
        maxLength={40}
        onChange={(e) => setName(e.target.value)}
        onKeyDown={(e) => e.key === 'Enter' && submit()}
      />
      <div className="modal__row">
        <button className="btn" onClick={onClose}>Cancelar</button>
        <button className="btn btn--primary" disabled={!name.trim()} onClick={submit}>Salvar</button>
      </div>
    </Modal>
  );
}

export function SettingsDialog({ onClose }: { onClose: () => void }) {
  const [log, setLog] = useState(true);
  return (
    <Modal title="Settings" onClose={onClose}>
      <ul className="hints">
        <li><b>Arrastar</b> um knob na vertical ajusta o valor (<b>Shift</b> = ajuste fino)</li>
        <li><b>Duplo clique</b> volta ao valor padrão · <b>roda do mouse</b> também ajusta</li>
        <li>Footswitches ligam/desligam os pedais; mics e EQ também são arrastáveis</li>
      </ul>
      <label className="check">
        <input type="checkbox" checked={log} onChange={(e) => { setLog(e.target.checked); setBridgeLogging(e.target.checked); }} />
        Logar mensagens da bridge no console
      </label>
      <div className="modal__row">
        <button className="btn" onClick={() => { resetAll(); onClose(); }}>Resetar todos os parâmetros</button>
        <button className="btn btn--primary" onClick={onClose}>Fechar</button>
      </div>
      <p className="modal__foot">Nectar UI 0.1 · sem DSP · bridge: <code>window.nectar</code></p>
    </Modal>
  );
}

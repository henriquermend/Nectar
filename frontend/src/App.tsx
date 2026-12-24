import { useEffect, useState } from 'react';
import { onParamChange } from './bridge';
import { POST_PEDALS, PRE_PEDALS, type Screen } from './layout';
import { setParam } from './store';
import { BottomBar } from './components/BottomBar';
import { SaveAsDialog, SettingsDialog } from './components/Modal';
import { TunerModal } from './components/TunerModal';
import { NavBar, TopBar } from './components/TopBar';
import { AmpScreen } from './screens/AmpScreen';
import { CabScreen } from './screens/CabScreen';
import { EqScreen } from './screens/EqScreen';
import { PedalScreen } from './screens/PedalScreen';

// Tamanho lógico do plugin; a UI inteira escala para caber na janela.
const W = 1100;
const H = 700;

function computeFit() {
  const vv = window.visualViewport;
  const vw = vv ? vv.width : document.documentElement.clientWidth || window.innerWidth;
  const vh = vv ? vv.height : document.documentElement.clientHeight || window.innerHeight;
  return Math.max(0.3, Math.min(vw / W, vh / H, 2.5));
}

function useFit() {
  const [s, setS] = useState(computeFit);
  useEffect(() => {
    const update = () => setS(computeFit());
    update();
    window.addEventListener('resize', update);
    window.visualViewport?.addEventListener('resize', update);
    document.addEventListener('fullscreenchange', update);
    return () => {
      window.removeEventListener('resize', update);
      window.visualViewport?.removeEventListener('resize', update);
      document.removeEventListener('fullscreenchange', update);
    };
  }, []);
  return s;
}

function notifyParam(id: string, value: number) {
  try {
    setParam(id, value);
  } catch {
    onParamChange(id, value);
  }
}

export default function App() {
  const [screen, setScreen] = useState<Screen>('amp');
  const [modal, setModal] = useState<'saveas' | 'settings' | 'tuner' | null>(null);
  const scale = useFit();

  const closeTuner = () => {
    notifyParam('tuner.on', 0);
    notifyParam('tuner.mute', 0);
    setModal(null);
  };

  return (
    <div className="viewport" onContextMenu={(e) => e.preventDefault()}>
      <div className="fit" style={{ width: W * scale, height: H * scale }}>
        <div className="plugin" style={{ width: W, height: H, transform: `scale(${scale})` }}>
          <NavBar screen={screen} onChange={setScreen} />
          <TopBar onSaveAs={() => setModal('saveas')} />

          <main className="stage" key={screen}>
            {screen === 'pre' && <PedalScreen pedals={PRE_PEDALS} />}
            {screen === 'amp' && <AmpScreen />}
            {screen === 'cab' && <CabScreen />}
            {screen === 'post' && <PedalScreen pedals={POST_PEDALS} />}
            {screen === 'eq' && <EqScreen />}
          </main>

          <BottomBar
            onPickAmp={(i) => setParam('amp.select', i)}
            onSettings={() => setModal('settings')}
            onTuner={() => setModal('tuner')}
            tunerOpen={modal === 'tuner'}
          />

          {modal === 'saveas' && <SaveAsDialog onClose={() => setModal(null)} />}
          {modal === 'settings' && <SettingsDialog onClose={() => setModal(null)} />}
          {modal === 'tuner' && <TunerModal onClose={closeTuner} />}
        </div>
      </div>
    </div>
  );
}
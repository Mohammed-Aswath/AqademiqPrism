// Purpose: Dashboard page for live sound-engine parameter modulation and monitoring.
// Backend integration contract: POST /params with {energy,circadian,heartRate,weather,movement}; response {ok,state}; WS /ws emits {type,payload} sync/update packets.
import { useEffect, useMemo, useRef, useState } from 'react';

import ControlSlider from './components/ControlSlider.jsx';
import { getEngineParams, openEngineSocket, setEngineParams, setPreset } from './services/api.js';

const defaultState = {
  energy: 0.5,
  circadian: 0.5,
  heartRate: 70,
  weather: 0.2,
  movement: 0.3
};

export default function App() {
  const [params, setParams] = useState(defaultState);
  const [status, setStatus] = useState('Connecting...');
  const [lastPush, setLastPush] = useState(null);
  const pushTimeoutRef = useRef(null);

  useEffect(() => {
    let mounted = true;

    getEngineParams()
      .then((data) => {
        if (!mounted) {
          return;
        }
        setParams((previous) => ({ ...previous, ...data }));
        setStatus('Bridge connected');
      })
      .catch(() => setStatus('Bridge unavailable'));

    const socket = openEngineSocket((message) => {
      if (message?.payload) {
        setParams((previous) => ({ ...previous, ...message.payload }));
      }
    });

    socket.onopen = () => setStatus('Live sync active');
    socket.onclose = () => setStatus('Disconnected from bridge');

    return () => {
      mounted = false;
      socket.close();
      if (pushTimeoutRef.current) {
        clearTimeout(pushTimeoutRef.current);
      }
    };
  }, []);

  const derived = useMemo(() => {
    const cutoff = 500 + (20000 - 500) * (1 - params.circadian);
    const bpm = params.heartRate - 10;
    const gain = 0.5 + params.energy * 0.5;

    return {
      cutoff: Math.round(cutoff),
      bpm: Math.round(bpm),
      gain: gain.toFixed(2)
    };
  }, [params]);

  const pushParams = (next) => {
    if (pushTimeoutRef.current) {
      clearTimeout(pushTimeoutRef.current);
    }

    pushTimeoutRef.current = setTimeout(() => {
      setEngineParams(next)
        .then(() => setLastPush(new Date().toLocaleTimeString()))
        .catch(() => setStatus('Bridge update failed'));
    }, 80);
  };

  const updateParam = (name, value) => {
    const next = { ...params, [name]: value };
    setParams(next);
    pushParams(next);
  };

  return (
    <main className="mx-auto flex min-h-screen w-full max-w-4xl flex-col gap-6 px-4 py-10 md:px-8">
      <header className="rounded-2xl border border-slate-700 bg-gradient-to-br from-ocean-800 to-slate-900 p-6">
        <h1 className="text-2xl font-semibold text-cyan-200 md:text-3xl">Aqademiq Prism SoundScape Control</h1>
        <p className="mt-2 max-w-2xl text-sm text-slate-300">
          Real-time adaptive controls for a non-repeating generative engine (pad + texture + pulse + stochastic spark layers).
        </p>
        <div className="mt-4 flex flex-wrap items-center gap-2 text-xs text-slate-300">
          <span className="rounded-full border border-slate-600 px-3 py-1">Status: {status}</span>
          <span className="rounded-full border border-slate-600 px-3 py-1">Last Push: {lastPush ?? 'n/a'}</span>
        </div>
      </header>

      <section className="grid gap-4 md:grid-cols-2" aria-label="Manual input panel">
        <ControlSlider id="energy" label="Energy (0-1)" min={0} max={1} step={0.01} value={params.energy} onChange={(value) => updateParam('energy', value)} />
        <ControlSlider id="circadian" label="Circadian (0-1)" min={0} max={1} step={0.01} value={params.circadian} onChange={(value) => updateParam('circadian', value)} />
        <ControlSlider id="heartRate" label="Heart Rate (40-120)" min={40} max={120} step={1} value={params.heartRate} onChange={(value) => updateParam('heartRate', value)} />
        <ControlSlider id="weather" label="Weather (0-1)" min={0} max={1} step={0.01} value={params.weather} onChange={(value) => updateParam('weather', value)} />
        <ControlSlider id="movement" label="Movement (0-1)" min={0} max={1} step={0.01} value={params.movement} onChange={(value) => updateParam('movement', value)} />
      </section>

      <section className="rounded-2xl border border-slate-700 bg-slate-900/70 p-5" aria-label="Preset modes">
        <h2 className="text-lg font-semibold text-cyan-200">Preset Modes</h2>
        <p className="mt-2 text-sm text-slate-300">
          Quick scene transitions with smoothed parameter ramps in the engine (Focus, Relax, Sleep).
        </p>
        <div className="mt-4 flex flex-wrap gap-3">
          {['Focus', 'Relax', 'Sleep'].map((preset) => (
            <button
              key={preset}
              type="button"
              className="rounded-lg border border-cyan-600/60 bg-cyan-900/30 px-4 py-2 text-sm font-medium text-cyan-100 transition hover:bg-cyan-800/60"
              onClick={() => {
                setPreset(preset).catch(() => setStatus('Preset apply failed'));
              }}
            >
              {preset}
            </button>
          ))}
        </div>
      </section>

      <section className="rounded-2xl border border-slate-700 bg-slate-900/70 p-5" aria-label="Mapped parameter preview">
        <h2 className="text-lg font-semibold text-cyan-200">Live Parameter Mapper Preview</h2>
        <p className="mt-2 text-sm text-slate-300">
          cutoff = 500 + (20000 - 500) * (1 - circadian), bpm = heartRate - 10, gain = 0.5 + energy * 0.5
        </p>
        <div className="mt-4 grid gap-3 text-sm text-slate-100 md:grid-cols-3">
          <div className="rounded-lg border border-slate-700 p-3">Filter Cutoff: <span className="font-mono text-cyan-300">{derived.cutoff} Hz</span></div>
          <div className="rounded-lg border border-slate-700 p-3">Pulse BPM: <span className="font-mono text-cyan-300">{derived.bpm}</span></div>
          <div className="rounded-lg border border-slate-700 p-3">Master Gain: <span className="font-mono text-cyan-300">{derived.gain}</span></div>
        </div>
      </section>
    </main>
  );
}

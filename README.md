# Aqademiq Prism - Real-Time Generative Sound Engine

This project implements a modular Endel-like adaptive ambient engine with true real-time synthesis (no pre-rendered loops), stochastic event scheduling, smooth DSP modulation, and live control from a web dashboard.

## Architecture

```text
Manual Input Panel (React Dashboard)
  -> Parameter Mapper Layer
  -> SoundScapeEngine Core (C++)
      |- Stem Layer Manager
      |   |- Pad Layer (continuous harmonic drone)
      |   |- Texture Layer (pink/brown ambience bed)
      |   |- Pulse Layer (BPM-driven soft rhythm)
      |   |- Spark Layer (stochastic pentatonic events)
      |
      |- DSP Processing Chain
      |   |- Dynamic Low-Pass (500Hz..20kHz)
      |   |- Reverb (Schroeder + optional convolution IR)
      |   |- Gain Control
      |   |- Spatial Panner
      |
      |- Scheduler Engine
          |- Global BPM clock
          |- Probability spark trigger (3..12s windows)
          |- Movement-driven rhythmic subdivisions
          |- Smoothed transitions
```

## Project Structure

- `engine/` - C++ real-time synthesis engine
  - `SoundScapeEngine.cpp`
  - `DSPChain.cpp`
  - `Scheduler.cpp`
  - `StemManager.cpp`
- `api/` - Node bridge (REST + WebSocket) forwarding to engine UDP control
- `ui/dashboard/` - React + Vite dashboard with manual control sliders

## Run Instructions

### 1) Start C++ Engine

```bash
cd engine
cmake -S . -B build
cmake --build build --config Release
./build/soundscape-engine
```

Windows (Release path may be):

```bash
.\build\Release\soundscape-engine.exe
```

### 2) Start API Bridge

```bash
cd api
npm install
npm run dev
```

Bridge defaults:

- HTTP: `http://localhost:8080`
- WebSocket: `ws://localhost:8080/ws`
- UDP target: `127.0.0.1:9009`

### 3) Start Dashboard

```bash
cd ui/dashboard
npm install
npm run dev
```

Open Vite URL (typically `http://localhost:5173`).

## Control Mapping

- `circadian -> cutoffHz`
  - `cutoff = 500 + (20000 - 500) * (1 - circadian)`
- `energy -> gain + sparkDensity`
  - `gain = 0.5 + energy * 0.5`
- `heartRate -> bpm`
  - `bpm = heartRate - 10`
- `weather -> reverbWet`
- `movement -> rhythmicComplexity`

## Musical Safety Constraints

- Pentatonic-only spark notes
- Harmonic relationships built from root, perfect fifth (3:2), and octave (2:1)
- No dissonant interval generators

## API Endpoints (Bridge)

- `GET /health`
- `GET /params`
- `POST /params`
  - Body: `{ energy, circadian, heartRate, weather, movement }`
- `GET /presets`
- `POST /presets/:name` where `name` is `Focus`, `Relax`, or `Sleep`

## How to replace mock data with real API endpoints

Current UI calls bridge endpoints with `fetch` through `ui/dashboard/src/services/api.js`. To integrate a production backend (Node/Express + MongoDB), keep the same request/response shapes and swap to your gateway URL. Example migration:

```js
// Existing fetch pattern
await fetch('/params', {
  method: 'POST',
  headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify(payload)
});

// Suggested axios pattern
import axios from 'axios';

const api = axios.create({ baseURL: 'https://your-domain.com/api' });
await api.post('/sound-engine/params', payload);
```

Recommended production contract:

- `POST /api/sound-engine/params`
  - request: `{ energy, circadian, heartRate, weather, movement }`
  - response: `{ ok: true, state: { ... } }`

## Notes

- The engine is designed for indefinite runtime and non-repeating behavior via stochastic scheduling + phase/noise variation.
- Convolution reverb is supported by loading IR taps from `engine/ir/default_ir.txt` (text float list). Replace with a richer IR for higher realism.

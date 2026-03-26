// Purpose: REST + WebSocket bridge relaying UI parameter changes to C++ audio engine.
// Backend integration: Replace local UDP forwarding with production service bus when deploying.
const express = require('express');
const cors = require('cors');
const dgram = require('dgram');
const http = require('http');
const { WebSocketServer } = require('ws');

const app = express();
const server = http.createServer(app);
const wss = new WebSocketServer({ server, path: '/ws' });

const udpClient = dgram.createSocket('udp4');

const PORT = Number(process.env.PORT || 8080);
const ENGINE_HOST = process.env.ENGINE_HOST || '127.0.0.1';
const ENGINE_PORT = Number(process.env.ENGINE_PORT || 9009);

let latestState = {
  energy: 0.5,
  circadian: 0.5,
  heartRate: 70,
  weather: 0.2,
  movement: 0.3
};

const presets = {
  Focus: { energy: 0.72, circadian: 0.42, heartRate: 76, weather: 0.18, movement: 0.46 },
  Relax: { energy: 0.38, circadian: 0.72, heartRate: 62, weather: 0.42, movement: 0.22 },
  Sleep: { energy: 0.2, circadian: 0.92, heartRate: 52, weather: 0.5, movement: 0.08 }
};

app.use(cors());
app.use(express.json());

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function normalizePayload(payload = {}) {
  return {
    energy: clamp(Number(payload.energy ?? latestState.energy), 0, 1),
    circadian: clamp(Number(payload.circadian ?? latestState.circadian), 0, 1),
    heartRate: clamp(Number(payload.heartRate ?? latestState.heartRate), 40, 120),
    weather: clamp(Number(payload.weather ?? latestState.weather), 0, 1),
    movement: clamp(Number(payload.movement ?? latestState.movement), 0, 1)
  };
}

function sendToEngine(state) {
  // TODO: API -> /api/engine/params (production bridge service endpoint)
  const payload = JSON.stringify(state);
  const message = Buffer.from(payload);

  udpClient.send(message, ENGINE_PORT, ENGINE_HOST, (error) => {
    if (error) {
      console.error('UDP send failed:', error.message);
    }
  });
}

function broadcastState(state) {
  const packet = JSON.stringify({ type: 'PARAMS_UPDATED', payload: state });
  wss.clients.forEach((client) => {
    if (client.readyState === 1) {
      client.send(packet);
    }
  });
}

app.get('/health', (_, res) => {
  res.json({ ok: true, engine: { host: ENGINE_HOST, port: ENGINE_PORT } });
});

app.get('/params', (_, res) => {
  res.json(latestState);
});

app.get('/presets', (_, res) => {
  res.json(Object.keys(presets));
});

app.post('/presets/:name', (req, res) => {
  const presetName = req.params.name;
  const preset = presets[presetName];

  if (!preset) {
    return res.status(404).json({ ok: false, error: 'Preset not found' });
  }

  latestState = normalizePayload(preset);
  sendToEngine(latestState);
  broadcastState(latestState);
  return res.json({ ok: true, preset: presetName, state: latestState });
});

app.post('/params', (req, res) => {
  latestState = normalizePayload(req.body);
  sendToEngine(latestState);
  broadcastState(latestState);
  res.json({ ok: true, state: latestState });
});

wss.on('connection', (socket) => {
  socket.send(JSON.stringify({ type: 'PARAMS_SYNC', payload: latestState }));

  socket.on('message', (raw) => {
    try {
      const message = JSON.parse(raw.toString());
      if (message?.type !== 'SET_PARAMS') {
        return;
      }

      latestState = normalizePayload(message.payload);
      sendToEngine(latestState);
      broadcastState(latestState);
    } catch (error) {
      console.error('WS parse error:', error.message);
    }
  });
});

server.listen(PORT, () => {
  console.log(`[api] bridge listening on :${PORT}`);
  console.log(`[api] forwarding to udp://${ENGINE_HOST}:${ENGINE_PORT}`);
});

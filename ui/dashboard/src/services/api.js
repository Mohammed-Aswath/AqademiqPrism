// Purpose: API client layer for dashboard->bridge communication.
// Backend integration: Replace bridge URLs with production gateway endpoints.
const API_BASE = import.meta.env.VITE_API_BASE || '';

// TODO: API -> /api/sound-engine/params
export async function setEngineParams(params) {
  const response = await fetch(`${API_BASE}/params`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(params)
  });

  if (!response.ok) {
    throw new Error(`Failed to update engine params (${response.status})`);
  }

  return response.json();
}

// TODO: API -> /api/sound-engine/params
export async function getEngineParams() {
  const response = await fetch(`${API_BASE}/params`);
  if (!response.ok) {
    throw new Error(`Failed to fetch engine params (${response.status})`);
  }

  return response.json();
}

// TODO: API -> /api/sound-engine/presets/:name
export async function setPreset(name) {
  const response = await fetch(`${API_BASE}/presets/${encodeURIComponent(name)}`, {
    method: 'POST'
  });

  if (!response.ok) {
    throw new Error(`Failed to apply preset ${name}`);
  }

  return response.json();
}

export function openEngineSocket(onMessage) {
  const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
  const socket = new WebSocket(`${protocol}//${window.location.host}/ws`);

  socket.onmessage = (event) => {
    try {
      const data = JSON.parse(event.data);
      onMessage(data);
    } catch {
      // Ignore malformed messages.
    }
  };

  return socket;
}

#pragma once

#include <pgmspace.h>

namespace {
const char controlPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>StickS3 DMX</title>
<style>
  :root { color-scheme: light dark; font: 1rem/1.5 system-ui, sans-serif; }
  body { max-width: 34rem; margin: 2rem auto; padding: 0 1rem; }
  section { border: 1px solid GrayText; border-radius: .6rem; padding: 1rem; margin-block: 1rem; }
  h1, h2 { margin: 0 0 .5rem; }
  .row { display: flex; flex-wrap: wrap; align-items: end; gap: .75rem; }
  fieldset { margin: 0; border: 0; padding: 0; min-width: 0; }
  label { display: grid; gap: .25rem; }
  input, button { font: inherit; padding: .5rem; }
  input { width: 5rem; }
  button[aria-pressed="true"] { border-color: Highlight; }
  p { margin-block: .5rem; }
  #message { min-height: 1.5em; overflow-wrap: anywhere; }
</style>
</head>
<body>
<main>
  <h1>StickS3 DMX</h1>
  <section aria-labelledby="input-heading">
    <h2 id="input-heading">Input mode</h2>
    <p>Active: <strong id="active-mode">Checking...</strong></p>
    <div class="row">
      <button type="button" data-mode="http" aria-pressed="false" disabled>HTTP</button>
      <button type="button" data-mode="artnet" aria-pressed="false" disabled>Art-Net</button>
      <button type="button" data-mode="mqtt" aria-pressed="false" disabled>MQTT</button>
      <button type="button" data-mode="espnow" aria-pressed="false" disabled>ESP-NOW</button>
      <button type="button" id="refresh-mode" disabled>Refresh mode</button>
    </div>
    <p id="artnet-help" hidden>Send unicast Art-Net to this device on UDP port 6454, Port-Address 0.</p>
    <p id="mqtt-help" hidden>Broker: <strong id="mqtt-status"></strong>. Publish JSON to <code id="mqtt-topic"></code> without retaining it.</p>
    <p id="espnow-help" hidden>Use the sender's web page to send ESP-NOW commands on the same Wi-Fi channel.</p>
  </section>
  <section aria-labelledby="channel-heading">
    <h2 id="channel-heading">Set a DMX channel</h2>
    <p id="channel-help">Available in HTTP mode.</p>
    <form id="channel-form">
      <fieldset id="channel-controls" class="row" aria-describedby="channel-help" disabled>
        <label>Channel (1-512)
          <input name="channel" type="number" min="1" max="512" step="1" value="1" required>
        </label>
        <label>Value (0-255)
          <input name="value" type="number" min="0" max="255" step="1" value="0" required>
        </label>
        <button type="submit">Send value</button>
      </fieldset>
    </form>
  </section>
  <p id="message" role="status"></p>
  <p><small>Use on a trusted local network. The controls are not password-protected.</small></p>
  <noscript>Enable JavaScript to use these controls.</noscript>
</main>
<script>
  const activeMode = document.querySelector('#active-mode');
  const buttons = document.querySelectorAll('[data-mode]');
  const refresh = document.querySelector('#refresh-mode');
  const artnetHelp = document.querySelector('#artnet-help');
  const mqttHelp = document.querySelector('#mqtt-help');
  const espnowHelp = document.querySelector('#espnow-help');
  const mqttStatus = document.querySelector('#mqtt-status');
  const mqttTopic = document.querySelector('#mqtt-topic');
  const form = document.querySelector('#channel-form');
  const controls = document.querySelector('#channel-controls');
  const message = document.querySelector('#message');
  let mode = null;
  let mqttConnected = false;
  let busy = false;

  function render() {
    activeMode.textContent = { http: 'HTTP', artnet: 'Art-Net', mqtt: 'MQTT', espnow: 'ESP-NOW' }[mode] || 'Unknown';
    for (const button of buttons) {
      const active = button.dataset.mode === mode;
      button.setAttribute('aria-pressed', String(active));
      button.disabled = busy || active;
    }
    refresh.disabled = busy;
    artnetHelp.hidden = mode !== 'artnet';
    mqttHelp.hidden = mode !== 'mqtt';
    espnowHelp.hidden = mode !== 'espnow';
    mqttStatus.textContent = mqttConnected ? 'Connected' : 'Not connected (use Refresh mode to check)';
    controls.disabled = busy || mode !== 'http';
  }

  async function request(url, method = 'GET') {
    const response = await fetch(url, { method, cache: 'no-store', signal: AbortSignal.timeout(5000) });
    if (!response.ok) {
      if (url.startsWith('/dmx?') && response.status === 409) {
        mode = null;
      }
      const detail = (await response.text()).trim();
      throw new Error(detail || `Request failed (HTTP ${response.status}).`);
    }
    return response;
  }

  async function run(action) {
    if (busy) return;
    busy = true;
    render();
    message.textContent = 'Contacting StickS3...';
    try {
      message.textContent = await action();
    } catch (error) {
      message.textContent = `${error.message} Refresh mode to check the connection.`;
    } finally {
      busy = false;
      render();
    }
  }

  async function readMode(url, method) {
    const response = await request(url, method);
    const state = await response.json();
    if (!['http', 'artnet', 'mqtt', 'espnow'].includes(state.input)) {
      throw new Error('The StickS3 returned an unknown mode.');
    }
    mode = state.input;
    mqttConnected = state.connected === true;
    mqttTopic.textContent = response.headers.get('X-DMX-MQTT-Topic') || 'sticks3/dmx/set';
    return '';
  }

  for (const button of buttons) {
    button.addEventListener('click', () => run(() => readMode(`/mode?input=${button.dataset.mode}`, 'PUT')));
  }
  refresh.addEventListener('click', () => run(() => readMode('/mode', 'GET')));
  form.addEventListener('submit', event => {
    event.preventDefault();
    if (busy || mode !== 'http') return;
    const data = new FormData(form);
    const channel = Number(data.get('channel'));
    const value = Number(data.get('value'));
    run(async () => {
      await request(`/dmx?channel=${channel}&value=${value}`, 'PUT');
      return `Accepted: channel ${channel} = ${value}.`;
    });
  });
  run(() => readMode('/mode', 'GET'));
</script>
</body>
</html>
)HTML";
}

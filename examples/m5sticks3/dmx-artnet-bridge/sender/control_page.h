#pragma once

#include <pgmspace.h>

namespace {
const char controlPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>DMX timing sender</title>
<style>
  :root { color-scheme: light dark; font: 1rem/1.5 system-ui, sans-serif; }
  body { max-width: 34rem; margin: 2rem auto; padding: 0 1rem; }
  select, button { font: inherit; padding: .5rem; }
</style>
</head>
<body>
<main>
  <h1>DMX timing sender</h1>
  <p>The sender prepares the selected receivers before starting a trial.</p>
  <label for="protocol">Protocol</label>
  <select id="protocol">
    <option value="http">HTTP</option>
    <option value="artnet">Art-Net</option>
    <option value="mqtt">MQTT</option>
    <option value="espnow">ESP-NOW</option>
  </select>
  <label for="target">Receivers</label>
  <select id="target">
    <option value="first">Receiver 1 only</option>
    <option value="both">Both receivers (shared trigger)</option>
  </select>
  <p><button id="off">Send OFF</button> <button id="on">Send ON and trigger timer</button></p>
  <p>Send OFF and wait for the lamps to settle before starting a trial. Read the delays on the sensor StickS3s.</p>
  <p id="status" role="status"></p>
  <p><small>Use on a trusted local network. Art-Net sends a full frame with all other channels at zero.</small></p>
</main>
<script>
  const protocol = document.querySelector('#protocol');
  const target = document.querySelector('#target');
  const on = document.querySelector('#on');
  const off = document.querySelector('#off');
  const status = document.querySelector('#status');
  async function send(action) {
    protocol.disabled = target.disabled = on.disabled = off.disabled = true;
    status.textContent = 'Preparing receivers and sending commands...';
    try {
      const response = await fetch(`/send?protocol=${protocol.value}&action=${action}&target=${target.value}`, {method: 'PUT'});
      const message = (await response.text()).trim();
      status.textContent = response.ok ? message : `Failed (HTTP ${response.status}): ${message}`;
    } catch (error) {
      status.textContent = `Could not contact sender: ${error.message}`;
    } finally {
      protocol.disabled = target.disabled = on.disabled = off.disabled = false;
    }
  }
  on.addEventListener('click', () => send('on'));
  off.addEventListener('click', () => send('off'));
</script>
</body>
</html>
)HTML";
}

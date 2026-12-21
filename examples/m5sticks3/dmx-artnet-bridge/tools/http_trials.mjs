import { spawn, execFileSync } from 'node:child_process';
import { closeSync, openSync, realpathSync, writeSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { setTimeout as sleep } from 'node:timers/promises';
import { parseArgs } from 'node:util';
import { pathToFileURL } from 'node:url';

export function parseTiming(line) {
  const ok = /^timing,ok,(\d+),(\d+),(\d+)$/.exec(line);
  if (ok) {
    const [triggerUs, lightUs, delayUs] = ok.slice(1).map(Number);
    if ([triggerUs, lightUs, delayUs].every(Number.isSafeInteger) && lightUs - triggerUs === delayUs) {
      return { status: 'ok', triggerUs, lightUs, delayUs };
    }
  }
  const failed = /^timing,(no_dark_baseline|timeout|replaced),(\d+)$/.exec(line);
  if (failed) return { status: failed[1], triggerUs: Number(failed[2]) };
}

function waitForLine(serial, parse, signal, name = 'Sensor') {
  return new Promise((resolve, reject) => {
    if (signal.aborted) return reject(signal.reason);
    if (serial.closed) return reject(new Error(`${name} serial port is closed.`));
    function finish(error, value) {
      serial.off('line', onLine);
      serial.off('close', onClose);
      signal.removeEventListener('abort', onAbort);
      if (error) reject(error);
      else resolve(value);
    }
    function onLine(line) {
      const value = parse(line.trim());
      if (value !== undefined) finish(null, value);
    }
    const onClose = () => finish(new Error(`${name} serial port closed.`));
    const onAbort = () => finish(signal.reason);
    serial.on('line', onLine);
    serial.once('close', onClose);
    signal.addEventListener('abort', onAbort, { once: true });
  });
}

export async function runTrials({ serial, readResult, send, trials, settleMs, report, signal }) {
  for (let trial = 1; trial <= trials; trial++) {
    await send('off', signal);
    await sleep(settleMs, undefined, { signal });
    const trialDone = new AbortController();
    const waitSignal = AbortSignal.any([signal, trialDone.signal, AbortSignal.timeout(8000)]);
    try {
      let result, receiverHttpUs;
      if (readResult) {
        receiverHttpUs = await send('on', signal);
        result = await readResult(waitSignal);
      } else {
        // Arm the serial listener first; the lamp can respond before the HTTP request returns.
        [result, receiverHttpUs] = await Promise.all([
          waitForLine(serial, parseTiming, waitSignal), send('on', signal)
        ]);
      }
      report(trial, result, receiverHttpUs);
      if (result.status === 'replaced') throw new Error('Another trigger interrupted the trial.');
    } finally {
      trialDone.abort();
    }
  }
}

export function summarize(delays) {
  if (!delays.length) return null;
  const sorted = [...delays].sort((a, b) => a - b);
  const mid = Math.floor(sorted.length / 2);
  const median = sorted.length % 2 ? sorted[mid] : (sorted[mid - 1] + sorted[mid]) / 2;
  return { median, worst: sorted.at(-1) };
}

export async function sendCommand(origin, protocol, action, signal) {
  const url = new URL('/send', origin);
  url.search = new URLSearchParams({ protocol, action });
  const response = await fetch(url, { method: 'PUT', redirect: 'error',
    signal: AbortSignal.any([signal, AbortSignal.timeout(6500)]) });
  const message = (await response.text()).trim();
  if (!response.ok) throw new Error(`${action.toUpperCase()} failed (HTTP ${response.status}): ${message}`);
  if (protocol !== 'http') return undefined;
  const duration = response.headers.get('X-DMX-Receiver1-HTTP-Us');
  if (duration === null) return undefined;
  const receiverHttpUs = Number(duration);
  if (!/^\d+$/.test(duration) || !Number.isSafeInteger(receiverHttpUs)) {
    throw new Error(`Sender returned an invalid HTTP timing header: ${duration}`);
  }
  return receiverHttpUs;
}

function openSerial(port, name, stop) {
  const input = spawn('cat', ['--', port], { stdio: ['ignore', 'pipe', 'inherit'] });
  input.on('error', error => stop.abort(new Error(`Could not read ${name} serial port: ${error.message}`)));
  const lines = createInterface({ input: input.stdout });
  const onClose = () => stop.abort(new Error(`${name} serial port closed.`));
  lines.once('close', onClose);
  return { lines, close() {
    lines.off('close', onClose);
    lines.close();
    input.kill();
  } };
}

function lanOrigin(host, label) {
  const origin = new URL(`http://${host}`);
  if (origin.username || origin.password || origin.pathname !== '/' || origin.search || origin.hash) {
    throw new Error(`${label} must be an IP or hostname, not a URL.`);
  }
  return origin;
}

export function openWifiLog(origin, name, onRetry) {
  let boot;
  let cursor = 0;
  const url = new URL('/timing-log', origin);
  async function request(signal) {
    for (let attempt = 1; ; attempt++) {
      let reason;
      try {
        const response = await fetch(url, { redirect: 'error',
          signal: AbortSignal.any([signal, AbortSignal.timeout(3000)]) });
        const body = (await response.text()).trim();
        if (!onRetry || attempt === 3 || ![408, 429, 502, 503, 504].includes(response.status)) {
          return { response, body };
        }
        reason = `HTTP ${response.status}`;
      } catch (error) {
        if (!onRetry || attempt === 3 || signal.aborted ||
            (error.name !== 'TimeoutError' && !(error instanceof TypeError && error.cause?.code))) throw error;
        reason = error.message;
      }
      onRetry(reason);
      await sleep(150, undefined, { signal });
    }
  }
  return async function download(signal) {
    const { response, body } = await request(signal);
    if (!response.ok) throw new Error(`${name} timing log failed (HTTP ${response.status}): ${body}`);
    const bootId = response.headers.get('X-Timing-Boot');
    if (!bootId) throw new Error(`${name} did not return a timing log boot ID.`);
    const records = (body ? body.split('\n') : []).map(line => {
      const match = /^([1-9]\d*),(.+)$/.exec(line);
      if (!match || !Number.isSafeInteger(Number(match[1]))) throw new Error(`Invalid ${name} timing record: ${line}`);
      return { id: Number(match[1]), line: match[2] };
    });
    const latest = records.at(-1)?.id ?? 0;
    if (boot === undefined) {
      boot = bootId;
      cursor = latest;
      return [];
    }
    if (boot !== bootId || latest < cursor) throw new Error(`${name} rebooted or its timing log was reset.`);
    const fresh = records.filter(record => record.id > cursor);
    if (fresh.some((record, index) => record.id !== cursor + index + 1)) {
      throw new Error(`${name} timing log lost records (buffer overflow or invalid sequence).`);
    }
    cursor = latest;
    return fresh.map(record => record.line);
  };
}

async function main() {
  const { values } = parseArgs({ options: {
    sender: { type: 'string' },
    port: { type: 'string' },
    'receiver-port': { type: 'string' },
    sensor: { type: 'string' },
    receiver: { type: 'string' },
    protocol: { type: 'string', default: 'http' },
    trials: { type: 'string', default: '20' },
    'settle-ms': { type: 'string', default: '1000' },
    trace: { type: 'string' },
    help: { type: 'boolean' }
  } });
  if (values.help) {
    console.log('Usage: node http_trials.mjs --sender <sender-IP> (--port <sensor-serial> | --sensor <sensor-IP> --receiver <receiver-IP> --trace <file>) [--protocol http|artnet|espnow|mqtt] [--trials 20] [--settle-ms 1000] [--receiver-port <receiver-serial>]');
    return;
  }

  const protocol = values.protocol;
  if (protocol !== 'http' && protocol !== 'artnet' && protocol !== 'espnow' && protocol !== 'mqtt') {
    throw new Error('--protocol must be http, artnet, espnow, or mqtt.');
  }
  const trials = Number(values.trials);
  const settleMs = Number(values['settle-ms']);
  const wifi = values.sensor !== undefined || values.receiver !== undefined;
  if (!values.sender || !Number.isSafeInteger(trials) || trials < 1 ||
      !Number.isSafeInteger(settleMs) || settleMs < 1 || settleMs > 2147483647) {
    throw new Error('Set --sender and use positive integers for --trials and --settle-ms. See --help.');
  }
  if (wifi ? !values.sensor || !values.receiver || !values.trace || values.port !== undefined ||
             values['receiver-port'] !== undefined : !values.port) {
    throw new Error('Use either --port for serial, or --sensor and --receiver with --trace for Wi-Fi.');
  }
  if (wifi && trials > 31) throw new Error('Wi-Fi logging supports up to 31 trials per run to fit the receiver buffer.');
  const origin = lanOrigin(values.sender, '--sender');
  const sensorOrigin = wifi ? lanOrigin(values.sensor, '--sensor') : undefined;
  const wifiReceiver = wifi ? openWifiLog(lanOrigin(values.receiver, '--receiver'), 'Receiver') : undefined;

  const receiverPort = values['receiver-port'];
  if (receiverPort !== undefined) {
    if (protocol !== 'http' || !values.trace) {
      throw new Error('--receiver-port requires HTTP trials and --trace.');
    }
    if (realpathSync(values.port) === realpathSync(receiverPort)) {
      throw new Error('--receiver-port must be different from the sensor --port.');
    }
    execFileSync('stty', ['-F', receiverPort, '115200', 'raw', '-echo']);
  }
  if (!wifi) execFileSync('stty', ['-F', values.port, '115200', 'raw', '-echo']);
  const trace = values.trace ? openSync(values.trace, 'wx') : undefined;
  function traceLine(line) {
    if (trace !== undefined) writeSync(trace, `${line}\n`);
  }
  const wifiSensor = sensorOrigin ? openWifiLog(sensorOrigin, 'Sensor', reason =>
    traceLine(`sensor_log_retry,${JSON.stringify(reason)}`)) : undefined;
  const stop = new AbortController();
  function traceSerial(line) {
    try {
      traceLine(line);
    } catch (error) {
      stop.abort(error);
    }
  }
  async function send(action, signal, phase = action) {
    if (wifi || receiverPort) traceLine(`sender_request,${phase},${process.hrtime.bigint() / 1000n}`);
    let duration;
    try {
      duration = await sendCommand(origin, protocol, action, signal);
    } catch (error) {
      try {
        traceLine(`sender_error,${phase},${JSON.stringify(error.message)}`);
      } catch (traceError) {
        console.error(`Could not write sender error to trace: ${traceError.message}`);
      }
      throw error;
    }
    if (wifi || receiverPort) traceLine(`sender_response,${phase},${process.hrtime.bigint() / 1000n}`);
    return duration;
  }
  const interrupt = () => stop.abort(new Error('Interrupted.'));
  process.once('SIGINT', interrupt);
  const sensor = wifi ? undefined : openSerial(values.port, 'Sensor', stop);
  const serial = sensor?.lines;
  if (trace !== undefined) serial?.on('line', traceSerial);
  const receiver = receiverPort ? openSerial(receiverPort, 'Receiver', stop) : undefined;
  let receiverEvents = 0;
  let receiverResponses = 0;
  const isReceiverResponse = line => /^receiver_http,\d+,response_returned,/.test(line);
  receiver?.lines.on('line', line => {
    if (!line.startsWith('receiver_http,')) return;
    receiverEvents++;
    if (isReceiverResponse(line)) receiverResponses++;
    traceSerial(line);
  });
  const readResult = wifiSensor ? async signal => {
    for (;;) {
      await sleep(150, undefined, { signal });
      const lines = await wifiSensor(signal);
      lines.forEach(traceLine);
      if (!lines.length) continue;
      const result = lines.length === 1 && parseTiming(lines[0]);
      if (!result) throw new Error('Sensor returned invalid or multiple timing events for one trial.');
      return result;
    }
  } : undefined;

  const delays = [];
  let invalid = 0;
  let started = false;
  try {
    if (wifi) {
      await Promise.all([wifiSensor(stop.signal), wifiReceiver(stop.signal)]);
    }
    console.log('trial,status,trigger_us,light_us,delay_us,receiver_http_us');
    started = true;
    await runTrials({ serial, readResult, send, trials, settleMs, signal: stop.signal, report(trial, result, receiverHttpUs) {
      if (protocol === 'http' && trial === 1 && receiverHttpUs === undefined) {
        console.error('Sender did not report receiver HTTP timing. Upload updated sender firmware to fill receiver_http_us.');
      }
      console.log([trial, result.status, result.triggerUs, result.lightUs, result.delayUs, receiverHttpUs].join(','));
      if (result.status === 'ok') delays.push(result.delayUs);
      else invalid++;
    } });
  } finally {
    if (started) {
      const previousResponses = receiverResponses;
      try {
        await send('off', AbortSignal.timeout(6500), 'final_off');
        if (receiver && receiverResponses === previousResponses) {
          try {
            await waitForLine(receiver.lines, line => isReceiverResponse(line) ? line : undefined,
              AbortSignal.timeout(1000), 'Receiver');
          } catch (error) {
            console.error(`Final OFF receiver timestamp not captured: ${error.message}`);
            process.exitCode = 1;
          }
        }
      } catch (error) {
        console.error(`Final OFF command failed: ${error.message}`);
        process.exitCode = 1;
      }
      if (wifi) {
        for (const [index, result] of (await Promise.allSettled([
          wifiSensor(new AbortController().signal), wifiReceiver(new AbortController().signal)
        ])).entries()) {
          if (result.status === 'fulfilled') {
            result.value.forEach(traceSerial);
          } else {
            const name = index === 0 ? 'sensor' : 'receiver';
            const message = `Could not collect ${name} timing log: ${result.reason.message}`;
            console.error(message);
            traceSerial(`log_error,${name},${JSON.stringify(message)}`);
            process.exitCode = 1;
          }
        }
      }
    }
    sensor?.close();
    receiver?.close();
    if (trace !== undefined) closeSync(trace);
    process.removeListener('SIGINT', interrupt);
    if (receiver && !receiverEvents && started) {
      console.error('No receiver HTTP events captured. Check --receiver-port and the receiver firmware.');
      process.exitCode = 1;
    }
    const stats = summarize(delays);
    if (stats) {
      console.error(`Valid: ${delays.length}; invalid: ${invalid}; median: ${(stats.median / 1000).toFixed(1)} ms; worst: ${(stats.worst / 1000).toFixed(1)} ms`);
    } else if (started) {
      console.error(`No valid trials (${invalid} invalid). Check the sensor threshold and trigger wiring.`);
    }
    if (invalid) process.exitCode = 1;
    if (stop.signal.aborted) throw stop.signal.reason;
  }
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

import assert from 'node:assert/strict';
import { execFile } from 'node:child_process';
import { EventEmitter, once } from 'node:events';
import { mkdtemp, readFile, rm, rmdir } from 'node:fs/promises';
import { createServer } from 'node:http';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';
import { openWifiLog, parseTiming, runTrials, sendCommand, summarize } from './http_trials.mjs';

test('parses timing records without treating ADC samples as trial results', () => {
  assert.equal(parseTiming('452625,512'), undefined);
  assert.equal(parseTiming('timing,ok,10,20,11'), undefined);
  assert.deepEqual(parseTiming('timing,ok,1000,51000,50000'),
    { status: 'ok', triggerUs: 1000, lightUs: 51000, delayUs: 50000 });
  assert.deepEqual(parseTiming('timing,timeout,123'), { status: 'timeout', triggerUs: 123 });
  assert.deepEqual(summarize([65100, 44300, 50900, 51000, 43500, 673400, 93300]),
    { median: 51000, worst: 673400 });
});

test('captures results that arrive before HTTP returns and reports invalid trials separately', async () => {
  const serial = new EventEmitter();
  const calls = [];
  const rows = [];
  await runTrials({ serial, trials: 2, settleMs: 1, signal: new AbortController().signal,
    send(action) {
      calls.push(action);
      if (action === 'on') {
        serial.emit('line', '1230,600');
        serial.emit('line', calls.length === 2 ? 'timing,ok,1000,51000,50000' : 'timing,no_dark_baseline,100000');
      }
      return calls.length * 1000;
    },
    report: (trial, result, receiverHttpUs) => rows.push([trial, result.status, result.delayUs, receiverHttpUs])
  });
  assert.deepEqual(calls, ['off', 'on', 'off', 'on']);
  assert.deepEqual(rows, [[1, 'ok', 50000, 2000], [2, 'no_dark_baseline', undefined, 4000]]);
  assert.equal(serial.listenerCount('line'), 0);
});

test('reads receiver timing from the HTTP response and supports older senders', async t => {
  let duration;
  const server = createServer((request, response) => {
    if (request.method !== 'PUT' || request.url !== '/send?protocol=http&action=on') {
      response.writeHead(400).end('Unexpected command');
      return;
    }
    if (duration !== undefined) response.setHeader('X-DMX-Receiver1-HTTP-Us', duration);
    response.end('HTTP command accepted by receiver.');
  });
  t.after(() => new Promise(resolve => server.close(resolve)));
  server.listen(0, '127.0.0.1');
  await once(server, 'listening');
  const origin = `http://127.0.0.1:${server.address().port}`;
  const signal = new AbortController().signal;
  duration = '625431';
  assert.equal(await sendCommand(origin, 'http', 'on', signal), 625431);
  duration = undefined;
  assert.equal(await sendCommand(origin, 'http', 'on', signal), undefined);
  duration = '625 ms';
  await assert.rejects(sendCommand(origin, 'http', 'on', signal), /invalid HTTP timing header/);
});

test('stops on HTTP failure rather than attributing a sensor result to the next trial', async () => {
  const serial = new EventEmitter();
  const calls = [];
  await assert.rejects(runTrials({ serial, trials: 2, settleMs: 1, signal: new AbortController().signal,
    async send(action) {
      calls.push(action);
      if (action === 'on') throw new Error('HTTP offline');
    },
    report: () => assert.fail('Unexpected result')
  }), /HTTP offline/);
  assert.deepEqual(calls, ['off', 'on']);
  assert.equal(serial.listenerCount('line'), 0);
});

test('Wi-Fi CLI retries a sensor download without resending ON and collects logs on sender timeout', async t => {
  async function listen(handler) {
    const server = createServer(handler);
    t.after(() => new Promise(resolve => server.close(resolve)));
    server.listen(0, '127.0.0.1');
    await once(server, 'listening');
    return `127.0.0.1:${server.address().port}`;
  }
  const sensorEvents = ['timing,ok,1,2,1'];
  const receiverEvents = ['receiver_http,99,dmx_applied,123,1,0'];
  let sensorDownloadFailed = false;
  const serveLog = events => (request, response) => {
    if (request.url !== '/timing-log') return response.writeHead(404).end();
    if (events === sensorEvents && events.length === 2 && !sensorDownloadFailed) {
      sensorDownloadFailed = true;
      return response.writeHead(503).end('Timing log temporarily unavailable');
    }
    response.setHeader('X-Timing-Boot', '1');
    response.end(events.map((line, index) => `${index + 1},${line}`).join('\n'));
  };
  const sensor = await listen(serveLog(sensorEvents));
  const receiver = await listen(serveLog(receiverEvents));
  const actions = [];
  let measurements = 0;
  const sender = await listen((request, response) => {
    const url = new URL(request.url, 'http://localhost');
    if (request.method !== 'PUT' || url.pathname !== '/send' || url.searchParams.get('protocol') !== 'http') {
      return response.writeHead(400).end('Unexpected request');
    }
    const action = url.searchParams.get('action');
    actions.push(action);
    receiverEvents.push(`receiver_http,${actions.length},dmx_applied,200,1,${action === 'on' ? 255 : 0}`,
      `receiver_http,${actions.length},response_returned,220,204`);
    if (action === 'on') {
      measurements++;
      sensorEvents.push(measurements === 1 ? 'timing,ok,1000,51000,50000' : 'timing,ok,60000,101000,41000');
    }
    if (measurements === 2 && action === 'on') {
      return response.writeHead(502).end('Receiver 1: PUT /dmx: HTTP client error -11 (read Timeout)');
    }
    response.setHeader('X-DMX-Receiver1-HTTP-Us', '30000');
    response.end('Accepted');
  });
  const dir = await mkdtemp(join(tmpdir(), 'dmx-timing-'));
  const trace = join(dir, 'trace.log');
  t.after(async () => {
    await rm(trace, { force: true });
    await rmdir(dir);
  });
  await assert.rejects(promisify(execFile)(process.execPath, [
    fileURLToPath(new URL('./http_trials.mjs', import.meta.url)),
    '--sender', sender, '--sensor', sensor, '--receiver', receiver,
    '--trials', '2', '--settle-ms', '1', '--trace', trace
  ], { timeout: 5000 }), error => {
    assert.equal(error.code, 1);
    assert.match(error.stderr, /PUT \/dmx: HTTP client error -11/);
    assert.deepEqual(error.stdout.trim().split('\n'), [
      'trial,status,trigger_us,light_us,delay_us,receiver_http_us',
      '1,ok,1000,51000,50000,30000'
    ]);
    return true;
  });
  assert.deepEqual(actions, ['off', 'on', 'off', 'on', 'off']);
  const lines = (await readFile(trace, 'utf8')).split('\n');
  assert.ok(lines.includes('sensor_log_retry,"HTTP 503"'));
  assert.ok(lines.includes('timing,ok,60000,101000,41000'));
  assert.ok(lines.includes('receiver_http,4,response_returned,220,204'));
  assert.ok(lines.includes('receiver_http,5,response_returned,220,204'));
  assert.ok(lines.some(line => line.startsWith('sender_error,on,')));
  assert.ok(!lines.includes(sensorEvents[0]));
  assert.ok(!lines.includes(receiverEvents[0]));
});

test('Wi-Fi log reader rejects records overwritten between downloads', async t => {
  let body = '1,timing,ok,1,2,1\n';
  const server = createServer((_, response) => response.writeHead(200, { 'X-Timing-Boot': '1' }).end(body));
  t.after(() => new Promise(resolve => server.close(resolve)));
  server.listen(0, '127.0.0.1');
  await once(server, 'listening');
  const download = openWifiLog(`http://127.0.0.1:${server.address().port}`, 'Sensor');
  const signal = new AbortController().signal;
  assert.deepEqual(await download(signal), []);
  body = '3,timing,ok,3,7,4\n';
  await assert.rejects(download(signal), /Sensor timing log lost records/);
});

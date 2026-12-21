import { execFile } from 'node:child_process';
import { appendFile, mkdir, readFile, writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { parseArgs, promisify } from 'node:util';
import { parseTiming } from './http_trials.mjs';

const run = promisify(execFile);
const runner = fileURLToPath(new URL('./http_trials.mjs', import.meta.url));
const csvHeader = 'trial,status,trigger_us,light_us,delay_us,receiver_http_us';
const graphFooter = '<text x="54" y="630" font-size="13" fill="#43536b">Whiskers show observed min/max. Runs with errors are listed in runs.csv.</text>';
const labels = { http: 'HTTP', artnet: 'Art-Net', espnow: 'ESP-NOW', mqtt: 'MQTT' };
const colors = { http: '#2563a6', artnet: '#08776c', espnow: '#6e4aa0', mqtt: '#a65316' };
const blocks = [
  ['http', 'artnet', 'mqtt', 'espnow'],
  ['artnet', 'espnow', 'http', 'mqtt'],
  ['espnow', 'mqtt', 'artnet', 'http'],
  ['mqtt', 'http', 'espnow', 'artnet']
];

function median(sorted) {
  const middle = Math.floor(sorted.length / 2);
  return sorted.length % 2 ? sorted[middle] : (sorted[middle - 1] + sorted[middle]) / 2;
}

function summarize(samples) {
  const sorted = samples.map(sample => sample.delayUs / 1000).sort((a, b) => a - b);
  const middle = Math.floor(sorted.length / 2);
  const q1 = median(sorted.slice(0, middle));
  const q3 = median(sorted.slice(-middle));
  return { min: sorted[0], q1, median: median(sorted), q3, iqr: q3 - q1, max: sorted.at(-1) };
}

function parseRows(stdout) {
  if (!stdout) return [];
  const [header, ...lines] = stdout.trim().split('\n');
  if (header !== csvHeader) throw new Error('Unexpected trial CSV header.');
  return lines.map(line => {
    const [trial, status, trigger, light, delay, http] = line.split(',');
    const delayUs = Number(delay);
    if (!/^[1-9]\d*$/.test(trial) || !/^\d+$/.test(trigger) ||
        (status === 'ok' ? !/^\d+$/.test(delay) || !Number.isSafeInteger(delayUs) ||
          Number(light) - Number(trigger) !== delayUs : !/^(timeout|no_dark_baseline|replaced)$/.test(status))) {
      throw new Error(`Unexpected trial CSV row: ${line}`);
    }
    return { status, delayUs, line: [trial, status, trigger, light, delay, http].join(',') };
  });
}

function graph(results, target, settleMs) {
  const ceiling = Math.max(...results.map(result => result.stats.max));
  const desired = ceiling / 8;
  const unit = 10 ** Math.floor(Math.log10(desired || 1));
  const tick = ([1, 2, 5, 10].find(factor => factor * unit >= desired) ?? 10) * unit;
  const top = Math.max(tick, Math.ceil(ceiling / tick) * tick);
  const y = ms => (490 - 350 * ms / top).toFixed(2);
  const svg = [
    '<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="650" viewBox="0 0 1000 650" role="img" aria-labelledby="title description">',
    '<title id="title">DMX trigger-to-light latency by protocol</title>',
    '<desc id="description">Individual measurements with interquartile boxes and median lines. Lower latency is better.</desc>',
    '<rect width="1000" height="650" fill="white"/>',
    '<g font-family="system-ui, sans-serif" fill="#192435">',
    '<text x="54" y="58" font-size="31" font-weight="700">DMX trigger-to-light latency</text>',
    `<text x="54" y="89" font-size="16" fill="#43536b">${target} valid trials per protocol · Four interleaved blocks · ${settleMs} ms settling time</text>`,
    '<text x="54" y="116" font-size="14" fill="#43536b">Dots: individual trials · Shaded box: middle 50% (Q1–Q3) · Line: median</text>',
    '<text x="48" y="315" font-size="15" text-anchor="middle" transform="rotate(-90 48 315)">Trigger-to-light delay (ms)</text>'
  ];
  for (let i = 0; i <= Math.round(top / tick); i++) {
    const ms = i * tick;
    svg.push(`<path d="M104 ${y(ms)}H950" stroke="${i ? '#e1e7ef' : '#8291a3'}"/>`,
      `<text x="92" y="${Number(y(ms)) + 4}" font-size="13" text-anchor="end">${Number(ms.toPrecision(6))}</text>`);
  }
  for (const [index, { protocol, samples, stats }] of results.entries()) {
    const center = 210 + index * 210;
    const color = colors[protocol];
    svg.push(`<g aria-label="${labels[protocol]}, median ${stats.median.toFixed(1)} ms">`,
      `<path d="M${center} ${y(stats.min)}V${y(stats.max)} M${center - 13} ${y(stats.min)}h26 M${center - 13} ${y(stats.max)}h26" stroke="${color}" opacity=".6"/>`,
      `<rect class="iqr" x="${center - 46}" y="${y(stats.q3)}" width="92" height="${Number(y(stats.q1)) - Number(y(stats.q3))}" rx="3" fill="${color}" fill-opacity=".12" stroke="${color}"/>`);
    samples.forEach(({ delayUs }, i) => svg.push(
      `<circle class="trial" cx="${center - 40 + (i * 37 % 81)}" cy="${y(delayUs / 1000)}" r="3" fill="${color}" fill-opacity=".62"><title>${labels[protocol]} sample ${i + 1}: ${(delayUs / 1000).toFixed(3)} ms</title></circle>`));
    svg.push(`<path d="M${center - 47} ${y(stats.median)}h94" stroke="#192435" stroke-width="2.8"/>`,
      `<text x="${center}" y="525" text-anchor="middle" font-size="18" font-weight="700" fill="${color}">${labels[protocol]}</text>`,
      `<text x="${center}" y="552" text-anchor="middle" font-size="15">Median ${stats.median.toFixed(1)} ms</text>`,
      `<text x="${center}" y="575" text-anchor="middle" font-size="14">IQR ${stats.iqr.toFixed(1)} ms</text>`,
      `<text x="${center}" y="598" text-anchor="middle" font-size="13" fill="#43536b">Max ${stats.max.toFixed(1)} ms</text>`, '</g>');
  }
  svg.push(graphFooter, '</g>', '</svg>');
  return `${svg.join('\n')}\n`;
}

function escapeXml(text) {
  return text.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;');
}

export async function addErrorReport(svg, directory) {
  const [header, ...runs] = (await readFile(join(directory, 'runs.csv'), 'utf8')).trim().split('\n');
  if (header !== 'round,protocol,attempt,requested,valid,invalid_sensor_results,exit_code' ||
      !svg.includes(graphFooter)) {
    throw new Error('Expected benchmark attempt records and an IQR graph without an error report.');
  }
  const failed = runs.map(line => line.split(',')).filter(run => run[6] !== '0');
  const measurements = [];
  for (const [round, protocol, attempt, , , , code] of failed) {
    if (!/^[1-4]$/.test(round) || !Object.hasOwn(labels, protocol) || !/^[1-4]$/.test(attempt) ||
        !/^\d+$/.test(code)) throw new Error('Invalid failed attempt in runs.csv.');
    const base = join(directory, `round-${round}-${protocol}-${attempt}`);
    const csv = await readFile(`${base}.csv`, 'utf8');
    const sensorErrors = new Map(parseRows(csv).filter(row => row.status !== 'ok')
      .map(row => [`${row.status},${row.line.split(',')[2]}`, row.status]));
    let trace;
    try {
      trace = await readFile(`${base}.log`, 'utf8');
    } catch (error) {
      if (error.code !== 'ENOENT') throw error;
      // A runner that fails at startup may not have opened its trace.
    }
    for (const line of trace?.split('\n') ?? []) {
      const event = parseTiming(line);
      if (event && event.status !== 'ok') sensorErrors.set(`${event.status},${event.triggerUs}`, event.status);
    }
    if (sensorErrors.size) measurements.push({ round, protocol, attempt, statuses: [...sensorErrors.values()] });
  }
  const report = [
    '<text x="54" y="630" font-size="13" fill="#43536b">Whiskers show observed min/max.</text>',
    '<path d="M54 650H950" stroke="#e1e7ef"/>',
    `<text x="54" y="682" font-size="19" font-weight="700">Sensor-confirmed measurement failures (${measurements.length} ${measurements.length === 1 ? 'run attempt' : 'run attempts'})</text>`,
    '<text x="54" y="706" font-size="13" fill="#43536b">Download errors and unconfirmed outcomes are not shown here. All failed attempts remain in runs.csv.</text>'
  ];
  let y = 735;
  for (const { round, protocol, attempt, statuses } of measurements) {
    report.push(`<text x="54" y="${y}" font-size="13" font-weight="600">${labels[protocol]} · Round ${round}, attempt ${attempt}</text>`);
    for (const status of new Set(statuses)) {
      const count = statuses.filter(value => value === status).length;
      report.push(`<text x="285" y="${y}" font-size="13">${escapeXml(status)} (${count} ${count === 1 ? 'trial' : 'trials'})</text>`);
      y += 18;
    }
    y += 9;
  }
  if (!measurements.length) report.push(`<text x="54" y="${y}" font-size="13">No sensor-confirmed failures.</text>`);
  const height = y + 24;
  return svg.replace(graphFooter, report.join('\n'))
    .replace('height="650" viewBox="0 0 1000 650"', `height="${height}" viewBox="0 0 1000 ${height}"`)
    .replace('height="650" fill="white"', `height="${height}" fill="white"`);
}

async function main() {
  const { values } = parseArgs({ options: {
    sender: { type: 'string' }, sensor: { type: 'string' }, receiver: { type: 'string' },
    output: { type: 'string' }, 'block-size': { type: 'string', default: '25' },
    'settle-ms': { type: 'string', default: '1000' }
  } });
  const blockSize = Number(values['block-size']);
  const settleMs = Number(values['settle-ms']);
  if (!values.sender || !values.sensor || !values.receiver || !values.output ||
      !Number.isSafeInteger(blockSize) || blockSize < 1 || blockSize > 31 ||
      !Number.isSafeInteger(settleMs) || settleMs < 1 || settleMs > 2147483647) {
    throw new Error('Set --sender, --sensor, --receiver and --output (a new directory); optionally --block-size (1–31) and --settle-ms.');
  }
  await mkdir(values.output);
  const output = name => join(values.output, name);
  await writeFile(output('runs.csv'), 'round,protocol,attempt,requested,valid,invalid_sensor_results,exit_code\n');
  await writeFile(output('samples.csv'), `round,protocol,attempt,${csvHeader}\n`);
  const samples = Object.fromEntries(Object.keys(labels).map(protocol => [protocol, []]));
  const errors = Object.fromEntries(Object.keys(labels).map(protocol => [protocol, 0]));
  for (const [index, protocols] of blocks.entries()) {
    const round = index + 1;
    for (const protocol of protocols) {
      let remaining = blockSize;
      for (let attempt = 1; remaining && attempt <= 4; attempt++) {
        const base = output(`round-${round}-${protocol}-${attempt}`);
        const args = [runner, '--sender', values.sender, '--sensor', values.sensor,
          '--receiver', values.receiver, '--protocol', protocol, '--trials', String(remaining),
          '--settle-ms', String(settleMs), '--trace', `${base}.log`];
        console.log(`Round ${round}/4: ${labels[protocol]}, requesting ${remaining} trials (attempt ${attempt}).`);
        let stdout, stderr, code = 0;
        try {
          ({ stdout, stderr } = await run(process.execPath, args));
        } catch (error) {
          if (!Number.isInteger(error.code)) throw error;
          ({ stdout, stderr, code } = error);
          errors[protocol]++;
        }
        await writeFile(`${base}.csv`, stdout);
        await writeFile(`${base}.stderr.log`, stderr);
        if (stderr) process.stderr.write(stderr);
        const rows = parseRows(stdout);
        const valid = rows.filter(row => row.status === 'ok');
        if (rows.length > remaining) throw new Error('Runner returned more rows than requested.');
        await appendFile(output('runs.csv'), `${round},${protocol},${attempt},${remaining},${valid.length},${rows.length - valid.length},${code}\n`);
        await appendFile(output('samples.csv'), rows.map(row => `${round},${protocol},${attempt},${row.line}\n`).join(''));
        samples[protocol].push(...valid);
        remaining -= valid.length;
      }
      if (remaining) throw new Error(`Round ${round}: ${labels[protocol]} still needs ${remaining} valid samples after four attempts. Partial logs are in ${values.output}.`);
    }
  }
  const target = 4 * blockSize;
  const results = Object.keys(labels).map(protocol => {
    if (samples[protocol].length !== target) throw new Error(`Unexpected sample count for ${labels[protocol]}.`);
    return { protocol, samples: samples[protocol], stats: summarize(samples[protocol]), unsuccessfulRuns: errors[protocol] };
  });
  const summary = results.map(({ protocol, stats, unsuccessfulRuns }) =>
    [protocol, target, ...Object.values(stats).map(value => value.toFixed(3)), unsuccessfulRuns].join(','));
  await writeFile(output('summary.csv'), `protocol,valid,min_ms,q1_ms,median_ms,q3_ms,iqr_ms,max_ms,runs_with_errors\n${summary.join('\n')}\n`);
  await writeFile(output('protocol-latency-iqr.svg'), await addErrorReport(graph(results, target, settleMs), values.output));
  console.log(`Saved ${target} valid trials per protocol and the IQR graph in ${values.output}.`);
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  main().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
  });
}

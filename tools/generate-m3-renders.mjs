import { execFileSync } from 'node:child_process';
import { readFileSync, writeFileSync, mkdirSync, copyFileSync } from 'node:fs';
import { createHash } from 'node:crypto';

// Orchestration and measurements only. Patch data, notes, timing and audio are C++.
const executable = 'build/native/natura-render';
const catalog = JSON.parse(execFileSync(executable, ['--catalog'], { encoding: 'utf8' })).filter(p=>p.index>=12);
const local = 'renders/m3', published = 'web/public/renders/m3';
for (const directory of [local, published]) mkdirSync(directory, { recursive: true });
const escape = text => text.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('"', '&quot;');
const notes = [
  'Listen for a gentle shared filter breath across the chord and slow stereo movement.',
  'Listen for hollow pulse motion and a regular looping contour without harsh clicks.',
  'Listen for dotted filter steps, smooth pitch drift and useful wheel depth.',
  'Listen for key-restarted movement that fades into a clear, wide triangle cloud.',
  'Listen for classic wheel vibrato and filter motion without losing the bass centre.',
  'Listen for a bright, textured audio-rate edge and a controlled second-filter contour.'
];
const results = [];
for (const patch of catalog) {
  const file = patch.name.toLowerCase().replaceAll(' ', '-') + '.wav';
  execFileSync(executable, ['--demo', '--patch', String(patch.index), '--quality', 'ultra', '--seed', '123', '--sr', '48000', '--seconds', '6', '--out', `${local}/${file}`]);
  const data = readFileSync(`${local}/${file}`);
  if (data.toString('ascii', 0, 4) !== 'RIFF' || data.readUInt16LE(20) !== 3 || data.readUInt16LE(22) !== 2 || data.readUInt32LE(24) !== 48000 || data.length !== 2304044) throw Error('Invalid render: ' + file);
  let peak = 0, sum = 0, square = 0;
  const count = (data.length - 44) / 8;
  for (let offset = 44; offset < data.length; offset += 8) {
    const sample = data.readFloatLE(offset);
    if (!Number.isFinite(sample) || !Number.isFinite(data.readFloatLE(offset + 4))) throw Error('Invalid audio: ' + file);
    peak = Math.max(peak, Math.abs(sample), Math.abs(data.readFloatLE(offset + 4))); sum += sample; square += sample * sample;
  }
  if (peak < .001 || peak > 1) throw Error('Render level out of bounds: ' + file);
  const result = { ...patch, file, seconds: count / 48000, peakDbFS: 20 * Math.log10(peak), rmsDbFS: 10 * Math.log10(square / count), dc: sum / count, sha256: createHash('sha256').update(data).digest('hex'), listen: notes[patch.index-12] };
  results.push(result); copyFileSync(`${local}/${file}`, `${published}/${file}`);
}
const metadata = JSON.stringify({ sampleRate: 48000, format: 'stereo float32 WAV', oversampling: 8, seed: 123, results }, null, 2) + '\n';
for (const directory of [local, published]) writeFileSync(`${directory}/metrics.json`, metadata);
const index = '# Milestone 3 listening renders\n\nSix new original C++ basic patches. Six seconds each, 48 kHz stereo float WAV, Ultra 8x, seed 123. No normalization or effects. Original Milestone 1 examples remain at ../m1/index.html. Start quietly.\n\n' + results.map(p => `- [${p.name}](${p.file}) · peak ${p.peakDbFS.toFixed(2)} dBFS · RMS ${p.rmsDbFS.toFixed(2)} dBFS. ${p.listen}`).join('\n') + '\n\nThese are engineering audition fixtures, not the Milestone 8 factory bank. See metrics.json for file hashes and measurements.\n';
for (const directory of [local, published]) writeFileSync(`${directory}/INDEX.md`, index);
const tokens = readFileSync('web/src/generated/tokens.css', 'utf8');
copyFileSync('node_modules/@fontsource/barlow/files/barlow-latin-400-normal.woff2', `${published}/barlow.woff2`);
copyFileSync('node_modules/@fontsource/barlow/LICENSE', `${published}/FONT-LICENSE.txt`);
writeFileSync(`${published}/index.html`, `<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Natura · Modulation listening room</title>
<style>
@font-face{font-family:Barlow;src:url(barlow.woff2) format('woff2');font-display:swap}
${tokens}
*{box-sizing:border-box}body{margin:0;background:var(--color-panel);color:var(--color-text);font:var(--size-body)/1.6 var(--font-body)}main{max-width:var(--size-content);margin:auto;padding:var(--space-xl)}h1{font-size:var(--size-title)}h2{font-size:var(--size-heading)}a{color:var(--color-active)}p{margin:var(--space-sm) 0}article{padding:var(--space-xl);margin:var(--space-lg) 0;background:var(--color-raised);border:var(--size-rule) solid var(--color-line);border-radius:var(--radius-card)}audio{width:100%;margin:var(--space-lg) 0}small{color:var(--color-muted);font-size:var(--size-small)}a:focus-visible{outline:var(--size-focus) solid var(--color-active);outline-offset:var(--space-xs)}
</style></head><body><main><p>DJ NATURAL SELECTION · EMBRYO 0.3.0</p><h1>Modulation listening room</h1><p><a href="/">Open the playable synth</a></p><p>Start with a low listening level. These six original sounds exercise LFO shapes and triggers, looping contours, pulse-width motion, classic wheel modulation and audio-rate routes.</p><p>Each six-second example is rendered by the same C++ engine at 48 kHz, Ultra 8x. No effects or loudness normalization are applied. The live preview uses High 4x. MIDI and computer keyboards play the live preview. The sequencer, effects and designed panel arrive in later milestones.</p>
${results.map(p => `<article><h2>${escape(p.name)}</h2><p>${escape(p.description)}</p><audio controls preload="metadata" src="${p.file}">Your browser can download this WAV below.</audio><p>${escape(p.listen)}</p><small>Peak ${p.peakDbFS.toFixed(2)} dBFS · RMS ${p.rmsDbFS.toFixed(2)} dBFS · 6 seconds</small><p><a href="${p.file}" download>Download ${escape(p.name)} WAV</a></p></article>`).join('\n')}
<p>Listen for steady tone, a full low end, smooth motion and quiet note releases. Report the sound name, browser and any clicks, fizz or weak spots.</p><p><a href="metrics.json">Measurements and file hashes</a> · <a href="FONT-LICENSE.txt">Font license</a></p></main></body></html>\n`);
console.log(results.map(p => `${p.name}: peak ${p.peakDbFS.toFixed(2)} dBFS, RMS ${p.rmsDbFS.toFixed(2)} dBFS`).join('\n'));

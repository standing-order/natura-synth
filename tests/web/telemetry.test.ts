import {it,expect} from 'vitest';
import {readFileSync} from 'node:fs';
import {instantiate} from '../../engine-wasm/abi';
import {parameters} from '../../web/src/generated/parameters';
import {modulation} from '../../web/src/generated/modulation';
import {NOTE_OFFSET,TELEMETRY_WIDTH,LIVE_OFFSET,SOURCE_OFFSET,STATE_OFFSET,TIMING_OFFSET,SOUND_OFFSET} from '../../web/src/audio/ring';
import {telemetryLayout} from '../../tools/telemetry-layout.mjs';
import definitions from '../../params/parameters.json';

it('the clock and profiling tools read the same state and sequencer offsets as the UI',()=>{
  expect(telemetryLayout(definitions)).toEqual({state:STATE_OFFSET,timing:TIMING_OFFSET});
});
it('history restores the sound stamp and the normalized Evolve telemetry',()=>{
  const e=instantiate(new WebAssembly.Module(readFileSync('web/public/engine/natura-wasm.wasm')),48000);
  const data=new Float64Array(e.memory.buffer,e.natura_telemetry(),TELEMETRY_WIDTH);
  const read=()=>{e.natura_update_telemetry();return [data[SOUND_OFFSET],data[SOUND_OFFSET+1]];};
  expect(read()).toEqual([0,-1]);
  const length=e.natura_snapshot_export();
  expect(length).toBeGreaterThan(0);
  expect(e.natura_document_apply(length,1,0,51)).toBe(1);
  expect(read()).toEqual([51,-1]);
  expect(e.natura_document_apply(0,1,0,52)).toBe(0);
  expect(read()).toEqual([51,-1]);
  for(const slot of [0,1])expect(e.natura_evolve_parent(length,slot)).toBe(1);
  expect(e.natura_evolve_enable(1,53)).toBe(1);
  expect(read()).toEqual([53,0]);
  const evolve=parameters.findIndex(p=>p.id==='selection.evolve');
  e.natura_set_power(1);
  expect(e.natura_set_parameter(evolve,parameters[evolve].max*.75)).toBe(1);
  e.natura_render(2048);
  expect(read()[1]).toBeCloseTo(.75,4);
  expect(e.natura_evolve_enable(0,54)).toBe(1);
  expect(read()).toEqual([54,-1]);
  expect(e.natura_seq_command(22,0,0,0,0,0,0)).toBe(1);
  expect(read()).toEqual([53,.75]);
  expect(e.natura_seq_command(23,0,0,0,0,0,0)).toBe(1);
  expect(read()).toEqual([54,-1]);
});
it('packed telemetry matches the C++ getters without per-field boundary calls in the render callback',()=>{
  const e=instantiate(new WebAssembly.Module(readFileSync('web/public/engine/natura-wasm.wasm')),48000);
  e.natura_load_patch(12);e.natura_set_seed(123);e.natura_set_power(1);e.natura_hold_fixture();e.natura_render(1024);e.natura_update_telemetry();
  expect(e.natura_telemetry_count()).toBe(TELEMETRY_WIDTH);
  const data=new Float64Array(e.memory.buffer,e.natura_telemetry(),TELEMETRY_WIDTH);
  expect(data[1]).toBe(e.natura_peak());expect(data[2]).toBe(e.natura_rms());expect(data[36]).toBe(e.natura_note());expect(data[37]).toBe(e.natura_voice_level());expect(data[38]).toBe(e.natura_event_errors());expect(data[39]).toBe(e.natura_current_patch());expect(data[40]).toBe(e.natura_active_voices());expect(data[41]).toBe(e.natura_steals());expect(data[42]).toBe(e.natura_keyboard_octave());expect(data[43]).toBe(e.natura_keyboard_velocity());
  const left=new Float32Array(e.memory.buffer,e.natura_left(),128);
  for(let i=0;i<32;i++){expect(data[4+i]).toBe(left[i*4]);expect(data[48+i]).toBe(e.natura_voice_led(i));}
  for(let i=0;i<parameters.length;i++){expect(data[80+i]).toBe(e.natura_parameter_target(i));expect(data[LIVE_OFFSET+i]).toBe(e.natura_mod_value(8,i,0));}
  for(let i=0;i<modulation.sources.length;i++)expect(data[SOURCE_OFFSET+i]).toBe(e.natura_mod_value(11,i,0));
  for(let i=0;i<3;i++)expect(data[STATE_OFFSET+i]).toBe(e.natura_mod_value(12+i,0,0));
});
it('four-octave key banks and held-note masks come from C++ including sustain',()=>{
  const e=instantiate(new WebAssembly.Module(readFileSync('web/public/engine/natura-wasm.wasm')),48000);
  expect(e.natura_panel_key_count(3)).toBe(48);expect(e.natura_panel_key_note(3,0)).toBe(48);expect(e.natura_panel_key_note(3,47)).toBe(95);
  expect(e.natura_panel_key_count(8)).toBe(20);expect(e.natura_panel_key_note(8,19)).toBe(127);expect(e.natura_panel_key_note(8,20)).toBe(0);
  e.natura_set_power(1);e.natura_screen(48,100);e.natura_screen(60,100);e.natura_screen(64,100);e.natura_render(128);e.natura_update_telemetry();
  const data=new Float64Array(e.memory.buffer,e.natura_telemetry(),TELEMETRY_WIDTH);
  expect(data[NOTE_OFFSET+1]).toBe((1<<16)|(1<<28));expect(data[NOTE_OFFSET+2]).toBe(1);
  e.natura_midi(0xb0,64,127,0,0,0);e.natura_screen(48,0);e.natura_screen(60,0);e.natura_screen(64,0);e.natura_render(128);e.natura_update_telemetry();
  expect(data[NOTE_OFFSET+1]).toBe((1<<16)|(1<<28));expect(data[NOTE_OFFSET+2]).toBe(1);
  e.natura_midi(0xb0,64,0,0,0,0);e.natura_render(128);e.natura_update_telemetry();expect(Array.from(data.slice(NOTE_OFFSET,NOTE_OFFSET+4))).toEqual([0,0,0,0]);
});

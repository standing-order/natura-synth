import {it,expect} from 'vitest';
import {readFileSync} from 'node:fs';
import {instantiate} from '../../engine-wasm/abi';
import {parameters} from '../../web/src/generated/parameters';
import {modulation} from '../../web/src/generated/modulation';
import {TELEMETRY_WIDTH,LIVE_OFFSET,SOURCE_OFFSET,STATE_OFFSET} from '../../web/src/audio/ring';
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

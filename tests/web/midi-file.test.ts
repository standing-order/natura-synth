import {it,expect} from 'vitest';
import {readFileSync} from 'node:fs';
import {instantiate} from '../../engine-wasm/abi';
it('WASM MIDI primitives round trip long note lists with zero-duration gates',()=>{
  const e=instantiate(new WebAssembly.Module(readFileSync('web/public/engine/natura-wasm.wasm')),48000);
  expect(e.natura_midi_file_config(1024,174,7,8)).toBe(1);
  for(let i=0;i<1024;i++)expect(e.natura_midi_file_set(i,i*6000,i%5*1200,48+i%36,32+i%96,i%16)).toBe(1);
  const length=e.natura_midi_file_write();expect(length).toBeGreaterThan(8000);expect(length).toBeLessThan(e.natura_midi_file_capacity());expect(e.natura_midi_file_read(length)).toBe(1);expect(e.natura_midi_file_value(0,0)).toBe(1024);
  for(let i=0;i<1024;i++){expect(e.natura_midi_file_value(4,i)).toBe(i*6000);expect(e.natura_midi_file_value(5,i)).toBe(i%5*1200);expect(e.natura_midi_file_value(6,i)).toBe(48+i%36);expect(e.natura_midi_file_value(7,i)).toBe(32+i%96);expect(e.natura_midi_file_value(8,i)).toBe(i%16);}
  expect(e.natura_midi_file_read(length-1)).toBe(0);const bytes=new Uint8Array(e.memory.buffer,e.natura_midi_file_buffer(),length);bytes[12]=0;bytes[13]=1;expect(e.natura_midi_file_read(length)).toBe(0);
});
it('WASM pattern MIDI export contains note events from the C++ sequencer',()=>{
  const e=instantiate(new WebAssembly.Module(readFileSync('web/public/engine/natura-wasm.wasm')),48000);expect(e.natura_seq_command(12,1,0,0,0,0,0)).toBe(1);e.natura_render(1024);
  const length=e.natura_pattern_midi_export(0,123);expect(length).toBeGreaterThan(100);expect(e.natura_midi_file_read(length)).toBe(1);expect(e.natura_midi_file_value(0,0)).toBeGreaterThan(12);expect(e.natura_midi_file_value(1,0)).toBeCloseTo(92,2);
});

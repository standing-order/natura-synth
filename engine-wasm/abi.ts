export interface WasmEngine extends WebAssembly.Exports {
  memory: WebAssembly.Memory;
  _initialize: () => void;
  natura_init: (sampleRate: number) => number;
  natura_init_quality: (sampleRate: number, factor: number) => number;
  natura_set_parameter: (index: number, value: number) => number;
  natura_set_power: (enabled: number) => void;
  natura_render: (frames: number) => number;
  natura_left: () => number;
  natura_right: () => number;
  natura_input_left: () => number;
  natura_input_right: () => number;
  natura_midi: (status: number, one: number, two: number, stamp: number, performance: number, context: number) => number;
  natura_host_frame: (frame: number) => void;
  natura_keyboard: (key: number, down: number) => number;
  natura_keyboard_count: () => number;
  natura_keyboard_code: (key: number) => number;
  natura_keyboard_octave: () => number;
  natura_keyboard_velocity: () => number;
  natura_active_voices: () => number;
  natura_voice_led: (voice: number) => number;
  natura_steals: () => number;
  natura_parameter_target: (parameter: number) => number;
  natura_peak: () => number;
  natura_rms: () => number;
  natura_note_on: (note: number, velocity: number, offset: number) => number;
  natura_note_off: (note: number, offset: number) => number;
  natura_screen: (note: number, velocity: number) => number;
  natura_panic: () => void;
  natura_hold_fixture: () => number;
  natura_play_demo: () => number;
  natura_set_seed: (seed: number) => void;
  natura_load_patch: (patch: number) => number;
  natura_note: () => number;
  natura_voice_level: () => number;
  natura_event_errors: () => number;
  natura_current_patch: () => number;
  natura_parameter_count: () => number;
  natura_patch_count: () => number;
  natura_patch_name: (patch: number) => number;
  natura_patch_description: (patch: number) => number;
  natura_patch_value: (patch: number, parameter: number) => number;
  natura_audition_count: () => number;
  natura_audition_note: (key: number) => number;
  natura_audition_name: (key: number) => number;
  natura_mod_command: (op:number,a:number,b:number,c:number,d:number,e:number,f:number)=>number;
  natura_mod_value: (kind:number,a:number,b:number)=>number;
  natura_macro_label: (macro:number)=>number;
  natura_state_buffer: ()=>number;
  natura_state_capacity: ()=>number;
  natura_macro_label_set: (macro:number,bytes:number)=>number;
  natura_mappings_export: ()=>number;
  natura_mappings_import: (bytes:number)=>number;
  natura_telemetry:()=>number;
  natura_telemetry_count:()=>number;
  natura_update_telemetry:()=>void;
}
export function instantiate(module: WebAssembly.Module, rate: number): WasmEngine {
  const instance = new WebAssembly.Instance(module, {
    env: { abort: () => { throw new Error('WASM engine aborted'); } },
    wasi_snapshot_preview1: { proc_exit: () => { throw new Error('WASM engine exited'); } },
  });
  const engine = instance.exports as WasmEngine;
  engine._initialize?.();
  if (!engine.natura_init(rate)) throw new Error('Unsupported audio sample rate');
  return engine;
}

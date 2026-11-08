import type { ParameterId } from '../generated/parameters';
export interface AudioStatus {
  powered: boolean;
  sampleRate: number;
  latencyMs: number;
  transport: 'SharedArrayBuffer' | 'MessagePort';
}
export interface BasicPatch {
  index: number;
  name: string;
  description: string;
  values: Float64Array;
}
export interface AuditionKey { note: number; label: string; }
export interface ModulationState {
  revision:number;
  sequence:number;
  mappingRevision:number;
  routes:{source:number;destination:number;via:number;curve:number}[];
  macros:{label:string;targets:{destination:number;low:number;high:number}[]}[];
  mappings:{slot:number;parameter:number;cc:number;channel:number;scope:number;low:number;high:number}[];
  ranges:{low:number;high:number}[];
  armed:boolean;
}
// This interface grows with implemented milestones. There are no fake note,
// pattern, patch or selection methods before their C++ implementations exist.
export interface EngineBridge {
  benchmark(trials: number, progress: (completed: number, total: number) => void,quick?:boolean): Promise<BenchmarkReport>;
  cancelBenchmark(): void;
  setPower(enabled: boolean): Promise<AudioStatus>;
  setParameter(id: ParameterId, value: number): void;
  beginGesture(id: ParameterId): void;
  endGesture(id: ParameterId): void;
  getPatches(): readonly BasicPatch[];
  getAuditionKeys(): readonly AuditionKey[];
  loadPatch(index: number): readonly number[];
  noteOn(note: number, velocity?: number): void;
  noteOff(note: number): void;
  playDemo(): void;
  panic(): void;
  keyboard(code: string, down: boolean): boolean;
  connectMidi(): Promise<readonly {id: string; name: string}[]>;
  selectMidi(id: string): void;
  disconnectMidi(): void;
  connectInput(): Promise<string>;
  disconnectInput(): void;
  readTelemetry(into: Float64Array): boolean;
  dispose(): Promise<void>;
  getModulationState():ModulationState|undefined;
  setRoute(slot:number,source:number,destination:number,via:number,curve:number):void;
  assignModulation(source:number,destination:number):void;
  setMacroTarget(macro:number,slot:number,destination:number,low:number,high:number):void;
  assignMacro(macro:number,destination:number):void;
  setMacroLabel(macro:number,label:string):void;
  learnMidi(parameter:number,perPatch:boolean,omni:boolean,low:number,high:number):void;
  cancelLearn():void;
  removeMapping(slot:number):void;
  setMappingRange(slot:number,low:number,high:number):void;
  exportMappings():Promise<string>;
  importMappings(text:string):Promise<void>;
}
export interface BenchmarkPatch {
  patch: number;
  name: string;
  wallSeconds: number[];
  medianWallAudioPercent: number;
  memoryBytes: number;
  peak: number;
}
export interface BenchmarkReport {
  engineSha256: string;
  appVersion: string;
  date: string;
  userAgent: string;
  sampleRate: number;
  oversampling: number;
  block: number;
  audioSeconds: number;
  warmupSeconds: number;
  trials: number;
  methodology: string;
  results: BenchmarkPatch[];
}

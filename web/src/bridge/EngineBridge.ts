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
// This interface grows with implemented milestones. There are no fake note,
// pattern, patch or selection methods before their C++ implementations exist.
export interface EngineBridge {
  benchmark(trials: number, progress: (completed: number, total: number) => void): Promise<BenchmarkReport>;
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

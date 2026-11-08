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
  readTelemetry(into: Float64Array): boolean;
  dispose(): Promise<void>;
}

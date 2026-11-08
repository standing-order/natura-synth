import type { ParameterId } from '../generated/parameters';
export interface AudioStatus {
  powered: boolean;
  sampleRate: number;
  latencyMs: number;
  transport: 'SharedArrayBuffer' | 'MessagePort';
}
// This interface grows with implemented milestones. There are no fake note,
// pattern, patch or selection methods before their C++ implementations exist.
export interface EngineBridge {
  setPower(enabled: boolean): Promise<AudioStatus>;
  setParameter(id: ParameterId, value: number): void;
  beginGesture(id: ParameterId): void;
  endGesture(id: ParameterId): void;
  readTelemetry(into: Float64Array): boolean;
  dispose(): Promise<void>;
}

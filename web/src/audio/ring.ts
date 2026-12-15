import { parameters } from '../generated/parameters';
import { modulation } from '../generated/modulation';
// Single producer / single consumer. Publish payload before the write index.
// Each direction has its own queue; neither endpoint writes the other's index.
export const CAPACITY = 256;
export function createRing(width: number): SharedArrayBuffer {
  return new SharedArrayBuffer(16 + CAPACITY * width * Float64Array.BYTES_PER_ELEMENT);
}
export class Ring {
  private readonly indices: Int32Array;
  private readonly data: Float64Array;
  constructor(buffer: SharedArrayBuffer, private readonly width: number) {
    if (buffer.byteLength !== 16 + CAPACITY * width * 8) throw new Error('Invalid ring buffer');
    this.indices = new Int32Array(buffer, 0, 4);
    this.data = new Float64Array(buffer, 16);
  }
  requestPanic(): void { Atomics.store(this.indices, 2, 1); }
  takePanic(): boolean { return Atomics.exchange(this.indices, 2, 0) !== 0; }
  write(values: ArrayLike<number>): boolean {
    const head = Atomics.load(this.indices, 0);
    const next = (head + 1) % CAPACITY;
    if (next === Atomics.load(this.indices, 1)) return false;
    for (let i = 0; i < this.width; i++) this.data[head * this.width + i] = values[i];
    Atomics.store(this.indices, 0, next);
    return true;
  }
  read(into: Float64Array): boolean {
    const tail = Atomics.load(this.indices, 1);
    if (tail === Atomics.load(this.indices, 0)) return false;
    for (let i = 0; i < this.width; i++) into[i] = this.data[tail * this.width + i];
    Atomics.store(this.indices, 1, (tail + 1) % CAPACITY);
    return true;
  }
}
export const COMMAND_WIDTH = 10;
export const LIVE_OFFSET = 80 + parameters.length;
export const SOURCE_OFFSET = LIVE_OFFSET + parameters.length;
export const STATE_OFFSET = SOURCE_OFFSET + modulation.sources.length;
export const TIMING_OFFSET = STATE_OFFSET + 4;
export const NOTE_OFFSET = TIMING_OFFSET + 12;
// Sound stamp restored by Undo/Redo, then the live Evolve blend (-1 when inactive).
export const SOUND_OFFSET = NOTE_OFFSET + 4;
export const TELEMETRY_WIDTH = SOUND_OFFSET + 2;
export const MIDI_WIDTH = 4;
export const Op = { Power: 1, Parameter: 2, NoteOn: 3, NoteOff: 4, Panic: 5, Demo: 6, Patch: 7, Midi: 8, Keyboard: 9, Modulation: 10, Sequencer: 11, Effects: 12 } as const;

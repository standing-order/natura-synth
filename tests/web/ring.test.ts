import { describe, it, expect } from 'vitest';
import { Ring, createRing, CAPACITY } from '../../web/src/audio/ring';
describe('SPSC ring', () => {
  it('preserves order through repeated wraparound and refuses overflow', () => {
    const buffer = createRing(4), producer = new Ring(buffer, 4), consumer = new Ring(buffer, 4);
    const output = new Float64Array(4);
    for (let loop = 0; loop < 10; loop++) {
      expect(consumer.read(output)).toBe(false);
      for (let i = 0; i < CAPACITY - 1; i++) expect(producer.write([i, -i, i + 0.25, loop])).toBe(true);
      expect(producer.write([999, 0, 0, 0])).toBe(false);
      for (let i = 0; i < CAPACITY - 1; i++) { expect(consumer.read(output)).toBe(true); expect([...output]).toEqual([i, -i, i + 0.25, loop]); }
    }
  });
  it('delivers panic even when the command queue is full', () => { const buffer=createRing(4),producer=new Ring(buffer,4),consumer=new Ring(buffer,4); for(let i=0;i<CAPACITY-1;i++)expect(producer.write([1,2,3,4])).toBe(true); producer.requestPanic(); expect(consumer.takePanic()).toBe(true);expect(consumer.takePanic()).toBe(false); });
  it('rejects malformed buffers', () => { expect(() => new Ring(new SharedArrayBuffer(16), 4)).toThrow(); });
});

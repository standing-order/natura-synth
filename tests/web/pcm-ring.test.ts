import {it,expect} from 'vitest';
import {PcmRing} from '../../web/src/audio/pcm-ring';
for(const shared of [false,true])it(`PCM delivery preserves stereo ordering and reports overflow (${shared?'shared':'fallback'})`,()=>{
  const buffer=shared?new SharedArrayBuffer(32+8*2*4):new ArrayBuffer(32+8*2*4),ring=new PcmRing(buffer);ring.store(2,1);
  ring.push(new Float32Array([1,2,3]),new Float32Array([-1,-2,-3]));expect(Array.from(ring.drain(2))).toEqual([1,-1,2,-2]);
  ring.push(new Float32Array([4,5,6,7,8,9,10]),new Float32Array([-4,-5,-6,-7,-8,-9,-10]));expect(Array.from(ring.drain())).toEqual([3,-3,4,-4,5,-5,6,-6,7,-7,8,-8,9,-9,10,-10]);
  ring.push(new Float32Array(9),new Float32Array(9));expect(ring.load(3)).toBe(1);expect(ring.load(2)).toBe(0);expect(ring.drain().length).toBe(0);
});

import {describe,it,expect} from 'vitest';
import {QuantumWatchdog} from '../../engine-wasm/quantum-watchdog';

describe('audio host quantum watchdog',()=>{
  it('keeps fixed storage and counts a continuous offset clock exactly',()=>{
    const w=new QuantumWatchdog(),buffer=w.records.buffer;w.power(true);
    for(let i=0;i<100000;i++){w.observe(512+i*128,i*128,i);w.end(512+i*128,512+i*128,(i+1)*128,i+1);}
    expect(w.gaps).toBe(0);expect(w.count).toBe(0);expect(w.records.buffer).toBe(buffer);expect(w.records.byteLength).toBe(384);
  });
  it('retains both errors when a repeated frame is followed by catch-up',()=>{
    const w=new QuantumWatchdog();w.power(true);w.observe(512,0,0);w.observe(512,128,1);w.observe(768,256,2);
    expect(w.gaps).toBe(2);expect(w.count).toBe(2);expect(w.report().records).toEqual([1,512,512,512,128,1,1,512,768,768,256,2]);
    expect(w.lastFrame-512).toBe(256); // Zero net divergence must not erase either error.
  });
  it('bounds history while retaining the first events and latest overflow',()=>{
    const w=new QuantumWatchdog();w.power(true);w.observe(0,0,0);
    for(let i=1;i<=20;i++)w.observe(i*256,i*128,i);
    expect(w.gaps).toBe(20);expect(w.count).toBe(20);expect(w.report().records).toHaveLength(48);expect(w.records[1]).toBe(0);expect(w.records[44]).toBe(5120);
    w.power(false);w.observe(9000,0,0);expect(w.gaps).toBe(20);w.power(true);w.observe(15000,0,0);expect(w.gaps).toBe(0);expect(w.count).toBe(0);
  });
  it('separately records a clock change inside one callback',()=>{
    const w=new QuantumWatchdog();w.power(true);w.observe(256,0,0);w.end(256,384,128,1);w.observe(384,128,1);
    expect(w.gaps).toBe(0);expect(w.count).toBe(1);expect(w.report().records).toEqual([2,256,256,384,128,1]);
  });
});

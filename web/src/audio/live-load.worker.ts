// Passive wall-budget sampling. Only this non-audio worker waits or reads a
// clock. The audio callback publishes two preallocated atomic stores.
const scope=self as unknown as {onmessage:((event:{data:{buffer:SharedArrayBuffer}})=>void)|null;postMessage:(data:unknown)=>void};
scope.onmessage=({data}:{data:{buffer:SharedArrayBuffer}})=>{
  const state=new Int32Array(data.buffer);
  let seed=crypto.getRandomValues(new Uint32Array(1))[0]||1;
  let samples=0,busy=0,start=performance.now();
  const windows:{samples:number;busy:number;seconds:number}[]=[];
  while(Atomics.load(state,0)===1){
    // Independent jitter avoids locking to a 128-frame render period. Waiting
    // here uses no CPU between samples and never blocks the render thread.
    seed^=seed<<13;seed^=seed>>>17;seed^=seed<<5;
    Atomics.wait(state,0,1,.25+(seed>>>0)/4294967296*1.5);
    if(Atomics.load(state,0)!==1)break;
    busy+=Atomics.load(state,1)!==0?1:0;samples++;
    const now=performance.now();
    if(now-start>=1000){
      windows.push({samples,busy,seconds:(now-start)/1000});if(windows.length>5)windows.shift();
      const total=windows.reduce((a,w)=>({samples:a.samples+w.samples,busy:a.busy+w.busy,seconds:a.seconds+w.seconds}),{samples:0,busy:0,seconds:0});
      scope.postMessage({percent:100*total.busy/total.samples,samples:total.samples,seconds:total.seconds});
      samples=busy=0;start=now;
    }
  }
};

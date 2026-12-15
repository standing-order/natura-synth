import {decode} from './identity';

// One illustration job at a time. Visible instruments outrank small portraits.
// Requests for the same organism share a plate. Never block the audio worker.
export type Plate=ImageBitmap|HTMLCanvasElement;
const cache=new Map<string,Plate>();
type Paint=(image:Plate)=>void;
const pending=new Map<string,Set<Paint>>();
const priority=new Set<string>();
let worker:Worker|undefined,busy='',fallback=typeof OffscreenCanvas==='undefined';
function deliver(code:string,image:Plate){
  const listeners=pending.get(code);
  pending.delete(code);priority.delete(code);busy='';
  cache.set(code,image);
  // An active canvas may still reference an evicted bitmap.
  if(cache.size>18)cache.delete(cache.keys().next().value!);
  listeners?.forEach(fn=>fn(image));
  next();
}
function next(){
  if(busy)return;
  const code=priority.keys().next().value??pending.keys().next().value;
  if(!code)return;
  busy=code;
  if(!fallback){
    try{
      if(!worker){
        worker=new Worker(new URL('./illustrate.worker.ts',import.meta.url),{type:'module'});
        worker.onmessage=({data})=>deliver(data.code,data.image);
        worker.onerror=()=>{worker?.terminate();worker=undefined;fallback=true;busy='';next();};
      }
      worker.postMessage(code);
      return;
    }catch{fallback=true;}
  }
  void import('./plate').then(({paintPlate})=>{
    const canvas=document.createElement('canvas');
    canvas.width=960;canvas.height=536;
    paintPlate(canvas,decode(code));deliver(code,canvas);
  });
}
export function portrait(code:string,fn:Paint,featured=false){
  const existing=cache.get(code);
  if(existing){cache.delete(code);cache.set(code,existing);fn(existing);return ()=>{};}
  let listeners=pending.get(code);
  if(!listeners){listeners=new Set();pending.set(code,listeners);}
  listeners.add(fn);
  if(featured)priority.add(code);
  next();
  return ()=>{
    listeners.delete(fn);
    if(!listeners.size&&busy!==code){pending.delete(code);priority.delete(code);}
  };
}

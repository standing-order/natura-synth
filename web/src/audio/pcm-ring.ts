// PCM delivery only. Sample production and musical timing remain in C++.
// A bounded ring is allocated before recording starts. push() creates no
// objects/views, calls no timers, and never posts from the audio callback.
export class PcmRing {
  readonly header:Int32Array;
  readonly samples:Float32Array;
  readonly capacity:number;
  private readonly shared:boolean;
  constructor(readonly buffer:SharedArrayBuffer|ArrayBuffer){
    this.header=new Int32Array(buffer,0,8);this.samples=new Float32Array(buffer,32);this.capacity=this.samples.length/2;this.shared=typeof SharedArrayBuffer!=='undefined'&&buffer instanceof SharedArrayBuffer;
  }
  load(index:number):number{return this.shared?Atomics.load(this.header,index):this.header[index];}
  store(index:number,value:number):void{if(this.shared)Atomics.store(this.header,index,value);else this.header[index]=value;}
  push(left:Float32Array,right:Float32Array):void {
    if(this.load(2)!==1)return;
    const write=this.load(0)>>>0,read=this.load(1)>>>0,count=left.length;
    if(((write-read)>>>0)+count>this.capacity){this.store(3,1);this.store(2,0);return;}
    for(let i=0;i<count;i++){const at=((write+i)%this.capacity)*2;this.samples[at]=left[i];this.samples[at+1]=right[i];}
    this.store(0,(write+count)|0);
  }
  // Consumer-side allocations are permitted, always outside process().
  drain(maxFrames=4096):Float32Array {
    const read=this.load(1)>>>0,write=this.load(0)>>>0,count=Math.min((write-read)>>>0,maxFrames),out=new Float32Array(count*2);
    for(let i=0;i<count;i++){const at=((read+i)%this.capacity)*2;out[i*2]=this.samples[at];out[i*2+1]=this.samples[at+1];}
    this.store(1,(read+count)|0);return out;
  }
}
export function createPcmRing(rate:number,shared:boolean):PcmRing {const bytes=32+rate*10*2*4;return new PcmRing(shared?new SharedArrayBuffer(bytes):new ArrayBuffer(bytes));}

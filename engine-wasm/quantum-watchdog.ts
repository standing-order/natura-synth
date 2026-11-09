// Host-clock diagnostics only. Musical timing remains in the C++ engine.
// All storage exists before rendering; observe/end allocate nothing.
export class QuantumWatchdog {
  readonly records=new Float64Array(8*6);
  count=0;
  gaps=0;
  lastFrame=-1;
  monitoring=false;
  power(enabled:boolean):void {
    if(enabled&&!this.monitoring){this.count=0;this.gaps=0;this.lastFrame=-1;}
    this.monitoring=enabled;
  }
  private record(kind:number,previous:number,entry:number,exit:number,frames:number,quanta:number):void {
    const at=Math.min(this.count++,7)*6;
    this.records[at]=kind;this.records[at+1]=previous;this.records[at+2]=entry;
    this.records[at+3]=exit;this.records[at+4]=frames;this.records[at+5]=quanta;
  }
  observe(frame:number,frames:number,quanta:number):void {
    if(this.monitoring&&this.lastFrame>=0&&frame!==this.lastFrame+128){
      this.record(1,this.lastFrame,frame,frame,frames,quanta);
      this.gaps+=Math.abs(frame-this.lastFrame-128)/128;
    }
    this.lastFrame=frame;
  }
  end(entry:number,exit:number,frames:number,quanta:number):void {
    if(this.monitoring&&entry!==exit)this.record(2,entry,entry,exit,frames,quanta);
  }
  report(){return {count:this.count,fields:['kind','previousHostFrame','entryHostFrame','exitHostFrame','renderedFrames','renderedQuanta'],kinds:{1:'between-callback discontinuity',2:'host frame changed inside callback'},records:Array.from(this.records.slice(0,Math.min(this.count,8)*6))};}
}

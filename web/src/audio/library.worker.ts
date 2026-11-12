import {instantiate} from '../../../engine-wasm/abi';
let module:WebAssembly.Module|undefined;
self.onmessage=async({data})=>{
  try{
    module??=await WebAssembly.compileStreaming(fetch('/engine/natura-wasm.wasm'));
    const e=instantiate(module,48000),encoder=new TextEncoder(),decoder=new TextDecoder();
    const bytes=new Uint8Array(e.memory.buffer,e.natura_document_buffer(),e.natura_document_capacity());
    const put=(text:string)=>{const input=encoder.encode(text);if(input.length>bytes.length)throw Error('This document exceeds the 2 MB file limit.');bytes.set(input);return input.length;};
    let size=0;
    if(data.action==='read'){
      size=e.natura_document_read(put(data.text));if(!size){const count=e.natura_document_error();throw Error(decoder.decode(bytes.subarray(0,count))||'Invalid Natura file.');}
    }else{
      new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),data.snapshot.length).set(data.snapshot);
      if(data.action==='tuning'){
        if(!e.natura_tuning_import(data.snapshot.length,put(JSON.stringify(data.files)))){const count=e.natura_document_error();throw Error(decoder.decode(bytes.subarray(0,count))||'Invalid tuning file.');}
      }else size=e.natura_document_write(data.snapshot.length,Number(data.project),put(JSON.stringify(data.metadata)));if(data.action!=='tuning'&&!size)throw Error('The document or metadata could not be saved.');
    }
    const text=decoder.decode(bytes.subarray(0,size));const count=e.natura_candidate_export();if(!count)throw Error('The prepared state could not be read.');
    const snapshot=new Float64Array(e.memory.buffer,e.natura_snapshot_buffer(),count).slice();
    self.postMessage({ok:true,text,snapshot});
  }catch(cause){self.postMessage({ok:false,error:cause instanceof Error?cause.message:String(cause)});}
};

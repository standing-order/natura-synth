// Original ZIP32 STORE codec: no compression or dependency. Library content
// stays ordinary UTF-8 files that standard ZIP tools can extract.
const crcTable=Uint32Array.from({length:256},(_,n)=>{for(let i=0;i<8;i++)n=(n>>>1)^((n&1)?0xedb88320:0);return n>>>0;});
function crc(bytes:Uint8Array):number{let value=0xffffffff;for(const b of bytes)value=crcTable[(value^b)&255]^(value>>>8);return (value^0xffffffff)>>>0;}
export function zip(files:{name:string;text:string}[]):Blob{
  const encoder=new TextEncoder(),chunks:Uint8Array[]=[],directory:Uint8Array[]=[];let offset=0,centralSize=0;
  if(files.length>65535)throw Error('Too many files for a ZIP backup.');
  for(const file of files){const name=encoder.encode(file.name),bytes=encoder.encode(file.text);if(name.length>65535||offset+bytes.length>0xffffffff)throw Error('The backup exceeds ZIP32 limits.');const sum=crc(bytes),header=new Uint8Array(30+name.length),h=new DataView(header.buffer);h.setUint32(0,0x04034b50,true);h.setUint16(4,20,true);h.setUint16(6,0x800,true);h.setUint32(14,sum,true);h.setUint32(18,bytes.length,true);h.setUint32(22,bytes.length,true);h.setUint16(26,name.length,true);header.set(name,30);
    const central=new Uint8Array(46+name.length),c=new DataView(central.buffer);c.setUint32(0,0x02014b50,true);c.setUint16(4,20,true);c.setUint16(6,20,true);c.setUint16(8,0x800,true);c.setUint32(16,sum,true);c.setUint32(20,bytes.length,true);c.setUint32(24,bytes.length,true);c.setUint16(28,name.length,true);c.setUint32(42,offset,true);central.set(name,46);chunks.push(header,bytes);directory.push(central);offset+=header.length+bytes.length;centralSize+=central.length;
  }
  const end=new Uint8Array(22),e=new DataView(end.buffer);e.setUint32(0,0x06054b50,true);e.setUint16(8,files.length,true);e.setUint16(10,files.length,true);e.setUint32(12,centralSize,true);e.setUint32(16,offset,true);return new Blob([...chunks,...directory,end] as BlobPart[],{type:'application/zip'});
}
export function unzip(input:Uint8Array):{name:string;text:string}[]{
  const files:{name:string;text:string}[]=[],seen=new Set<string>(),decoder=new TextDecoder('utf-8',{fatal:true}),v=new DataView(input.buffer,input.byteOffset,input.byteLength);let at=0,total=0;
  while(at+4<=input.length&&v.getUint32(at,true)===0x04034b50){if(at+30>input.length)throw Error('Truncated ZIP header.');const flags=v.getUint16(at+6,true),method=v.getUint16(at+8,true),size=v.getUint32(at+18,true),raw=v.getUint32(at+22,true),n=v.getUint16(at+26,true),extra=v.getUint16(at+28,true),start=at+30+n+extra;
    if((flags&~0x800)||method!==0||size!==raw||size>2*1024*1024||start+size>input.length||files.length>=2048||(total+=size)>128*1024*1024)throw Error('Choose an uncompressed Natura library backup within 128 MB.');
    const name=decoder.decode(input.subarray(at+30,at+30+n));if(!/^[a-zA-Z0-9_-]+\.(natura|naturaproj|json)$/.test(name)||seen.has(name))throw Error('The ZIP has an unsafe or duplicate filename.');seen.add(name);const bytes=input.subarray(start,start+size);if(crc(bytes)!==v.getUint32(at+14,true))throw Error('The backup failed its checksum.');files.push({name,text:decoder.decode(bytes)});at=start+size;
  }
  if(!files.length||at+4>input.length||v.getUint32(at,true)!==0x02014b50)throw Error('The ZIP backup has no valid directory.');return files;
}

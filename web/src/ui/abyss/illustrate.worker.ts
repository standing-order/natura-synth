import {decode} from './identity';
import {paintPlate} from './plate';

self.onmessage=({data:code}:MessageEvent<string>)=>{
  const canvas=new OffscreenCanvas(960,536);
  paintPlate(canvas,decode(code));
  const image=canvas.transferToImageBitmap();
  self.postMessage({code,image},{transfer:[image]});
};

export interface OfflineState {message:string;ready:boolean;update:boolean;bytes:number;}
export async function startOffline(changed:(state:OfflineState)=>void):Promise<()=>void> {
  let disposed=false,registration:ServiceWorkerRegistration|undefined;
  const unavailable={message:'Offline storage is unavailable. Keep this page online.',ready:false,update:false,bytes:0};
  if(import.meta.env.DEV){changed({...unavailable,message:'Offline storage is available in the built instrument.'});return()=>{};}
  if(!('serviceWorker' in navigator)||!window.isSecureContext){changed(unavailable);return()=>{};}
  const refresh=async(repair=false)=>{
    const worker=registration?.active;
    if(!worker){changed({...unavailable,message:registration&&!registration.installing&&!registration.waiting?'Offline download failed. Stay online and reload to retry.':'Preparing offline files. Keep this page open.'});return;}
    const channel=new MessageChannel();
    const timeout=setTimeout(()=>{channel.port1.close();if(!disposed)changed({...unavailable,message:'Offline files could not be verified. Stay online and reopen Settings.'});},10000);
    channel.port1.onmessage=({data})=>{clearTimeout(timeout);channel.port1.close();if(!disposed)changed({message:data.ready?'Ready offline: instrument, factory sounds, help and PDFs.':'Offline files are incomplete. Stay online and choose Repair offline files.',ready:data.ready===true,bytes:Number(data.bytes)||0,update:!!registration?.waiting});};
    worker.postMessage({type:repair===true?'REPAIR_OFFLINE':'VERIFY_OFFLINE'},[channel.port2]);
  };
  const check=()=>{void refresh();},repair=()=>{changed({...unavailable,message:'Repairing offline files. Keep this page online.'});void refresh(true);};
  try{
    changed({...unavailable,message:'Preparing offline files. Keep this page open.'});
    registration=await navigator.serviceWorker.register('/sw.js',{updateViaCache:'none'});
    const watch=(worker:ServiceWorker|null)=>worker?.addEventListener('statechange',()=>{if(worker.state==='installed'||worker.state==='activated')void refresh();if(worker.state==='redundant'&&!disposed){if(registration?.active)void refresh();else changed({...unavailable,message:'Offline download failed. Stay online and reload to retry.'});}});
    registration.addEventListener('updatefound',()=>watch(registration?.installing??null));watch(registration.installing);
    if(registration.active||(!registration.installing&&!registration.waiting))await refresh();
    navigator.serviceWorker.addEventListener('controllerchange',check);
    window.addEventListener('natura-offline-check',check);window.addEventListener('natura-offline-repair',repair);
    window.addEventListener('online',check);
    window.addEventListener('offline',check);
  }catch{if(!disposed)changed({...unavailable,message:'Offline download failed or storage is full. Stay online and reload to retry.'});}
  return()=>{disposed=true;navigator.serviceWorker.removeEventListener('controllerchange',check);window.removeEventListener('natura-offline-check',check);window.removeEventListener('natura-offline-repair',repair);window.removeEventListener('online',check);window.removeEventListener('offline',check);};
}

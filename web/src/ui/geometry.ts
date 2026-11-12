// UI geometry only. Sound and parameter targets still belong to EngineBridge.
export const knobRotation=(position:number)=>-135+position*270;
export const knobPoint=(position:number,radius=27)=>{const angle=(-225+position*270)*Math.PI/180;return {x:32+radius*Math.cos(angle),y:32+radius*Math.sin(angle)};};
export function knobArc(low:number,high:number){if(low===high)return '';const a=knobPoint(low),b=knobPoint(high);return `M${a.x} ${a.y}A27 27 0 ${Math.abs(high-low)*270>180?1:0} ${high>=low?1:0} ${b.x} ${b.y}`;}

// A refresh faster than 60 Hz must not double meter/telemetry work. Missed slots are skipped.
export const visualFrameSlot=(timestamp:number,rate=60)=>Math.floor(timestamp*rate/1000);

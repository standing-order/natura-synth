<script lang="ts">
  import {onMount} from 'svelte';
  import {tokens} from '../generated/tokens';
  import {baseCode,decode,pair} from './abyss/identity';
  import {portrait,type Plate} from './abyss/portraits';
  import {ocean,surface,type Scene} from './abyss/current';

  let {code,reduced=false}:{code:string;reduced?:boolean}=$props();
  let element:HTMLCanvasElement=$state()!;
  let scene=$state.raw<Scene>();
  let fallback=$state(false);
  const ends=$derived(pair(code));
  let loaded='',frame=0,lastTime=0,clock=0,glow=0,blend=-1,stillFrame=false;
  let signal=0,cut=.6,res=0,drive=0,tail=0;

  onMount(()=>{
    try{scene=ocean(element);}
    catch{fallback=true;}
    return ()=>{scene?.release();};
  });
  function useCanvas(node:HTMLCanvasElement){
    if(fallback)scene=surface(node);
    const lost=()=>{fallback=true;};
    node.addEventListener('webglcontextlost',lost);
    return {destroy:()=>node.removeEventListener('webglcontextlost',lost)};
  }
  $effect(()=>{
    const renderer=scene,key=code;
    if(!renderer)return;
    const [a,b]=ends??[baseCode(key),baseCode(key)];
    let first:Plate|undefined,second:Plate|undefined;
    loaded='';
    function ready(){
      if(first&&second&&renderer){
        renderer.load(first,second,decode(a).form,decode(b).form);
        loaded=key;stillFrame=false;lastTime=0;
        paint(performance.now(),true);
      }
    }
    const cancelA=portrait(a,image=>{first=image;if(a===b)second=image;ready();},true);
    const cancelB=a!==b?portrait(b,image=>{second=image;ready();},true):undefined;
    return ()=>{cancelA();cancelB?.();};
  });

  // Use the existing UI clock and engine meters. Never read the audio graph here.
  export function level(peak:number,rms:number,brightness:number,edge:number,roughness:number,decay:number){
    signal=Math.min(1,Math.sqrt(Math.max(0,peak*1.45+rms*3.5)));
    cut=brightness;res=edge;drive=roughness;tail=decay;
  }
  export function morph(amount:number){blend=amount;}
  export function paint(now:number,force=false){
    if(!scene||loaded!==code)return;
    const mix=ends?Math.max(0,blend):0;
    if(reduced&&stillFrame&&!force&&element.dataset.blend===String(blend))return;
    const dt=Math.max(0,now-lastTime);
    const hz=signal>.01||glow>.01?tokens.abyss['living-hz']:tokens.abyss['quiet-hz'];
    if(!force&&!reduced&&dt<1000/hz-1)return;
    lastTime=now;
    if(!reduced){
      clock+=Math.min(dt,100)*.001;
      const decay=tokens.abyss['glow-decay']*(1+.75*tail);
      glow+=(signal-glow)*(1-Math.exp(-dt/(signal>glow?36:decay)));
    }else glow=0;
    stillFrame=reduced;
    scene.draw(clock,glow,mix,reduced,cut,res,drive,tail);
    element.dataset.frame=String(++frame);
    element.dataset.pulse=glow.toFixed(3);
    element.dataset.blend=String(blend);
  }
</script>

{#key fallback}
  <canvas bind:this={element} use:useCanvas class="abyss-form" width="960" height="536" aria-hidden="true"
    data-organism={baseCode(code)} data-species={decode(code).form} data-parent-a={ends?.[0]} data-parent-b={ends?.[1]}
    data-frame="0" data-pulse="0" data-blend="-1"></canvas>
{/key}

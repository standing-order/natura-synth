<script lang="ts">
  import {onMount} from 'svelte';
  let canvas:HTMLCanvasElement,context:CanvasRenderingContext2D|null=null,width=0,height=0,gain=1,frame=0;
  export function paint(data?:Float64Array){
    if(!context)return;
    context.setTransform(1,0,0,1,0,0);context.clearRect(0,0,width,height);
    if(data){
      // Autoscale only this drawing. The adjacent peak meter always shows the
      // absolute level, and no UI value is sent to audio.
      let peak=0;
      for(let i=0;i<32;i++)peak=Math.max(peak,Math.abs(data[4+i]));
      gain=Math.min(12,.85/Math.max(peak,.01));
      context.beginPath();
      for(let i=0;i<32;i++){const px=i*width/31,py=height*(.5-data[4+i]*gain*.5);if(i)context.lineTo(px,py);else context.moveTo(px,py);}
      context.stroke();canvas.dataset.frame=String(++frame);
    }
  }
  onMount(()=>{
    context=canvas.getContext('2d');
    const configure=()=>{
      const rect=canvas.getBoundingClientRect(),ratio=devicePixelRatio||1,style=getComputedStyle(canvas);
      width=Math.max(1,Math.round(rect.width*ratio));height=Math.max(1,Math.round(rect.height*ratio));canvas.width=width;canvas.height=height;
      if(context){context.strokeStyle=style.getPropertyValue('--color-active').trim();context.lineJoin='round';context.lineWidth=ratio*parseFloat(style.getPropertyValue('--instrument-edge'));}
    };
    const resize=new ResizeObserver(configure),theme=new MutationObserver(configure);resize.observe(canvas);theme.observe(document.documentElement,{attributes:true,attributeFilter:['data-theme','data-direction']});theme.observe(canvas.closest('.panel-workspace')!,{attributes:true,attributeFilter:['style']});window.addEventListener('resize',configure);configure();
    return()=>{resize.disconnect();theme.disconnect();window.removeEventListener('resize',configure);};
  });
</script>
<div class="scope-frame"><svg class="panel-scope" viewBox="0 0 310 160" role="img" aria-label="Live voice waveform" preserveAspectRatio="none"><path d="M0 80H310"/></svg><canvas class="scope-trace" bind:this={canvas} aria-hidden="true" data-frame="0"></canvas></div>

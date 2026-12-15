<script lang="ts">
  import {portrait} from './portraits';
  import {baseCode,decode} from './identity';
  let {code}:{code:string}=$props();
  let canvas:HTMLCanvasElement;
  $effect(()=>{
    const key=baseCode(code);
    return portrait(key,image=>{
      const ctx=canvas.getContext('2d');
      if(ctx){ctx.clearRect(0,0,canvas.width,canvas.height);ctx.drawImage(image,0,0,canvas.width,canvas.height);}
    });
  });
</script>
<canvas class="offspring" aria-hidden="true" data-species={decode(code).form} data-organism={baseCode(code)} bind:this={canvas} width="240" height="134"></canvas>

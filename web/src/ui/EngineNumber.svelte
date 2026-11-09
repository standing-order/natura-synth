<script lang="ts">
  let {label,value,min,max,step=1,revision,change}:{label:string;value:number;min:number;max:number;step:number|string;revision:number;change:(value:number)=>void}=$props();
  let focused=$state(false),draft=$state(''),pendingAt=$state<number|null>(null);
  $effect(()=>{if(pendingAt!==null&&revision>pendingAt)pendingAt=null;});
  function commit(event:Event){const input=event.currentTarget as HTMLInputElement;if(Number.isFinite(input.valueAsNumber)){pendingAt=revision;change(input.valueAsNumber);}}
</script>
<input aria-label={label} type="number" {min} {max} {step} value={focused||pendingAt!==null?draft:value}
  onfocus={()=>{draft=String(value);focused=true;}} oninput={(e)=>draft=e.currentTarget.value} onchange={commit} onblur={()=>focused=false} />

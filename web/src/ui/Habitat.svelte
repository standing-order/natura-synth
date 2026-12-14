<script lang="ts">
  // A static, original engraving. One shared definition per plate keeps the
  // fern's repeated leaflets out of the animation loop.
  let {family=''}:{family?:string}=$props();
  let moon=$derived(['Bass','Drone','FX','Percussion'].includes(family));
  let haze=$derived(['Pad','Keys','Strings','Brass'].includes(family));
  const id = $props.id();
  const link = (part: string) => '#' + id + part;
  const ink = (part: string) => 'url(' + link(part) + ')';
  const leaves = Array.from({length: 25}, (_, i) => {
    const t = i / 25;
    const x = 60*t*t + 13*t, y = -201*t;
    const width = (1-t)**.5 * (.56 + .55*Math.sin(t*Math.PI)) * (1 + .06*Math.cos(i*3));
    return { x,y,width,angle: 20+29*t };
  });
  const dust = Array.from({length: 61}, (_,i)=>({x: (41*i*i+127*i)%710, y:(29*i*i+63*i)%191,r:i%6===0?1.3:.55}));
</script>

<svg class="habitat" class:moon class:haze viewBox="0 0 760 320" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
  <defs>
    <linearGradient id={id+'sky'} x2=".9" y2=".4">
      <stop stop-color="var(--instrument-bark)"/>
      <stop offset=".6" stop-color="var(--instrument-teal)"/>
      <stop offset="1" stop-color="var(--instrument-dusk)"/>
    </linearGradient>
    <linearGradient id={id+'sun'} x2="0" y2="1">
      <stop stop-color="var(--instrument-gleam)"/><stop offset="1" stop-color="var(--instrument-spore)"/>
    </linearGradient>
    <linearGradient id={id+'mist'}>
      <stop stop-color="var(--instrument-bark)"/>
      <stop offset=".38" stop-color="var(--instrument-bark)" stop-opacity=".9"/>
      <stop offset=".69" stop-color="var(--instrument-bark)" stop-opacity="0"/>
    </linearGradient>
    <path id={id+'pinna'} d="M0 0 Q6 -9 26 -10 T66 -22 Q46 -2 32 -1 T0 0Z"/>
    <g id={id+'frond'}>
      <path d="M-4 53 Q-3 26 0 0Q7 -101 73 -201M73 -201Q79 -214 96 -223" stroke="currentColor" stroke-width="2.4" fill="none"/>
      {#each leaves as leaf}
        <g transform={'translate('+leaf.x+' '+leaf.y+') scale('+leaf.width+')'}>
          <use href={link('pinna')} transform={'rotate('+(16-leaf.angle)+')'}/>
          <use href={link('pinna')} transform={'translate(0 -3) scale(-.86 1) rotate('+(-18-leaf.angle)+')'}/>
        </g>
      {/each}
    </g>
    <g id={id+'blade'}>
      <path d="M0 0Q-56 -71 12 -168Q32 -111 0 0" fill="currentColor"/>
      <path d="M0 0Q-17 -63 12 -168M-5 -50L-20 -73M-6 -67L-19 -87M-5 -83L-16 -102M-4 -101L-10 -117M-6 -70L12 -96M-5 -86L11 -111M-1 -103L12 -128" stroke="var(--instrument-bark)" stroke-width="1.2" fill="none"/>
    </g>
    <pattern id={id+'hatch'} width="5" height="5" patternTransform="rotate(35)" patternUnits="userSpaceOnUse">
      <path d="M0 0V5" stroke="var(--instrument-bark)" stroke-width="1.5"/>
    </pattern>
    <path id={id+'peak'} d="M55 259L258 112L284 126L301 111L368 157L415 139L438 143L451 135L519 162L555 147L650 180L760 97V320H0Z"/>
  </defs>
  <path d="M0 0H760V320H0Z" fill={ink('sky')}/>
  <g fill="var(--instrument-plate)">
    {#each dust as star}<circle cx={star.x} cy={star.y} r={star.r}/>{/each}
  </g>
  <g fill="none" stroke="var(--instrument-plate)" opacity=".65">
    <circle cx="501" cy="121" r="90" stroke-width=".7"/>
    <circle cx="501" cy="121" r="95" stroke-dasharray="1 5"/>
    <path d="M501 4V38M390 121H423M579 121H611M362 60h14m-7 -7v14M632 35h12m-6 -6v12" stroke-width=".7"/>
    <path d="M357 183Q440 3 667 4M470 169Q566 13 744 59" opacity=".6" stroke-dasharray="2 4"/>
  </g>
  <circle cx="501" cy="121" r="73" fill={ink('sun')}/>
  {#if moon}<circle cx="527" cy="102" r="69" fill="var(--instrument-teal)"/>{/if}
  <g stroke="var(--instrument-teal)" opacity=".66">
    {#each Array.from({length:12}) as _,i}<path d={'M424 '+(110+5*i)+'h154'} stroke-width={.3+.18*i}/>{/each}
  </g>
  <use href={link('peak')} fill="var(--instrument-mist)"/>
  <use href={link('peak')} fill={ink('hatch')}/>
  <path fill="var(--instrument-dusk)" d="M0 190L311 172L395 143L470 193L576 159L607 132L619 139L716 87L760 149V320H0Z"/>
  <path fill="var(--instrument-teal)" d="M0 201L295 137L433 206L514 175L619 218L760 141V320H0Z"/>
  <g fill="none" stroke="var(--instrument-fern)" stroke-width=".72">
    {#each Array.from({length:33}) as _,i}
      <path opacity={.73-i*.012} d={'M0 '+(119+i*8)+'Q160 '+(204+i*1.5)+' 254 '+(170+i*5)+'C357 '+(131+i*6)+' 410 '+(304-i*.45)+' 506 '+(214+i*3)+'S646 '+(266+i*3)+' 760 '+(100+i*7)}/>
    {/each}
  </g>
  <path d="M0 241Q213 164 350 263T760 215V320H0Z" fill="var(--instrument-bark)"/>
  <g color="var(--instrument-bark)" fill="currentColor">
    <use href={link('frond')} transform="translate(664 311) rotate(-22) scale(1.37)"/>
    <use href={link('frond')} transform="translate(694 310) rotate(15) scale(1.48)"/>
    <use href={link('frond')} transform="translate(588 350) rotate(-48) scale(.94)"/>
    <use href={link('frond')} transform="translate(406 361) rotate(-48) scale(.65)"/>
    <use href={link('frond')} transform="translate(717 285) rotate(-10) scale(.92)"/>
  </g>
  <g color="var(--instrument-fern)" fill="currentColor">
    <use href={link('frond')} transform="translate(634 319) rotate(-11) scale(.98)"/>
    <use href={link('frond')} transform="translate(611 325) rotate(-61) scale(.75)"/>
    <use href={link('frond')} transform="translate(694 359) rotate(19) scale(1.16)"/>
    <use href={link('frond')} transform="translate(458 337) rotate(-69) scale(.38)"/>
  </g>
  <g color="var(--instrument-dusk)">
    {#each [0,1,2,3,4,5] as i}<use href={link('blade')} transform={'translate(661 356) rotate('+(-72+27*i)+') scale('+(i%2?.84:1.12)+')'}/>{/each}
  </g>
  <g fill="none" stroke="var(--instrument-spore)" stroke-width="2">
    <path d="M501 330Q589 259 561 209C544 179 509 192 518 211C524 225 544 214 536 204Q532 199 529 206M691 322Q682 256 719 201Q732 183 721 178Q707 173 712 190"/>
  </g>
  <path d="M0 0H760V320H0Z" fill={ink('mist')}/>
</svg>

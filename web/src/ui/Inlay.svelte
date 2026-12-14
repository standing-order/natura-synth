<script lang="ts">
  const id=$props.id();
</script>
<svg viewBox="0 0 36 624" class="inlay" aria-hidden="true">
  <defs>
    <g id={id+'leaf'}>
      <path d="M0 0Q-3 -12 10 -22Q14 -9 0 0ZM0 0Q6 -10 9 -19M3 -6L2 -11M5 -10L9 -13"/>
    </g>
  </defs>
  {#each [0,1,2] as n}
    <g transform={'translate(0 '+(n*184+36)+')'}>
      <path d="M18 184C40 123 -4 76 18 0M15 116Q9 108 11 96M15 64Q21 59 25 40M23 151Q25 132 30 125M19 180Q11 173 8 158"/>
      <use href={'#'+id+'leaf'} transform="translate(12 96) scale(-.8 1)"/>
      <use href={'#'+id+'leaf'} transform="translate(24 44) scale(.72 .8)"/>
      <use href={'#'+id+'leaf'} transform="translate(9 161) scale(-.65 .93)"/>
      <use href={'#'+id+'leaf'} transform="translate(14 85)"/>
      <use href={'#'+id+'leaf'} transform="translate(20 151) scale(-1.13 .8)"/>
      <use href={'#'+id+'leaf'} transform="translate(13 36) scale(-.8 1.24)"/>
      <circle cx="30" cy="124" r="1.6"/><circle cx="13" cy="50" r="2.5"/>
      <circle cx="21" cy="106" r="1.4"/><circle cx="24" cy="101" r="1"/>
    </g>
  {/each}
</svg>

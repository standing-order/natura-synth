<script lang="ts">
  const paths = {
    play:'M6 4l13 8-13 8Z', stop:'M5 5h14v14H5Z', record:'M19 12a7 7 0 1 1-14 0 7 7 0 0 1 14 0',
    restart:'M5 5v14M19 5 8 12l11 7Z', next:'M9 5l7 7-7 7', previous:'M15 5l-7 7 7 7',
    undo:'M9 5 3 11l6 6M3 11h11q7 0 7 8', redo:'M15 5l6 6-6 6M21 11H10q-7 0-7 8',
    save:'M4 3h12l4 4v14H4ZM8 3v6h7V3M8 21v-7h8v7',
    bank:'M4 5h3v15H4ZM10 4v16m4-15 5 14m-2-15 5 14',
    power:'M12 2v10M6 5a9 9 0 1 0 12 0',
    settings:'M3 6h5m4 0h9M3 12h11m4 0h3M3 18h5m4 0h9M8 4h4v4H8Zm6 6h4v4h-4ZM8 16h4v4H8Z',
    close:'M5 5l14 14M19 5 5 19',
    edit:'M5 4v16M12 4v16M19 4v16M3 10h4M10 15h4M17 7h4',
    perform:'M2 12h3l3-8 4 16 4-13 3 5h3',
    sun:'M16 12a4 4 0 1 1-8 0 4 4 0 0 1 8 0M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2',
    moon:'M20 15A9 9 0 0 1 9 4 9 9 0 1 0 20 15Z',
    breed:'M4 3c0 11 16 7 16 18M20 3c0 11-16 7-16 18M6 7h12M6 17h12',
    mutate:'M3 20Q19 19 19 4Q4 4 3 20ZM3 20l11-11M8 15v-4',
    evolve:'M19 8a8 8 0 1 0 1 6M19 3v5h-5M8 12h8m-4-4v8',
    favorite:'M12 20 4 12C-2 6 7 0 12 7c5-7 14-1 8 5Z',
    mod:'M4 6h5l6 12h5M4 18h5l6-12h5', lfo:'M1 12Q6-4 12 12T23 12',
    seq:'M3 18v-5h6V8h6v6h6V4', arp:'M3 17h4m3-6h4m3-6h4',
    voice:'M4 10v4m4-9v14m4-16v18m4-14v10m4-8v6', fx:'M12 3v18m-5-14v10m-5-7v4m15-7v10m5-7v4',
    tune:'M6 3v7a6 6 0 0 0 12 0V3m-6 13v6',
  };
  let {name}:{name:keyof typeof paths}=$props();
</script>
<svg viewBox="0 0 24 24" aria-hidden="true" class="panel-icon" stroke-linecap="round" stroke-linejoin="round">
  <path d={paths[name]} fill={['play','stop','record'].includes(name)?'currentColor':'none'}/>
</svg>

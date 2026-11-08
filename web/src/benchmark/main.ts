import { mount } from 'svelte';
import '@fontsource/barlow/400.css';
import '@fontsource/barlow/600.css';
import '@fontsource/barlow-condensed/600.css';
import '@fontsource/ibm-plex-mono/500.css';
import '../generated/tokens.css';
import '../ui/style.css';
import Benchmark from './Benchmark.svelte';
mount(Benchmark, { target: document.getElementById('app')! });

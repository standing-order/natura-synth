import {it,expect} from 'vitest';
// This Node-only compiler never evaluates raw HTML or untrusted protocols.
import {html,expand} from '../../tools/docs/markdown.mjs';
it('help renders literal markup safely and permits only explicit link protocols',()=>{
 const result=html('# Guide\n\n<img src=x onerror=alert(1)>\n\n[unsafe](javascript:alert(1)) [safe](/help/)\n\n![remote](https://example.com/tracker.png)');
 expect(result).toContain('&lt;img');expect(result).not.toContain('<img src=x');expect(result).not.toContain('href="javascript:');expect(result).toContain('href="/help/"');expect(result).not.toContain('src="https://');
});
it('help includes cannot read outside Markdown in the docs tree',()=>{
 for(const path of ['../.vercel/.env.preview.local','/etc/passwd','licenses/npm-notices.txt','../../README.md'])expect(()=>expand(path)).toThrow('Help includes must stay');
 expect(expand('USER_MANUAL.md')).toContain('selection.evolve');
});

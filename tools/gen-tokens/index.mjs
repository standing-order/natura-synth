import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
const tokens = JSON.parse(readFileSync('brand/tokens.json', 'utf8'));
const { version } = JSON.parse(readFileSync('package.json', 'utf8'));
mkdirSync('web/src/generated', { recursive: true });
const declarations=(group,values)=>Object.entries(values).map(([key,value])=>`  --${group}-${key.replaceAll('.', '-')}: ${value};`).join('\n');
const base=Object.entries(tokens).filter(([group])=>group!=='themes').map(([group,values])=>declarations(group,values)).join('\n');
const themes=Object.entries(tokens.themes??{}).map(([name,colors])=>`[data-theme="${name}"] {\n${declarations('color',colors)}\n}`).join('\n');
writeFileSync('web/src/generated/tokens.css', '/* Generated. Do not edit. */\n:root {\n'+base+'\n}\n'+themes+'\n');
writeFileSync('web/src/generated/tokens.ts', '// Generated. Do not edit.\nexport const tokens = ' + JSON.stringify(tokens, null, 2) + ' as const;\n');
writeFileSync('web/src/generated/version.ts', '// Generated. Do not edit.\nexport const version = ' + JSON.stringify(version) + ';\n');

await import('./brand.mjs');

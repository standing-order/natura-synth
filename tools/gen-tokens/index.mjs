import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
const tokens = JSON.parse(readFileSync('brand/tokens.json', 'utf8'));
mkdirSync('web/src/generated', { recursive: true });
writeFileSync('web/src/generated/tokens.css', '/* Generated. Do not edit. */\n:root {\n' + Object.entries(tokens).flatMap(([group, values]) => Object.entries(values).map(([key, value]) => `  --${group}-${key}: ${value};`)).join('\n') + '\n}\n');
writeFileSync('web/src/generated/tokens.ts', '// Generated. Do not edit.\nexport const tokens = ' + JSON.stringify(tokens, null, 2) + ' as const;\n');

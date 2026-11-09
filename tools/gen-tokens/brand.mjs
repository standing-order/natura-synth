import {readFileSync,writeFileSync,mkdirSync} from 'node:fs';
const {color,themes}=JSON.parse(readFileSync('brand/tokens.json','utf8'));
// Original geometric lettering and Seed Knob. No borrowed artwork or texture.
const letters='<path d="M3 39V12H10V16C13 10 29 9 29 24V39H22V25C22 16 10 17 10 26V39ZM61 12H68V39H61V35C52 44 35 38 35 25C35 11 52 6 61 15V12ZM61 25A9 9 0 1 0 43 25A9 9 0 1 0 61 25ZM81 3H88V12H99V18H88V30C88 35 92 35 98 32V38C86 43 81 37 81 31V18H75V12H81ZM105 12H112V27C112 36 124 36 124 27V12H131V39H124V35C116 43 105 38 105 28ZM139 39V12H146V17C149 12 154 10 160 11V18C150 16 146 22 146 29V39ZM188 12H195V39H188V35C179 44 162 38 162 25C162 11 179 6 188 15V12ZM188 25A9 9 0 1 0 170 25A9 9 0 1 0 188 25Z" fill-rule="evenodd"/><path d="M91 12C98 0 104 24 112 12S127 0 132 12" fill="none" stroke="currentColor" stroke-width="2"/><path d="M132 12C134 4 141 3 144 4C142 10 138 14 132 12Z"/>';
const seed='<circle cx="32" cy="32" r="27" fill="none" stroke="currentColor" stroke-width="4"/><path d="M32 49V17M32 29C20 29 16 22 18 16C27 16 33 21 32 29ZM32 23C32 14 39 10 47 12C46 21 40 25 32 23Z" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>';
const palette={bone:color.text,tar:color.panel,amber:color.active,white:themes.highContrast.text};
mkdirSync('brand/logo',{recursive:true});mkdirSync('web/public/brand',{recursive:true});
for(const [name,ink] of Object.entries(palette)){
  const wordmark=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 200 44" color="${ink}" fill="currentColor" role="img" aria-label="natura">${letters}</svg>\n`;
  const symbol=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" color="${ink}" fill="currentColor" role="img" aria-label="Seed Knob">${seed}</svg>\n`;
  const lockup=`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 286 76" color="${ink}" fill="currentColor" role="img" aria-label="Natura Synth by DJ Natural Selection"><g transform="translate(0 6)">${seed}</g><g transform="translate(78 4)">${letters}</g><text x="80" y="66" font-family="Barlow Condensed" font-size="13" letter-spacing="1">by DJ NATURAL SELECTION</text></svg>\n`;
  for(const [kind,text] of [['wordmark',wordmark],['symbol',symbol],['lockup',lockup]]){writeFileSync(`brand/logo/${kind}-${name}.svg`,text);writeFileSync(`web/public/brand/${kind}-${name}.svg`,text);}
}
writeFileSync('web/public/favicon.svg',readFileSync('brand/logo/symbol-amber.svg'));

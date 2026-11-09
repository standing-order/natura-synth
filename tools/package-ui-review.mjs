import {cpSync,existsSync,mkdirSync,readFileSync,writeFileSync} from 'node:fs';
// Screens are authored once in docs; package the same bytes in the private preview.
if(existsSync('docs/screens/m6/index.json'))cpSync('docs/screens/m6','web/dist/renders/m6/screens',{recursive:true});

const tokens=JSON.parse(readFileSync('brand/tokens.json','utf8'));
mkdirSync('web/dist/renders/m6/fonts',{recursive:true});
let css=readFileSync('web/src/generated/tokens.css','utf8');
for(const [pkg,role,weight] of [['barlow','body',400],['barlow-condensed','legend',700]]){const file=`${pkg}-latin-${weight}-normal.woff2`;cpSync(`node_modules/@fontsource/${pkg}/files/${file}`,`web/dist/renders/m6/fonts/${file}`);css+=`\n@font-face{font-family:"${tokens.font[role]}";font-style:normal;font-weight:${weight};font-display:swap;src:url(fonts/${file}) format("woff2")}\n`;}
writeFileSync('web/dist/renders/m6/tokens.css',css);

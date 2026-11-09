import {cpSync,existsSync} from 'node:fs';
// Screens are authored once in docs; package the same bytes in the private preview.
if(existsSync('docs/screens/m6/index.json'))cpSync('docs/screens/m6','web/dist/renders/m6/screens',{recursive:true});

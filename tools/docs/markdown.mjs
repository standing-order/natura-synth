import {readFileSync} from 'node:fs';
// Deliberately bounded renderer for trusted repository Markdown. All source text is escaped.
export const escape=text=>String(text).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
export const slug=text=>text.toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'');
export function inline(text){
 const safe=escape(text);
 return safe.replace(/!\[([^\]]*)\]\(([^\s)]+)\)/g,(_,alt,url)=>/^guide-assets\//.test(url)?`<img src="/help/${url}" alt="${alt}" loading="lazy">`:alt)
 .replace(/\[([^\]]+)\]\(([^\s)]+)\)/g,(_,label,url)=>/^(https:\/\/|\/|#|[A-Z_]+\.md)/.test(url)?`<a href="${url.endsWith('.md')?'/help/#'+slug(url.slice(0,-3)):url}"${url.startsWith('#')||url.endsWith('.md')?'':' target="_blank" rel="noopener noreferrer"'}>${label}</a>`:label)
 .replace(/\*\*([^*]+)\*\*/g,'<strong>$1</strong>').replace(/`([^`]+)`/g,'<code>$1</code>');
}
export function blocks(markdown){
 const result=[],lines=markdown.replaceAll('\r','').split('\n');let paragraph=[];
 const flush=()=>{if(paragraph.length){result.push({type:'p',text:paragraph.join(' ')});paragraph=[];}};
 for(let i=0;i<lines.length;i++){
  const line=lines[i].trim();if(!line){flush();continue;}
  if(line==='<!-- page -->'){flush();result.push({type:'page'});continue;}
  if(line.startsWith('#')){flush();const match=/^(#{1,6})\s+(.+)$/.exec(line);if(match){result.push({type:'h',level:match[1].length,text:match[2]});continue;}}
  if(line.startsWith('|')){flush();const rows=[];while(i<lines.length&&lines[i].trim().startsWith('|')){const cells=lines[i].trim().slice(1,-1).split('|').map(s=>s.trim());if(!cells.every(s=>/^:?-+:?$/.test(s)))rows.push(cells);i++;}i--;result.push({type:'table',rows});continue;}
  if(line.startsWith('```')){flush();const code=[];for(i++;i<lines.length&&!lines[i].startsWith('```');i++)code.push(lines[i]);result.push({type:'code',text:code.join('\n')});continue;}
  const image=/^!\[([^\]]*)\]\(([^)]+)\)$/.exec(line);if(image){flush();result.push({type:'image',alt:image[1],url:image[2]});continue;}
  const list=/^(?:([-*])\s+|(\d+)\.\s+)(.+)$/.exec(line);if(list){flush();result.push({type:'li',text:list[3],marker:list[2]?list[2]+'.':'•'});continue;}
  if(line.startsWith('<!--'))continue;
  paragraph.push(line);
 }flush();return result;
}
export function html(markdown){let counter=0;return blocks(markdown).map(b=>{
 if(b.type==='h'){const id=slug(b.text)+'-'+counter++;return `<h${b.level} id="${id}">${inline(b.text)}</h${b.level}>`;}
 if(b.type==='p')return '<p>'+inline(b.text)+'</p>';
 if(b.type==='li')return '<p class="list-item"><span>'+b.marker+'</span> '+inline(b.text)+'</p>';
 if(b.type==='table')return '<div class="table-scroll"><table>'+b.rows.map((row,i)=>'<tr>'+row.map(c=>`<${i?'td':'th'}>${inline(c)}</${i?'td':'th'}>`).join('')+'</tr>').join('')+'</table></div>';
 if(b.type==='image')return inline('!['+b.alt+']('+b.url+')');
 if(b.type==='code')return '<pre><code>'+escape(b.text)+'</code></pre>';
 return '<hr>';
}).join('\n');}

export function expand(path,stack=[]){
 if(!/^[A-Za-z0-9_/-]+\.md$/.test(path)||path.startsWith('/')||path.split('/').includes('..'))throw Error('Help includes must stay in docs Markdown');
 if(stack.includes(path)||stack.length>=16)throw Error('Recursive help include');
 return readFileSync('docs/'+path,'utf8').replace(/<!-- include:([A-Z_a-z0-9./-]+) -->/g,(_,name)=>expand(name,[...stack,path]));
}

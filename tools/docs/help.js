const parameters=new URLSearchParams(location.search);
const theme=parameters.get('theme');
if(['strata','light','classic','night','highContrast'].includes(theme))document.documentElement.dataset.theme=theme;

if(theme==='light'||theme==='highContrast'){
  document.querySelector('#mark').src='/brand/wordmark-'+(theme==='light'?'tar':'white')+'.svg';
}
const chooser=document.querySelector('#guide'),chapters=document.querySelector('#chapter'),content=document.querySelector('#content');
const pdf=document.querySelector('#pdf'),search=document.querySelector('#search'),results=document.querySelector('#results'),count=document.querySelector('#result-count');
window.addEventListener('keydown',event=>{if(event.key==='Escape'&&window.parent!==window){event.preventDefault();window.parent.postMessage({type:'natura-close-help'},location.origin);}});
window.addEventListener('keyup',event=>{if(window.parent!==window)window.parent.postMessage({type:'natura-help-keyup',code:event.code},location.origin);});
window.addEventListener('blur',()=>{if(window.parent!==window)window.parent.postMessage({type:'natura-help-focus-check'},location.origin);});

async function loadGuides() {
  const guides=await fetch('documents.json').then(r=>{if(!r.ok)throw Error('Guide download failed');return r.json();});
  let active;
  function show(id,section){
    const guide=guides.find(g=>g.id===id)||guides[0];
    if(active!==guide){
      active=guide;
      chooser.value=guide.id;
      content.innerHTML=guide.html;
      pdf.href='pdf/'+guide.id+'.pdf';
      chapters.replaceChildren(new Option('Top of guide',''));
      for(const heading of content.querySelectorAll('h2,h3')){
        const title=(heading.tagName==='H3'?'· ':'')+heading.textContent;
        chapters.add(new Option(title,heading.id));
      }
      chapters.disabled=chapters.length===1;
    }
    const target=section&&document.getElementById(section);
    chapters.value=target&&content.contains(target)&&target.tagName!=='H1'?target.id:'';
    if(chapters.value)target.scrollIntoView({block:'start'});
    else window.scrollTo(0,0);
  }
  function route(){const [id,section]=location.hash.slice(1).split('/');show(id,section);}
  function navigate(hash){
    if(location.hash===hash)route();
    else location.hash=hash;
  }
  chooser.addEventListener('change',()=>navigate('#'+chooser.value));
  chapters.addEventListener('change',()=>navigate('#'+chooser.value+'/'+chapters.value));
  window.addEventListener('hashchange',route);
  route();
  const index=guides.flatMap(g=>{
    const template=document.createElement('template');
    template.innerHTML=g.html;
    let title=g.title,section='';
    const items=[];
    for(const el of template.content.children){
      if(/^H[1-6]$/.test(el.tagName)){title=el.textContent;section=el.id;}
      else if(el.textContent.trim())items.push({guide:g.id,title:g.title+' · '+title,section,text:el.textContent});
    }
    return items;
  });
  search.addEventListener('input',()=>{
    const query=search.value.trim().toLowerCase();
    results.replaceChildren();
    if(query.length<2){count.textContent=query?'Type at least two characters.':'';return;}
    const matches=index.filter(item=>(item.title+' '+item.text).toLowerCase().includes(query));
    count.textContent=matches.length+' matches'+(matches.length>40?' (showing first 40)':'');
    for(const item of matches.slice(0,40)){
      const link=document.createElement('a');
      link.href='#'+item.guide+'/'+item.section;
      link.textContent=item.title;
      const detail=document.createElement('small');
      const at=item.text.toLowerCase().indexOf(query);
      detail.textContent=item.text.slice(Math.max(0,at-40),Math.max(0,at-40)+160);
      link.append(detail);results.append(link);
    }
  });
  chooser.disabled=false;
  search.disabled=false;
}

void loadGuides().catch(()=>{
  content.textContent='The guides could not load. Close Help and reopen it to retry.';
});

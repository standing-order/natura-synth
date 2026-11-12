const form=document.getElementById('review-form'),status=document.getElementById('review-status'),download=document.getElementById('download-review');
const verdicts=['pending','approved','changes'];
let review,key;
const fields=['reviewer','setup','grooveVerdict','grooveNotes','issues'];
const text=(value,max)=>typeof value==='string'?value.slice(0,max):'';
const verdict=value=>verdicts.includes(value)?value:'pending';
function read(){
  for(const field of fields)review[field]=field==='grooveVerdict'?verdict(document.getElementById(field).value):document.getElementById(field).value;
  for(const row of review.factory){const node=document.querySelector(`[data-preset="${row.id}"]`);row.verdict=verdict(node.querySelector('[data-field="verdict"]').value);row.notes=node.querySelector('[data-field="notes"]').value;}
  return review;
}
function save(){try{localStorage.setItem(key,JSON.stringify(read()));status.textContent=`Saved in this browser. ${review.factory.filter(r=>r.verdict!=='pending').length} / ${review.factory.length} sounds reviewed. Download a backup when ready.`;}catch{status.textContent='Browser storage is unavailable. Download your review to keep it.';}}
form.addEventListener('submit',event=>event.preventDefault());
fetch('review-template.json').then(response=>{if(!response.ok)throw Error('Review template unavailable');return response.json();}).then(template=>{
  review=template;key='natura.review.v1.'+template.engineSha256+'.'+template.catalogSha256;
  try{
    const saved=JSON.parse(localStorage.getItem(key)??'null');
    if(saved?.engineSha256===template.engineSha256&&saved?.catalogSha256===template.catalogSha256){
      for(const field of fields)review[field]=field==='grooveVerdict'?verdict(saved[field]):text(saved[field],field==='issues'?8000:field==='grooveNotes'?4000:field==='setup'?512:128);
      for(const row of review.factory){const old=saved.factory?.find(r=>r.id===row.id&&r.documentSha256===row.documentSha256);if(old){row.verdict=verdict(old.verdict);row.notes=text(old.notes,2000);}}
    }
  }catch{/* Invalid or unavailable local storage leaves a usable blank review. */}
  for(const field of fields)document.getElementById(field).value=review[field];
  for(const row of review.factory){const node=document.querySelector(`[data-preset="${row.id}"]`);node.querySelector('[data-field="verdict"]').value=row.verdict;node.querySelector('[data-field="notes"]').value=row.notes;}
  download.disabled=false;form.addEventListener('input',save);form.addEventListener('change',save);status.textContent='Review ready. Notes stay here until you download and choose to share them.';
  download.addEventListener('click',()=>{const result={...read(),exportedAt:new Date().toISOString()},url=URL.createObjectURL(new Blob([JSON.stringify(result,null,2)+'\n'],{type:'application/json'})),a=document.createElement('a');a.href=url;a.download='Natura-listening-review.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);save();});
}).catch(()=>{status.textContent='The review could not load. Reconnect and reload; keep notes in a local file for now.';});

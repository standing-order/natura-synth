"""Render the seven Markdown guides with existing Natura fonts and tokens.
Run npm run generate first. Requires ReportLab 4.4.9 and converted OFL TTFs in .tools/docs-fonts.
The PDF runtime is authoring-only; Vercel/CI validate the committed release artifacts.
"""
import json, re, html, hashlib
from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, PageBreak, Table, TableStyle, Image, KeepTogether
from pypdf import PdfReader
ROOT=Path(__file__).resolve().parents[2]
tokens=json.loads((ROOT/'brand/tokens.json').read_text());C=tokens['themes']['light'];S=tokens['size'];P=tokens['space']
px=lambda x:float(x.rstrip('px'))*.75
for name in ['Body','Bold','Legend','Mono','Display']:pdfmetrics.registerFont(TTFont(name,str(ROOT/f'.tools/docs-fonts/{name}.ttf')))
pdfmetrics.registerFontFamily('Body',normal='Body',bold='Bold',italic='Body',boldItalic='Bold')
ink=colors.HexColor(C['text']);paper=colors.HexColor(C['lcd']);muted=colors.HexColor(C['muted']);accent=colors.HexColor(C['active'])
styles={
'p':ParagraphStyle('body',fontName='Body',fontSize=px(S['body']),leading=px(S['body'])*1.28,textColor=ink,spaceAfter=px(P['sm'])),
'h1':ParagraphStyle('title',fontName='Display',fontSize=px(S['title']),leading=px(S['title'])*1.15,textColor=ink,spaceAfter=px(P['lg'])),
'h2':ParagraphStyle('chapter',fontName='Display',fontSize=px(S['heading']),leading=px(S['heading'])*1.2,textColor=accent,spaceAfter=px(P['md']),keepWithNext=True),
'h3':ParagraphStyle('section',fontName='Legend',fontSize=px(S['preset']),leading=px(S['preset'])*1.2,textColor=ink,spaceAfter=px(P['sm']),keepWithNext=True),
'cell':ParagraphStyle('cell',fontName='Body',fontSize=px(S['small']),leading=px(S['small'])*1.17,textColor=ink,spaceAfter=0),
'caption':ParagraphStyle('caption',fontName='Body',fontSize=px(S['small']),leading=px(S['small'])*1.2,textColor=muted,spaceAfter=px(P['sm'])),
}
def clean(text):
 return text.replace('−','-').replace('–','-').replace('—',' - ').replace('‑','-').replace('\u202f',' ').replace('\u00a0',' ').replace('↗','').replace('′',"'").replace('•••','...')
def rich(text):
 text=html.escape(clean(text))
 text=re.sub(r'\[([^\]]+)\]\(([^)]+)\)',lambda m:'<link href="'+html.escape('https://natura-synth-26r90d3g1-campus-chaos.vercel.app'+m[2] if m[2].startswith('/') else m[2],quote=True)+'" color="'+C['active']+'">'+m[1]+'</link>',text)
 text=re.sub(r'\*\*([^*]+)\*\*',lambda m:'<font name="Legend">'+m[1].upper()+'</font>',text)
 text=re.sub(r'`([^`]+)`',r'<font name="Mono">\1</font>',text)
 return text
class ReleaseDoc(SimpleDocTemplate):
 def afterFlowable(self,flowable):
  if isinstance(flowable,Paragraph) and flowable.style.name in ['title','chapter','section']:
   title=flowable.getPlainText();key='section-'+str(self.page)+'-'+str(self.seq.nextf('outline'));self.canv.bookmarkPage(key)
   self.canv.addOutlineEntry(title,key,level=0 if flowable.style.name in ['title','chapter'] else 1,closed=False)

def page(canvas,doc):
 canvas.saveState();w,h=doc.pagesize;canvas.setFillColor(paper);canvas.rect(0,0,w,h,fill=1,stroke=0)
 canvas.setFillColor(ink);canvas.setFont('Legend',px(S['small']));canvas.drawString(doc.leftMargin,h-30,'NATURA  /  '+doc.title.upper())
 canvas.setStrokeColor(accent);canvas.setLineWidth(px(S['focus']));canvas.line(doc.leftMargin,h-38,w-doc.rightMargin,h-38)
 canvas.setFont('Body',px(S['small']));canvas.setFillColor(muted);canvas.drawString(doc.leftMargin,25,'DJ Natural Selection   /   Natura Synth   /   Embryo 0.9');canvas.drawRightString(w-doc.rightMargin,25,str(doc.page));canvas.restoreState()

def build(guide):
 destination=ROOT/'web/public/help/pdf'/f"{guide['id']}.pdf";destination.parent.mkdir(parents=True,exist_ok=True)
 doc=ReleaseDoc(str(destination),pagesize=(612,792),leftMargin=48,rightMargin=48,topMargin=54,bottomMargin=46,title=guide['title'],author='DJ Natural Selection',pageCompression=1)
 story=[];pending=[]
 def flush():
  if pending:story.append(KeepTogether(pending.copy()));pending.clear()
 for b in guide['blocks']:
  kind=b['type']
  if kind=='page':flush();story.append(PageBreak());continue
  if kind=='h':
   flush();style=styles['h'+str(min(3,b['level']))];pending.append(Paragraph(rich(b['text']),style));continue
  if kind=='p':pending.append(Paragraph(rich(b['text']),styles['p']));
  elif kind=='li':pending.append(Paragraph(rich(b['marker']+' '+b['text']),styles['p']))
  elif kind=='code':pending.append(Paragraph('<font name="Mono">'+rich(b['text']).replace('\n','<br/>')+'</font>',styles['caption']))
  elif kind=='image':
   flush();path=ROOT/'docs'/b['url'];im=Image(str(path));ratio=min(516/im.imageWidth,260/im.imageHeight);im.drawWidth=im.imageWidth*ratio;im.drawHeight=im.imageHeight*ratio;story.extend([im,Spacer(1,6),Paragraph(rich(b['alt']),styles['caption'])]);continue
  elif kind=='table':
   flush();rows=[[Paragraph(rich(cell),styles['cell']) for cell in row] for row in b['rows']];n=len(rows[0]);widths=[516/n]*n
   if n==2:widths=[225,291]
   table=Table(rows,colWidths=widths,repeatRows=1,hAlign='LEFT');table.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'TOP'),('BACKGROUND',(0,0),(-1,0),colors.HexColor(C['raised'])),('LINEBELOW',(0,0),(-1,0),.7,ink),('LINEBELOW',(0,1),(-1,-1),.25,colors.HexColor(C['muted'])),('LEFTPADDING',(0,0),(-1,-1),5),('RIGHTPADDING',(0,0),(-1,-1),5),('TOPPADDING',(0,0),(-1,-1),3),('BOTTOMPADDING',(0,0),(-1,-1),3)]));story.extend([table,Spacer(1,8)]);continue
  # Keep one parameter/preset entry together. Ordinary paragraphs can reflow.
  if kind=='p' and (b['text'].startswith('Tip:') or b['text'].startswith('Choices:')):continue
  if pending and not any(isinstance(x,Paragraph) and x.style.name=='section' for x in pending):flush()
 flush()
 # Fixed document identifiers and timestamps make clean rebuilds reproducible.
 doc.build(story,onFirstPage=page,onLaterPages=page,canvasmaker=lambda *args,**kwargs:canvas.Canvas(*args,**{**kwargs,'invariant':1}))
 reader=PdfReader(destination);texts=[p.extract_text() for p in reader.pages]
 if any(not text.strip() for text in texts):raise ValueError('Blank PDF page')
 return {'id':guide['id'],'title':guide['title'],'pages':len(reader.pages),'bytes':destination.stat().st_size,'sha256':hashlib.sha256(destination.read_bytes()).hexdigest(),'textCharacters':sum(len(t) for t in texts)}
source_hash=hashlib.sha256((ROOT/'docs/guide-blocks.json').read_bytes()+(ROOT/'brand/tokens.json').read_bytes()).hexdigest()
results=[build(guide) for guide in json.loads((ROOT/'docs/guide-blocks.json').read_text())]
for result in results:result['sourceSha256']=source_hash
(ROOT/'docs/measurements').mkdir(exist_ok=True);(ROOT/'docs/measurements/m9-documents.json').write_text(json.dumps(results,indent=2)+'\n')
print(json.dumps(results,indent=2))

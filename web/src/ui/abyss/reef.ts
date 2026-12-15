import {generator,type Organism} from './identity';

type Point = [number, number];
const {PI, sin, cos, exp, pow} = Math;
const turn = 2*PI;

// Local to this illustration. No animation loop or dependence on the audio RNG.
function tools(ctx:CanvasRenderingContext2D, seed:number) {
  const random=generator(seed);
  function stroke(color:string | CanvasGradient, opacity:number, width:number) {
    ctx.strokeStyle = color;
    ctx.globalAlpha = opacity;
    ctx.lineWidth = width;
    ctx.stroke();
  }
  function glow(x:number,y:number,r:number,color:string,opacity:number) {
    const light=ctx.createRadialGradient(x,y,0,x,y,r);
    light.addColorStop(0,color);
    light.addColorStop(.46,color+'60');
    light.addColorStop(1,color+'00');
    ctx.fillStyle=light;
    ctx.globalAlpha=opacity;
    ctx.fillRect(x-r,y-r,2*r,2*r);
  }
  function grain(x:number,y:number,r:number,color:string,opacity:number) {
    ctx.fillStyle=color;
    ctx.globalAlpha=opacity;
    ctx.fillRect(x-r*.5,y-r*.5,r,r);
  }
  return {random,stroke,glow,grain};
}

export function drawNautilus(ctx:CanvasRenderingContext2D, traits:Organism):void {
  const {ink,span,frill,curl,branch}=traits;
  const {random,stroke,glow,grain}=tools(ctx,traits.seed);
  ctx.save();
  const growth=.15+curl*.081;
  const mouth=.33+span*.32;
  const radius=140+frill*10;
  const inner=exp(-growth*turn);
  const chambers=13+Math.round(branch*12);
  const phase=turn*random();
  const period=turn/chambers;
  const cx=164+8*random(),cy=120-5*span;

  // The inside of each whorl lands on the previous revolution. Project a rounded
  // cross section, then bow the septa forward to show the chambers under the shell.
  function shell(angle:number,across:number):Point {
    const rib=sin(PI*across);
    const a=angle+mouth-rib*(.083+.05*frill+.054*sin(across*turn));
    const weight=exp(-angle*growth);
    const outer=radius*weight;
    const relief=cos(angle*chambers);
    const scallop=frill*.023*pow(.5+.5*relief,4);
    const r=outer*(inner+(1-inner)*across)*(1+.006*relief+scallop);
    const height=outer*(1-inner)*Math.sqrt(Math.max(0,rib));
    return [cx+r*cos(a)+height*.09,cy+r*.965*sin(a)-height*.115];
  }
  glow(cx+27,cy+17,141,ink.violet,.095);
  glow(cx,cy,40,ink.ice,.095);
  // Lamellae follow the spiral. Unevenly spaced fine lines at the inner and
  // outer crests catch more light than the thin, translucent chamber walls.
  for(let i=0;i<=108;i++){
    const u=i/108;
    const v=.5-.5*cos(PI*u);
    ctx.beginPath();
    for(let k=0;k<=602;k++)ctx.lineTo(...shell(k*.021+k*k*.000024,v));
    const rim=i===0||i===108;
    const glint=pow(.5+.5*cos(u*PI*3-1.95),6);
    stroke(rim?ink.white:u>.8?ink.ice:u<.18?ink.flare:ink.violet,rim?.78:.09+.17*glint,rim?.86:.45);
  }
  for(let n=0;n<chambers*3.2;n++){
    const fade=exp(-n*.042),sparkles=1+Math.round(4*frill);
    const tone=n%4===0?ink.flare:n%3===0?ink.ice:ink.lilac;
    for(let j=0;j<14;j++){
      const a=(n+pow(j/14,2))*period;
      ctx.beginPath();
      for(let i=0;i<=40;i++)ctx.lineTo(...shell(a,i/40));
      stroke(j<3?tone:ink.violet,(j===0?.86:j<4?.31:.18)*fade,j===0?.95:.5);
    }
    for(let j=0;j<sparkles;j++){
      const [x,y]=shell((n+random()*.08)*period,random());
      glow(x,y,6*fade,tone,.24*fade);
      glow(x,y,1.6*fade,ink.white,.87*fade);
    }
    if(n<chambers){
      // The paired outer tips glow through the wall of the shell.
      const [x,y]=shell(n*period,.927);
      glow(x,y,14*fade,tone,.27*fade);
      glow(x,y,2.6*fade,tone,.85*fade);
      const [tx,ty]=shell(n*period,.855);
      glow(tx,ty,1.5*fade,ink.white,.74*fade);
    }
    if(n%2===0){
      const [x,y]=shell(n*period,.76);
      glow(x,y,32*fade,tone,.21*fade);
    }
  }
  for(let i=0;i<2700;i++) {
    const a=pow(random(),1.25)*turn*1.7;
    const [x,y]=shell(a,random());
    grain(x+random(),y+random(),.15+random()**6*.82,i%4?ink.lilac:ink.ice,.2+.65*random());
  }

  // A spray of curled tendrils emerging from the aperture. Each arm twists into
  // several smaller tapering ribbons with glints along the ventral edge.
  const [ox,oy]=shell(0,.53);
  const arms=16+Math.round(branch*12);
  for(let arm=0;arm<arms;arm++){
    const sweep=arm/(arms-1);
    const angle=-.90+sweep*1.86;
    const extent=(125+span*23)*(.64+random()*.41);
    const bow=11+12*random();
    const rhythm=phase+sweep*5+.5*random();
    const twist=(.74+curl*.9)*(random()>.5?1:-1);
    const breadth=3+random()*7;
    const tone=arm%6===0?ink.flare:arm%4===1?ink.ice:arm%3===0?ink.lilac:ink.violet;
    function tuft(t:number,v:number):Point{
      const r=t*extent;
      const k=t*t*t*t*t;
      const a=angle+.15*sin(rhythm+t*4)*t;
      const wave=sin(t*PI)*(bow*sin(t*7+rhythm)+1.5*sin(t*13+phase));
      const width=21*(sweep-.5)+breadth*v*(1-t*.82)*(1.58+sin(rhythm+t*11));
      return [ox+22+r*cos(a)-sin(a)*(wave+width)+k*10*sin(13*t*twist),
              oy-9+r*sin(a)*.53+cos(a)*(wave+width)-14*sin(t*PI)+k*10*cos(13*t*twist)];
    }
    const root=tuft(0,0),tail=tuft(1,0);
    const field=ctx.createLinearGradient(...root,...tail);
    field.addColorStop(0,tone+'36');field.addColorStop(.38,tone);field.addColorStop(1,tone+'55');
    for(let s=0;s<8;s++){
      ctx.beginPath();
      for(let k=0;k<=86;k++)ctx.lineTo(...tuft(k/86,s/8-.5));
      stroke(field,s===0?.78:.26,s===0?.72:.42);
    }
    for(let j=0;j<19;j++){
      const [x,y]=tuft(random(),-.5);
      grain(x,y,random()*.83,ink.white,.78);
    }
    glow(...tail,3.5,tone,.36);
  }
  // Hood, eye and folded lower mantle.
  for(let i=0;i<=83;i++){
    const t=i/83;
    const [x,y]=shell(0,t);
    ctx.beginPath();
    ctx.moveTo(x,y);
    ctx.bezierCurveTo(ox+4+13*t,oy-32-19*t,ox+40,oy-46+28*t,ox+53-8*t,oy-27+34*t);
    stroke(i%13===0?ink.ice:ink.violet,i%13===0?.77:.29,i%13===0?.84:.44);
  }
  for(let i=0;i<30;i++){
    const t=i/30;
    ctx.beginPath();
    ctx.moveTo(...shell(0,.69+.31*t));
    ctx.bezierCurveTo(ox+40,oy+34,ox+54,oy-2,ox+67-8*t,oy+6-9*t);
    stroke(i===0?ink.lilac:ink.ice,i===0?.82:.15,.52);
  }
  const eyeX=ox+23,eyeY=oy-23;
  glow(eyeX,eyeY,25,ink.ice,.28);
  ctx.globalCompositeOperation='source-over';
  ctx.beginPath();ctx.arc(eyeX,eyeY,5.1,0,turn);
  ctx.fillStyle=ink.ground;ctx.globalAlpha=.9;ctx.fill();
  ctx.globalCompositeOperation='lighter';
  stroke(ink.lilac,.94,.56);
  ctx.beginPath();ctx.arc(eyeX,eyeY,3.2,0,turn);stroke(ink.ice,.88,1.0);
  glow(eyeX+2,eyeY-3,2.5,ink.white,1);
  ctx.restore();
}

// A ring of tentacles grows out of each whorl of the oral disk. The far side
// rises behind it, while the closer side curls down over the fluted foot.
export function drawBloom(ctx:CanvasRenderingContext2D, traits:Organism):void {
  const {ink,span,frill,curl,branch}=traits;
  const {random,stroke,glow,grain}=tools(ctx,traits.seed);
  const phase=turn*random();
  const mantle=43+span*37;
  const waves=4+Math.round(branch*5);
  const columns=25+Math.round(frill*16);
  ctx.save();
  ctx.translate(240,141);
  const lean=(random()-.5)*.18;
  ctx.rotate(lean);
  const driftAxis=2*curl-1;

  // Fan-shaped connective tissue, undulating around a common axis.
  function foot(a:number,t:number):Point{
    const fold=1+(.025+.043*frill)*sin(columns*a+3*t);
    const twist=a+t*(.2+.45*curl)+sin(t*PI)*.15;
    const w=(mantle*(1-(.15+.54*branch)*sin(t*1.92))+3*cos(t*turn))*fold*Math.sqrt(1-.986*t*t);
    return [w*cos(twist)+t*t*(18+43*driftAxis),72*t+(.41-.14*t)*w*sin(twist)+sin(waves*a)*6*(1-t)];
  }
  glow(0,8,118,ink.violet,.15);
  glow(1,52,59,ink.ice,.06);
  for(let j=0;j<420;j++){
    const a=j/420*turn;
    const stripe=pow(.5+.5*sin(columns*a),6);
    const light=.65+.35*sin(a);
    ctx.beginPath();
    for(let i=0;i<=36;i++)ctx.lineTo(...foot(a,i/36));
    stroke(stripe>.7?ink.ice:ink.violet,(.13+.19*stripe)*light,.48);
  }
  for(let j=0;j<41;j++){
    const t=1-pow(j/41,2);
    ctx.beginPath();
    for(let i=0;i<=128;i++)ctx.lineTo(...foot(i/128*turn,t));
    stroke(j<5?ink.lilac:ink.violet,j<4?.1:.085,.42);
  }

  // A fringe of filaments below the bell.
  for(let i=0;i<98;i++){
    const a=i*turn/98;
    const [x,y]=foot(a,.61+.36*random());
    const bend=5+11*random(),end=70+random()*26;
    const tone=i%6===0?ink.flare:i%5===0?ink.ice:ink.violet;
    ctx.beginPath();
    for(let j=0;j<=30;j++){
      const t=j/30;
      ctx.lineTo(x+t*(16+18*driftAxis)+sin(5*t+a)*t*bend,y+(end-y)*t);
    }
    stroke(tone,.29,.46);
  }

  function tendril(ring:number,n:number,total:number) {
    const rank=ring/4;
    const a=n/total*turn+phase+ring*.39+.04*random();
    const x=cos(a),z=sin(a);
    const lift=(.5+.5*z);
    const joint=mantle*(1-rank*.82);
    const rootX=x*joint,rootY=z*joint*.37+4*sin(a*waves);
    const scale=.69+.29*random()+.08*cos(a*waves);
    const reach=(81+49*span)*(1-rank*.76)*scale;
    const height=(74-(39+54*frill)*lift+rank*21)*scale;
    const arc=(.52+.34*frill)*cos(phase+waves*a)+random()*.35;
    const swing=turn*random();
    const drift=sin(swing)*14;
    const head=(.9+random()**2*1.55)*(.77+.45*lift);
    const spread=(1+frill*2.7+random()*2.7)*(1-.42*rank);
    const light=(.46+.52*lift)*(1-.21*rank);
    const tone=n%9===0?ink.flare:n%5===0?ink.ice:n%4===1?ink.lilac:ink.violet;
    const shimmer=n%4===1?ink.flare:n%3===0?ink.white:ink.ice;
    function stem(t:number):Point{
      const u=t*t*(3-2*t);
      const bend=sin(PI*t);
      const wave=sin(t*(5+6*curl)+swing);
      const coil=(6+curl*18)*pow(t,3);
      const px=rootX+x*reach*u+drift*bend+.64*coil*cos(arc+t*6)+5*wave*t-driftAxis*t*(1-.67*Math.abs(x))*43;
      const py=rootY-height*t-(20+arc*11)*bend+z*t*t*23+4*wave*t+.54*coil*sin(swing+t*7);
      const crest=73+8*cos(a*waves);
      const edge=Math.abs(px)>189?Math.sign(px)*(189+26*Math.tanh((Math.abs(px)-189)/26)):px;
      return [edge,py< -crest?-crest-(103-crest)*Math.tanh((-py-crest)/(103-crest)):py];
    }
    const tip=stem(1);
    const field=ctx.createLinearGradient(rootX,rootY,...tip);
    field.addColorStop(0,tone+'29');
    field.addColorStop(.52,tone);
    field.addColorStop(1,shimmer);
    const count=51;
    const nodes=Array.from({length:count+1},(_,i)=>stem(i/count));
    for(let j=0;j<9;j++){
      const side=cos(PI*j/8);
      ctx.beginPath();
      for(let i=0;i<=count;i++){
        const t=i/count,prev=nodes[Math.max(0,i-1)],next=nodes[Math.min(count,i+1)];
        const dx=next[0]-prev[0],dy=next[1]-prev[1];
        const width=spread*(1-t*.88)*(1+.2*sin(t*13+phase));
        const d=side*width/Math.max(.01,Math.hypot(dx,dy));
        ctx.lineTo(nodes[i][0]+d*dy,nodes[i][1]-d*dx);
      }
      stroke(field,(j===0||j===8?.67:.22)*light,j===0?.68:.4);
    }
    for(let i=0;i<14;i++){
      const [px,py]=nodes[Math.floor(random()*count)];
      grain(px+spread*(random()-.5),py+spread*(random()-.5),random()*.93,ink.white,.87*light);
    }
    glow(...tip,head*6,tone,.47*light);
    glow(...tip,head*1.65,shimmer,light);
    glow(...tip,head*.78,ink.white,.97);
    const [px,py]=nodes[count-4];
    glow(px,py,head,ink.lilac,.81);
  }

  for(let ring=0;ring<5;ring++){
    const count=25+Math.round(branch*12)-ring*4;
    for(let i=0;i<count;i++)tendril(ring,i,count);
  }
  // Sparkling grains near the tentacle tips and around the nectaries.
  for(let i=0;i<640;i++){
    const a=turn*random(),d=pow(random(),.65);
    const x=d*cos(a)*(134+span*76);
    const y=d*sin(a)*78-19;
    grain(x,y,.2+random()**4*.82,i%4===1?ink.flare:ink.ice,.2+random()*.52);
  }
  for(let i=0;i<220;i++){
    const [x,y]=foot(random()*turn,random()**2);
    grain(x,y,.3+random()**4*.9,i%3===1?ink.flare:ink.white,.33+random()*.62);
    if(i%16===0)glow(x,y,6,ink.flare,.32);
  }
  ctx.restore();
}

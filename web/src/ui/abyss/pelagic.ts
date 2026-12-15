import {generator,type Organism} from './identity';

type Point = [number,number];
type Curve = (t:number) => Point;
const {PI,sin,cos,pow} = Math;
const tau = PI*2;
function cubic(a:Point,b:Point,c:Point,d:Point):Curve {
  return t=>{
    const u=1-t, A=u*u*u,B=3*u*u*t,C=3*u*t*t,D=t*t*t;
    return [a[0]*A+b[0]*B+c[0]*C+d[0]*D,a[1]*A+b[1]*B+c[1]*C+d[1]*D];
  };
}

// All marks are in the same 480 × 268 specimen space as the medusa.
function engraver(c:CanvasRenderingContext2D,traits:Organism) {
  const random=generator(traits.seed);
  function line(path:Curve, count:number, color:string|CanvasGradient, opacity:number, width:number){
    c.beginPath();
    for(let i=0;i<=count;i++){
      const [x,y]=path(i/count);
      c.lineTo(x,y);
    }
    c.strokeStyle=color;
    c.globalAlpha=opacity;
    c.lineWidth=width;
    c.stroke();
  }
  function glow([x,y]:Point,r:number,color:string,opacity:number){
    const g=c.createRadialGradient(x,y,0,x,y,r);
    g.addColorStop(0,color);
    g.addColorStop(.45,color+'5a');
    g.addColorStop(1,color+'00');
    c.fillStyle=g;
    c.globalAlpha=opacity;
    c.fillRect(x-r,y-r,r*2,r*2);
  }
  function dot([x,y]:Point,r:number,color:string,opacity:number){
    c.fillStyle=color;c.globalAlpha=opacity;
    c.beginPath();c.arc(x,y,r,0,tau);c.fill();
  }
  function beacon(p:Point,r:number,hue:string){
    glow(p,r*7,hue,.37);
    glow(p,r*2,hue,.78);
    dot(p,r,traits.ink.white,.95);
  }
  return {random,line,glow,dot,beacon};
}

export function drawRay(ctx:CanvasRenderingContext2D,traits:Organism):void {
  const {ink,span,frill,curl,branch}=traits;
  const {random,line,glow,dot,beacon}=engraver(ctx,traits);
  const phase=random()*tau;
  ctx.save();
  glow([242,127],154,ink.violet,.145);
  glow([271,104],89,ink.ice,.08);

  function belly(u:number,t:number):Point {
    const k=1-t,swell=sin(PI*t),w=10+k*36+swell*5;
    return [267-72*t+u*w-3*swell,104+74*t+u*w*.34+12*swell*(1-u*u)];
  }
  // The long whip tapers to a single filament. Adjacent ribbons trace its wake.
  for(let i=0;i<25;i++){
    const spread=(i%2?-1:1)*i/24;
    const base:Curve=t=>[
      199-(188-1.5*i)*t+5*sin(8*t),
      177+31*sin(PI*t*1.4)+sin(t*7)*t*(12+24*curl)
      +spread*(2+sin(PI*t)*(4+11*branch))*(1+.44*sin(13*t+phase))
    ];
    const g=ctx.createLinearGradient(200,0,base(1)[0],0);
    g.addColorStop(0,i<3?ink.lilac:ink.violet);
    g.addColorStop(.68,i<3?ink.ice:i%3?ink.violet:ink.flare);
    g.addColorStop(1,ink.violet+'00');
    line(base,95,g,i===0 ? .96:.21,i===0 ? .86:.48);
  }

  // Each wing is a pitched, pleated membrane between two different edges.
  // The near tip rolls up toward the observer; the far tip recedes.
  for(const near of [false,true]){
    const tip:Point=near?[420+34*span,213-103*curl]:[87-60*span,36+47*(1-curl)];
    const side=near?1:-1;
    const front=near
      ? cubic(belly(side,0),[363,127],[392,213-56*curl],tip)
      : cubic(belly(side,0),[158,60-19*span],[103,106-48*curl],tip);
    const back=near
      ? cubic(belly(side,1),[291,199],[384,257-13*span],tip)
      : cubic(belly(side,1),[142,128],[72,172-10*span],tip);
    const folds=3+Math.round(8*frill);
    function wing(s:number,t:number):Point {
      const a=front(s),b=back(s),bow=sin(PI*s),flute=sin(tau*s*folds+phase-t*1.7);
      const lift=sin(PI*t)*bow*(9+8*span);
      const edge=bow*(2+4*frill)*t**3;
      return [a[0]+t*(b[0]-a[0])+lift*(near ? .27:-.52)+edge*flute*.42,
        a[1]+t*(b[1]-a[1])-lift*(near?1:.75)+edge*flute+bow*sin(9*t+phase)*3];
    }
    // Long folded foils and radiating fin rays.
    for(let i=0;i<=155;i++){
      const t=i/155;
      const glint=pow(.5+.5*cos(PI*(t*6+.16)),14);
      line(s=>wing(s,t),94,t<.06?ink.ice:i%9===0?ink.flare:ink.violet,
        .069+.07*glint+(i===0||i===155 ? .51:0),i? .42:.95);
    }
    for(let i=0;i<260;i++){
      const s=i/260;
      const flute=pow(.5+.5*cos(tau*s*folds+phase-1),13);
      line(t=>wing(s+.17*t*sin(PI*s),t),36,i%7===0?ink.ice:ink.violet,
        .085+flute*.2,.5);
    }
    for(let i=0;i<26+branch*12;i++){
      const s=(i+.5)/(26+branch*12);
      line(t=>wing(s+.17*t*sin(PI*s),t),32,i%4===0?ink.flare:ink.lilac,.42,.46);
    }
    for(let i=0;i<2600;i++){
      const s=random(),t=random()**1.65;
      dot(wing(s,t),.09+.36*random()**4,i%6?ink.lilac:ink.flare,.15+.71*random());
    }
    for(let i=0;i<22;i++){
      const s=i/22;
      beacon(wing(s,.17+.13*sin(s*PI)),(.36+random()*.62)*(1-.55*s),i%3?ink.ice:ink.flare);
    }
  }

  // Barrel-shaped belly and paired gill slits.
  for(let i=0;i<=170;i++){
    const u=i/85-1;
    line(t=>belly(u,t),48,i%11?ink.violet:ink.flare,.1+.12*pow(Math.abs(u),6),.55);
  }
  for(let i=0;i<105;i++)line(u=>belly(u*2-1,i/105),38,ink.violet,.07,.54);
  for(const side of [-1,1]){
    const tail:Point=[155+side*9,202+side*6];
    for(let i=0;i<36;i++){
      const [x,y]=belly(side,.76+.24*i/36);
      line(cubic([x,y],[x+side*3,y+8],[x-11,197],tail),38,
        i%7?ink.violet:ink.ice,i===0 ? .58:.155,.52);
    }
    for(let g=0;g<5;g++){
      const arch:Curve=t=>belly(side*(.15+t*(.68-g*.037)),.12+g*.09-.04*sin(PI*t));
      ctx.globalCompositeOperation='source-over';
      line(arch,20,ink.ground,.41,4.4);
      ctx.globalCompositeOperation='lighter';
      line(arch,20,g%2?ink.violet:ink.ice,.21,2.6);
      line(arch,20,ink.lilac,.89,.85);
    }
    for(let i=0;i<90;i++){
      const t=random();
      dot(belly(side*(.5+.5*random()),t),.24+random()**4*.67,ink.ice,.48);
    }
  }
  // A recessed mouth between two curled cephalic lobes.
  const mouth=cubic([225,95],[249,108],[282,98],[306,120]);
  for(let i=0;i<40;i++){
    line(cubic([225,95],[249,84+i*.6],[282,94+i*.1],[306,120]),48,ink.violet,.072,.49);
  }
  line(mouth,64,ink.lilac,.94,1.2);
  for(const side of [-1,1]){
    const near=side>0;
    const eye:Point=near?[324,121]:[213,87];
    const lip=near
      ? cubic([302,119],[317,96],[343,117],[342+21*curl,99-21*frill])
      : cubic([230,97],[261,69],[230,64],[259+20*curl,57-20*frill]);
    for(let i=0;i<=62;i++){
      const v=i/62;
      line(t=>{
        const [x,y]=lip(t);
        const k=1-t,roll=v*PI+t*5;
        return [x+side*v*k*14+sin(roll)*6*sin(t*PI),y+k*5*(v-.5)+cos(roll)*10*sin(t*PI)];
      },52,i%3?ink.violet:ink.ice,i===0||i===62 ? .7:.12,.5);
    }
    glow(eye,20,ink.ice,.34);
    beacon(eye,1.7,ink.flare);
  }
  ctx.restore();
}

// The ribbon's spine is a travelling S. Lift the fins along its local normal,
// then lay a translucent, tapered cylinder over the roots of the fin rays.
export function drawRibbon(ctx:CanvasRenderingContext2D,traits:Organism):void {
  const {ink,span,frill,curl,branch}=traits;
  const {random,line,glow,dot,beacon}=engraver(ctx,traits);
  const phase=random()*tau;
  const waves=tau*(1.015+.24*curl);
  const amplitude=39+23*curl;
  const length=324+19*span;
  const girth=19+11*span;
  const angle=-Math.atan(amplitude*waves/length);
  const center=128;
  ctx.save();
  const axis=(t:number,d:number,drag=0):Point=>{
    const a=waves*t;
    const slope=amplitude*waves*cos(a)/length;
    const n=d/Math.sqrt(1+slope*slope);
    return [356-length*t+n*slope-drag,center+amplitude*sin(a)+n];
  };
  const radius=(t:number)=>girth*(1-t)**.84*(1+.07*cos(tau*t*2.7));
  const pelt=(t:number,a:number)=>axis(t,radius(t)*sin(a),-radius(t)*cos(a)*.2);
  glow(axis(.21,0),152,ink.violet,.17);
  glow(axis(.61,0),115,ink.ice,.08);

  // Pleated dorsal and ventral fans, thin enough for the next fold to show.
  for(const side of [-1,1]){
    const dorsal=side<0;
    function sail(t:number,h:number):Point {
      const a=waves*t;
      const wave=sin((8+4*frill)*tau*t+phase-1.7*h);
      const k=(1-t)**.54;
      const height=dorsal
        ? (43+26*frill+23*sin(a+.9)+14*cos(t*19))*k
        : (16+11*frill+7*cos(a))*k;
      const flare=height*(1+.1*wave+.09*sin(46*t+phase));
      const reach=h*(dorsal?53:28)*(1-t)*(.86+.1*sin(38*t+1.9*h));
      // The free edge trails behind the base in the current rather than
      // following every bend of the trunk.
      const [x,y]=axis(t,side*radius(t)*.82,reach);
      const comb=dorsal ? .25+.75*Math.min(1,t*6) : 1;
      const room=Math.max(2,dorsal?y-25:243-y);
      const reachRatio=h*flare*comb/room;
      const rise=room*reachRatio/(1+reachRatio**5)**.2;
      return [x,y+side*rise+6*h*sin(7*h+t*12+phase)*k];
    }
    for(let i=0;i<=86;i++){
      const h=i/86;
      line(t=>sail(t,h),240,i%11===0?ink.ice:ink.violet,.067+.052*h**6,i===86 ? .97:.44);
    }
    for(let i=0;i<310;i++){
      const t=i/310;
      line(h=>sail(t,h),24,i%5?ink.violet:ink.lilac,.11+.11*sin(i*.31)**10,.49);
    }
    const rays=Math.round(27+branch*21);
    for(let i=0;i<rays;i++){
      const t=i/rays;
      const color=i%6===0?ink.flare:i%3?ink.ice:ink.lilac;
      const extension=1+random()*.16;
      line(h=>sail(t,h*extension),26,color,.57,.45);
      if(i%2===0)beacon(sail(t,extension),(.22+random()*.48)*(1-t),color);
    }
    for(let i=0;i<820;i++){
      const t=random();
      dot(sail(t,random()),.09+random()**4*.49,i%9?ink.lilac:ink.ice,.14+.68*random());
    }
  }

  // Herringbone ribs, longitudinal silk and a dotted luminous lateral line.
  for(let i=0;i<=145;i++){
    const a=tau*i/145;
    const specular=(.5+.5*cos(a+.75))**24;
    line(t=>pelt(t,a),135,i%13===0?ink.flare:i%7?ink.violet:ink.ice,.071+.16*specular,.48);
  }
  for(let i=0;i<175;i++){
    const t=i/175;
    line(s=>pelt(t-.012*(1-t)*sin(PI*s),s*PI-PI*.5),20,i%4?ink.violet:ink.ice,.175,.56);
  }
  for(let i=0;i<2250;i++){
    const t=random();
    dot(pelt(t,random()*tau),.13+random()**5*.49,i%7?ink.lilac:ink.flare,.14+.75*random());
  }
  for(let i=0;i<63;i++){
    const t=i/63;
    beacon(pelt(t,.28+.21*sin(t*19+phase)),(1-t)*1.24+.23,i%5===0?ink.flare:ink.ice);
  }

  // A split caudal fin continues the last turn of the spine.
  for(const side of [-1,1]){
    const a=axis(.85,radius(.85)*side),b=axis(.94,side*(13+10*branch));
    const tail=axis(1,3*side);
    for(let i=0;i<=27;i++){
      const v=i/27;
      line(cubic(a,[b[0]+14,b[1]-19*side*v],b,[tail[0],tail[1]+6*side*v]),
        42,i%4?ink.violet:ink.ice,.11,.46);
    }
  }

  // Head and overlapping gill plates aligned with the forward tangent.
  ctx.translate(356,center);
  ctx.rotate(angle);
  ctx.scale(1,girth/24);
  const jaw=cubic([-8,23],[16,30],[50,25],[69,8]);
  const brow=cubic([-8,-25],[34,-30],[38,-3],[72,0]);
  for(let i=0;i<=94;i++){
    const v=i/94;
    line(t=>{
      const a=brow(t),b=jaw(t);
      return [a[0]+v*(b[0]-a[0]),a[1]+v*(b[1]-a[1])+sin(t*PI)*sin(v*tau)*4];
    },60,i%9?ink.violet:ink.lilac,i===0||i===94 ? .97:.115,.6);
  }
  for(let i=0;i<5;i++){
    line(cubic([i*3,-22],[26+i*2,-21],[19+i*2,11],[-4+i*3,24]),48,i%2?ink.lilac:ink.ice,.58,.73);
  }
  const cleft=cubic([29,13],[43,16],[55,5],[71,4]);
  line(cleft,24,ink.violet,.62,3);
  line(cleft,24,ink.ice,.95,.68);
  glow([26,-7],19,ink.flare,.47);
  dot([26,-7],5.4,ink.lilac,.72);
  ctx.globalCompositeOperation='source-over';
  dot([26,-7],4.4,ink.ground,1);
  ctx.globalCompositeOperation='lighter';
  beacon([27,-8],1.75,ink.flare);
  for(let i=0;i<8;i++)dot([34+4*i,-5+i*.61],.94-i*.06,ink.ice,.8);

  // Fanned sensory streamers extending back over the crest.
  const plumes=5+Math.round(branch*7);
  for(let i=0;i<plumes;i++){
    const t=i/plumes;
    const hue=i%4===0?ink.flare:i%3?ink.ice:ink.violet;
    const w=3+random()*7;
    const stem=cubic([16-t*19,-21],[29,-64],[-31-t*43,-115+9*frill],[-77-t*51,-110+14*t+w]);
    for(let j=0;j<11;j++){
      const v=j/11;
      line(s=>{
        const [x,y]=stem(s);
        return [x+2*sin(15*s+t),y+sin(s*PI)*(v*w+12*sin(10*s+t*3))];
      },74,hue,j===0 ? .63:.11,.47);
    }
    beacon(stem(1),.36+.64*random(),hue);
  }
  ctx.restore();
}

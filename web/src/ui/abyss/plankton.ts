import {generator,type Organism} from './identity';
const {PI,sin,cos}=Math,tau=PI*2;

// An articulated colony. The distant polyps gather into a curling double helix.
export function drawShoal(c:CanvasRenderingContext2D,o:Organism){
  const rand=generator(o.seed),{ink}=o;
  const path=(t:number,a:number)=>{
    const u=(t-.5)*2,r=sin(t*PI)**.65;
    const phase=t*tau*(1.25+o.curl)+a;
    const depth=(1+cos(phase))*.5;
    return [24+430*t+cos(phase)*r*17,136+sin(t*tau+o.curl)*39+sin(phase)*r*(40+28*o.span),depth];
  };
  for(let i=0;i<260;i++){
    const a=(i%3)*tau/3+rand()*(.4+o.frill);
    c.beginPath();
    for(let j=0;j<=160;j++){const [x,y]=path(j/160,a);c.lineTo(x,y);}
    c.globalAlpha=.045;c.strokeStyle=i%3?ink.violet:ink.ice;c.lineWidth=.46;c.stroke();
  }
  const count=12+Math.round(o.branch*8);
  for(let i=0;i<count;i++){
    const t=(i+.5)/count,[x,y,z]=path(t,(i%3)*tau/3+.45);
    const r=(.4+z)*(.3+sin(t*PI))*(11+o.span*7);
    const color=i%4===0?ink.flare:i%3===0?ink.ice:ink.lilac;
    c.save();c.translate(x,y);c.rotate(t*4+o.curl*3);
    for(let j=1;j<=64;j++){
      const k=j/64;
      c.beginPath();c.ellipse(0,r*(k-.5),r*sin(k*PI),r*(.25+.3*o.frill),k*.7,0,tau);
      c.strokeStyle=j%5===0?color:ink.violet;c.lineWidth=.48;c.globalAlpha=.21;c.stroke();
    }
    for(let n=0;n<120;n++){
      const a=rand()*tau,f=rand()**2;
      c.globalAlpha=rand()*.8;c.fillStyle=color;c.fillRect(r*f*cos(a),r*f*sin(a),1,1);
    }
    c.restore();
  }
}

// Transparent interlocking radial frustules, like a glass diatom under darkfield light.
export function drawPrism(c:CanvasRenderingContext2D,o:Organism){
  const {ink}=o,rand=generator(o.seed),lobes=5+Math.round(o.branch*7);
  c.translate(240,134);c.rotate((o.curl-.5)*.55);
  c.scale(1.35+o.span*.48,.92);
  function vertex(a:number,u:number){
    const lobe=(1+cos(lobes*a+u*o.curl*1.5))*.5;
    const r=115*u*(.75+.25*lobe**(2+o.frill*5));
    return [r*cos(a),r*sin(a)];
  }
  for(let s=0;s<300;s++){
    const u=s/300;
    c.beginPath();
    for(let i=0;i<=300;i++){const [x,y]=vertex(i*tau/300,u);c.lineTo(x,y);}
    c.strokeStyle=s%32<2?ink.ice:s%5?ink.violet:ink.lilac;
    c.lineWidth=.34;c.globalAlpha=.07+.16*Math.sin(u*17)**6;c.stroke();
  }
  for(let i=0;i<lobes*72;i++){
    const a=tau*i/(lobes*72),color=i%17?ink.violet:ink.flare;
    c.beginPath();
    for(let j=0;j<60;j++){
      const u=j/60,[x,y]=vertex(a+sin(tau*u)*o.curl*.2,u);
      c.lineTo(x,y);
      if(rand()<.08){c.fillStyle=j%3?ink.ice:ink.flare;c.globalAlpha=rand();c.fillRect(x,y,rand()*1.1,rand()*1.1);}
    }
    c.globalAlpha=.23;c.strokeStyle=color;c.lineWidth=.4;c.stroke();
  }
  for(let i=0;i<lobes;i++){
    const a=tau*(i-.17*o.curl)/lobes,[x,y]=vertex(a,.92);
    for(let j=0;j<65;j++){
      c.beginPath();c.ellipse(.59*x,.59*y,18+j*.35,2+j*.16,a+j*.002,0,tau);
      c.globalAlpha=.18;c.strokeStyle=j%3?ink.ice:ink.flare;c.lineWidth=.37;c.stroke();
    }
  }
}

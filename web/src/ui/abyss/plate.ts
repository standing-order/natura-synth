import type {Organism} from './identity';
import {generator} from './identity';
import {drawRay,drawRibbon} from './pelagic';
import {drawBloom,drawNautilus} from './reef';
import {drawShoal,drawPrism} from './plankton';

export function paintPlate(canvas:OffscreenCanvas|HTMLCanvasElement,traits:Organism){
  const context=canvas.getContext('2d');
  if(!context)return;
  // The offscreen and window 2D contexts share this drawing subset.
  const c=context as CanvasRenderingContext2D;
  const {ink,span,curl,branch,frill}=traits;
  const {cos,sin,PI}=Math,tau=PI*2,random=generator(traits.seed);
  c.scale(canvas.width/480,canvas.height/268);
    function haze(x:number,y:number,r:number,color:string,opacity:number) {
      const g = c.createRadialGradient(x,y,0,x,y,r);
      g.addColorStop(0,color);
      g.addColorStop(1,color+'00');
      c.globalAlpha = opacity;
      c.fillStyle = g;
      c.fillRect(x-r,y-r,2*r,2*r);
    }
    function line(color:string|CanvasGradient,opacity:number,width:number) {
      c.strokeStyle = color;
      c.globalAlpha = opacity;
      c.lineWidth = width;
      c.stroke();
    }

    c.globalCompositeOperation = 'lighter';
    haze(262,137,166,ink.violet,.105);
    haze(306,110,111,ink.violet,.16);
    haze(265,125,64,ink.ice,.055);
    for (let i = 0;i<650;i++) {
      const x = random()*480,y = random()*268,s = .19+random()**5*.9;
      c.fillStyle = i%4 ? ink.lilac : ink.ice;
      c.globalAlpha = .05+random()**2*.62;
      c.beginPath();
      c.arc(x,y,.56*s,0,tau);
      c.fill();
      if (s>.95) haze(x,y,s*4,ink.violet,.19);
    }


  c.save();
  if(traits.form==='ray')drawRay(c,traits);
  if(traits.form==='ribbon')drawRibbon(c,traits);
  if(traits.form==='bloom')drawBloom(c,traits);
  if(traits.form==='nautilus')drawNautilus(c,traits);
  if(traits.form==='shoal')drawShoal(c,traits);
  if(traits.form==='prism')drawPrism(c,traits);
  if(traits.form==='medusa'){
    const ribs=8+2*Math.round(branch*8),arms=12+Math.round(12*branch);
    // The swimming axis points up and to the right. Project a fluted bell onto
    // that axis, keeping the near and far sides of the rim distinct.
    function point(a:number,t:number) {
      const k = 1-t,f = k**6;
      const twist = a+.5*t+.1*sin(4*a)*k;
      const flute = cos(ribs*a);
      const u = (85+54*span)*sin(t*PI*.5)+f*(6*flute+9*sin(5*a)+1.6*sin(2*ribs*a));
      const r = (74+34*frill)*cos(t*PI*.5)**.94*(1+.07*k*sin(4*a)+.033*flute+.019*f*cos(2*ribs*a));
      const across = r*sin(twist);
      const axial = u*.92+r*cos(twist)*.39;
      return [282+.91*axial+.415*across,133-.415*axial+.91*across];
    }

    // Bundles of fine tendrils at different depths, tapering into the current.
    for (let bundle = 0;bundle<arms;bundle++) {
      const a = bundle*tau/arms;
      const [x,y] = point(a,.04);
      const reach = x*(.58+.46*random());
      const phase = .42*sin(a*3)+a*.46;
      const bend = 8+10*curl+random()*23;
      const breadth = 3+random()*8;
      const color = bundle%5===0 ? ink.ice : bundle%4===0 ? ink.flare : bundle%3===0 ? ink.lilac : ink.violet;
      for (let strand = 0;strand<9;strand++) {
        const s = strand/9-.5;
        const count = 120;
        const len = reach*(1-.05*random());
        const g = c.createLinearGradient(x,0,x-len,0);
        g.addColorStop(0,color+'44');
        g.addColorStop(.32,color);
        g.addColorStop(.84,color+'94');
        g.addColorStop(1,color+'00');
        c.beginPath();
        for (let j = 0;j<=count;j++) {
          const t = j/count;
          const dx = x-t*len+sin(t*tau)*sin(a)*12;
          const dy = y+(107-y)*t+sin(t*PI)*(56+bend*sin(t*(3+4*curl)+phase))+
            s*breadth*(sin(t*13+a)+1.6)+4*sin(t*15+phase);
          c.lineTo(dx,dy);
        }
        line(g,strand===0 ? .73 : .16,strand===0 ? .74 : .39);
      }
    }

    // Ruffled oral arms.
    for (let n = 0;n<5;n++) {
      const a = tau*n/5;
      const color = n===1 ? ink.ice : n===2 ? ink.flare : ink.violet;
      const g = c.createLinearGradient(304,0,108-25*sin(a),0);
      g.addColorStop(0,color+'00');
      g.addColorStop(.17,color);
      g.addColorStop(.68,color+'bf');
      g.addColorStop(1,color+'00');
      for (let j = 0;j<44;j++) {
        const v = j/44;
        c.beginPath();
        for (let i = 0;i<=165;i++) {
          const t = i/165;
          const fold = sin(t*(16+16*curl)+a+v*1.8+sin(t*8)*2);
          const x = 299-t*(191+25*sin(a))+cos(a)*8+fold*4;
          const y = 114+t*(22+sin(a)*22)+sin(t*PI)*(54+19*cos(t*6+a))
            +20*(1-t)*sin(a+v*2)+fold*(1-t)*15+sin(t*61+v*3)*3;
          c.lineTo(x,y);
        }
        line(g,.175,.37);
      }
    }

    // Radial ribs.
    for (let i = 0;i<620;i++) {
      const a = i/620*tau;
      c.beginPath();
      for (let j = 0;j<=64;j++) {
        const [x,y] = point(a,j/64);
        c.lineTo(x,y);
      }
      const light = Math.max(0,cos(ribs*a))**8;
      line(sin(a*3)>.52 ? ink.ice : cos(ribs*.5*a)>.92 ? ink.lilac : ink.violet,.069+light*.32,.42);
    }

    // Fine contour threads on the translucent dome.
    for (let i = 0;i<190;i++) {
      const t = (i/190)**1.6;
      c.beginPath();
      for (let j = 0;j<=360;j++) {
        const [x,y] = point(j*tau/360,t);
        c.lineTo(x,y);
      }
      line(i<3 ? ink.lilac : i<7 ? ink.ice : ink.violet,i<7 ? .29 : .105,.42);
    }
    for (let i = 0;i<6200;i++) {
      const a = random()*tau,t = random()**1.6;
      const [x,y] = point(a,t);
      const r = .08+random()**5*.5;
      c.globalAlpha = .2+random()*.74;
      c.fillStyle = i%4===0 ? ink.ice : i%7 ? ink.lilac : ink.flare;
      c.fillRect(x+random()*1.4,y+random()*1.4,r,r);
    }
    for (let i = 0;i<56;i++) {
      const [x,y] = point(tau*random(),random()*.48);
      const r = .3+random()**3;
      const color = i%4===0 ? ink.ice : i%3===0 ? ink.flare : ink.lilac;
      haze(x,y,r*7,color,.2);
      haze(x,y,r*1.6,color,.96);
    }

  }
  c.restore();
    // Wide bloom around the highest concentrations of threads.
    if ('filter' in c) {
      c.filter = 'blur(8px)';
      c.globalAlpha = .27;
      c.drawImage(c.canvas,0,0,480,268);
      c.filter = 'none';
    }
    c.globalCompositeOperation = 'source-over';
    c.globalAlpha = 1;
    const fade = c.createRadialGradient(0,0,0,0,0,240);
    fade.addColorStop(0,ink.ground+'00');
    fade.addColorStop(.73,ink.ground+'00');
    fade.addColorStop(1,ink.ground);
    c.globalCompositeOperation='destination-out';
    c.translate(240,134);
    c.scale(1,268/480);
    c.fillStyle = fade;
    c.fillRect(-240,-240,480,480);
  }

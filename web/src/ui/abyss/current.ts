import type {Plate} from './portraits';
import {forms, type Form} from './identity';

// The two illuminated surfaces are illustrated once. Each body plan has a
// different swimming stroke. A passing wave of light lags the bell's contraction.
const vertex=`#version 300 es
out vec2 uv;
void main(){
  vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
  uv=vec2(p.x,1.-p.y);
  gl_Position=vec4(p*2.-1.,0.,1.);
}`;
const fragment=`#version 300 es
precision highp float;
in vec2 uv;
uniform sampler2D leftPlate,rightPlate;
uniform vec4 state;
uniform vec4 color;
uniform ivec2 species;
out vec4 result;

vec4 swim(sampler2D image, int kind){
  float t=state.x, p=state.y;
  vec2 xy=uv-.5;
  float tail=1.-smoothstep(.0,.69,uv.x);
  float wave=sin(9.*uv.x+1.47*t);
  float bell=sin(t*1.42)+.42*sin(2.84*t);
  float phase=uv.x;
  if(kind==0){
    // Jelly bell, then the current catches its trailing filaments.
    xy.y+=tail*wave*.042;
    xy.x-=tail*sin(uv.y*14.+t)*.008;
    xy.y*=1.+(.035*bell+.055*p)*(1.-tail);
    xy.x+=.011*bell-.016*p;
  }else if(kind==1){
    // Downstroke rolls toward both wingtips.
    xy.y+=sin(abs(xy.x)*7.-1.4*t)*(.009+abs(xy.x)*.07);
    xy.x*=1.+.028*sin(1.4*t)+.023*p;
    phase=abs(xy.x)*2.;
  }else if(kind==2||kind==5){
    xy.y+=.036*wave+.012*sin(15.*uv.x+t*2.);
    xy.x+=.012*sin(11.*uv.y+t*1.25);
  }else{
    float a=atan(xy.y,xy.x),r=length(xy);
    float turn=(kind==6?.07:.025)*sin(t*.6)+.06*sin(6.*r-t);
    xy=mat2(cos(turn),sin(turn),-sin(turn),cos(turn))*xy;
    float flutter=kind==3?.08:.02;
    xy*=1.+flutter*r*sin(a*6.+1.5*t)-.033*p;
    if(kind==4)xy.y+=.034*tail*wave;
    phase=r*2.;
  }
  xy.y+=.018*sin(t*.76)+.004*wave;
  xy.x+=.012*sin(t*.45);
  xy*=1.-.022*p;
  xy.y+=color.z*.006*sin(40.*uv.x-2.*t+sin(12.*uv.y+t));
  float trail=sin(phase*9.+t*1.7);
  vec4 light=texture(image,xy+.5);
  float pulse=pow(max(0.,trail),6.);
  light.rgb*=.86+.22*color.x+.09*trail+p*(.35+.43*pulse);
  light.rgb+=light.bgr*(.14*color.y+.12*color.w)*pulse;
  // Preserve premultiplied alpha under additive light.
  light.a=max(light.a,max(max(light.r,light.g),light.b));
  return light;
}
void main(){
  if(state.w>.5){result=mix(texture(leftPlate,uv),texture(rightPlate,uv),state.z);return;}
  vec4 light=swim(leftPlate,species.x);
  if(state.z>0.)light=mix(light,swim(rightPlate,species.y),state.z);
  result=light;
}`;

export interface Scene {
  load:(a:Plate,b:Plate,kind:Form,second:Form)=>void;
  draw:(time:number,pulse:number,blend:number,still:boolean,cut:number,res:number,drive:number,tail:number)=>void;
  release:()=>void;
}
export function ocean(canvas:HTMLCanvasElement):Scene{
  const gl=canvas.getContext('webgl2',{antialias:false,depth:false,stencil:false,powerPreference:'low-power',failIfMajorPerformanceCaveat:true});
  if(!gl)return surface(canvas);
  const program=gl.createProgram()!;
  for(const [type,source] of [[gl.VERTEX_SHADER,vertex],[gl.FRAGMENT_SHADER,fragment]] as const){
    const shader=gl.createShader(type)!;
    gl.shaderSource(shader,source);gl.compileShader(shader);
    gl.attachShader(program,shader);gl.deleteShader(shader);
  }
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error('Illustration shaders unavailable');
  gl.useProgram(program);
  const state=gl.getUniformLocation(program,'state'),color=gl.getUniformLocation(program,'color'),species=gl.getUniformLocation(program,'species');
  const textures=['leftPlate','rightPlate'].map((name,i)=>{
    const texture=gl.createTexture();
    gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(gl.TEXTURE_2D,texture);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
    gl.uniform1i(gl.getUniformLocation(program,name),i);
    return texture;
  });
  gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL,true);
  canvas.dataset.renderer='webgl2';
  return {
    load(a,b,kind,second){
      for(let i=0;i<2;i++){
        gl.activeTexture(gl.TEXTURE0+i);
        gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,i===0?a:b);
      }
      gl.uniform2i(species,forms.indexOf(kind),forms.indexOf(second));
    },
    draw(time,pulse,blend,still,cut,res,drive,tail){
      gl.uniform4f(state,time,pulse,blend,still?1:0);
      gl.uniform4f(color,cut,res,drive,tail);
      gl.drawArrays(gl.TRIANGLES,0,3);
    },
    release(){
      textures.forEach(texture=>gl.deleteTexture(texture));
      gl.deleteProgram(program);
      gl.getExtension('WEBGL_lose_context')?.loseContext();
    }
  };
}

// A lightweight path for machines without hardware WebGL. Reuse a cached
// surface and modulate its stroke and luminance without a pixel readback.
export function surface(canvas:HTMLCanvasElement):Scene{
  const ctx=canvas.getContext('2d')!;
  canvas.dataset.renderer='canvas';
  let left:Plate,right:Plate;
  return {
    load(a,b){left=a;right=b;},
    draw(t,p,blend,still,cut,res,drive,tail){
      const {width:w,height:h}=canvas;
      ctx.clearRect(0,0,w,h);
      ctx.save();
      if(!still){
        ctx.translate(w*(.5+.009*Math.sin(t*.63)),h*(.5+.021*Math.sin(t*.82)));
        ctx.rotate(.021*Math.sin(t*.71)+.006*drive*Math.sin(t*4));
        ctx.scale(1+.019*Math.sin(1.45*t)+.018*p,1-.022*Math.sin(1.45*t)+.039*p);
        ctx.translate(-w*.5,-h*.5);
      }
      ctx.globalCompositeOperation='lighter';
      const glow=still?0:p*(.25+.11*res+.09*tail)+.12*cut;
      for(let i=0;i<2;i++){
        const amount=i?blend:1-blend;
        if(amount<=0)continue;
        ctx.globalAlpha=amount;
        ctx.drawImage(i?right:left,0,0,w,h);
        if(glow>.01){
          ctx.globalAlpha=glow*amount;
          ctx.drawImage(i?right:left,0,0,w,h);
        }
      }
      ctx.restore();
    },
    release(){}
  };
}

#pragma once
#include "../dsp/Halfband.h"
#include "Memory.h"
namespace natura::fx {
struct Stereo {double left{},right{};};
inline double dbGain(double db)noexcept{return dsp::exp2(db/6.020599913279624);}
inline double decibels(double value)noexcept{return value>1e-12?6.020599913279624*dsp::log2(value):-240;}
inline double pole(double hz,double rate)noexcept{return 1-dsp::exp(-2*dsp::pi*std::clamp(hz,1.0,rate*.45)/rate);}
inline double softLimit(double x)noexcept{return std::isfinite(x)?2*dsp::soft(x*.5):0;}
struct Lowpass {double state{};double tick(double x,double coefficient)noexcept {state=dsp::flush(state+coefficient*(x-state));return state;}};
struct Dc {double previous{},state{};double tick(double x,double rate)noexcept {state=dsp::flush(x-previous+dsp::exp(-2*dsp::pi*2.5/rate)*state);previous=x;return state;}};
inline double fadeShape(double t)noexcept {t=std::clamp(t,0.0,1.0);return t*t*(3-2*t);}
struct Ramp {
  double value{},target{},step{};unsigned remaining{};
  double tick(double goal,unsigned frames)noexcept {if(goal!=target){target=goal;remaining=std::max(1u,frames);step=(target-value)/remaining;}if(remaining){value+=step;if(!--remaining)value=target;}return value;}
};
struct Tap {
  double current{},next{},pending{};unsigned fade{},length{480};bool ready{};
  void configure(double target,unsigned frames,bool bend=false)noexcept {
    target=std::max(2.0,target);length=std::max(1u,frames);pending=target;
    if(!ready){current=next=target;ready=true;}
    if(bend){current+=(target-current)/(length*3.5);next=current;fade=0;return;}
    if(!fade&&std::abs(pending-current)>.05){next=pending;fade=length;}
  }
  template<unsigned N> double read(const Line<N>& line,const Access& a)noexcept {
    if(!fade)return line.read(current,a);
    const double t=fadeShape(1-static_cast<double>(fade)/length),result=line.read(current,a)*(1-t)+line.read(next,a)*t;
    if(!--fade)current=next;
    return result;
  }
};
struct Biquad {
  double b0{1},b1{},b2{},a1{},a2{},z1{},z2{};
  double tick(double x)noexcept {const double y=b0*x+z1;z1=dsp::flush(b1*x-a1*y+z2);z2=dsp::flush(b2*x-a2*y);return std::isfinite(y)?y:0;}
  // Original bilinear biquads; mode: low/high shelf, peak, high/low pass.
  void configure(unsigned mode,double frequency,double gain,double rate)noexcept {
    const double f=std::clamp(frequency/rate,.00001,.45),s=dsp::sine(f),c=dsp::sine(dsp::wrap(f+.25)),A=dbGain(gain*.5),alpha=s*.7071067811865475,beta=2*std::sqrt(A)*alpha;
    double x0=1,x1=0,x2=0,y0=1,y1=0,y2=0;
    if(mode==0){x0=A*((A+1)-(A-1)*c+beta);x1=2*A*((A-1)-(A+1)*c);x2=A*((A+1)-(A-1)*c-beta);y0=(A+1)+(A-1)*c+beta;y1=-2*((A-1)+(A+1)*c);y2=(A+1)+(A-1)*c-beta;}
    else if(mode==1){x0=A*((A+1)+(A-1)*c+beta);x1=-2*A*((A-1)+(A+1)*c);x2=A*((A+1)+(A-1)*c-beta);y0=(A+1)-(A-1)*c+beta;y1=2*((A-1)-(A+1)*c);y2=(A+1)-(A-1)*c-beta;}
    else if(mode==2){x0=1+alpha*A;x1=-2*c;x2=1-alpha*A;y0=1+alpha/A;y1=-2*c;y2=1-alpha/A;}
    else {x0=mode==3?(1+c)*.5:(1-c)*.5;x1=mode==3?-(1+c):1-c;x2=x0;y0=1+alpha;y1=-2*c;y2=1-alpha;}
    b0=x0/y0;b1=x1/y0;b2=x2/y0;a1=y1/y0;a2=y2/y0;
  }
};
inline void hadamard(std::array<double,16>& v,unsigned count)noexcept {for(unsigned width=1;width<count;width*=2)for(unsigned i=0;i<count;i+=2*width)for(unsigned j=0;j<width;j++){const double a=v[i+j],b=v[i+j+width];v[i+j]=a+b;v[i+j+width]=a-b;}const double gain=count==16?.25:.3535533905932738;for(unsigned i=0;i<count;i++)v[i]*=gain;}
}

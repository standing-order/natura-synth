#pragma once
#include "Primitives.h"
#include "../generated/Parameters.h"
namespace natura::fx {
using Controls=std::array<double,parameters.size()>;
inline double get(const Controls& p,Param id)noexcept{return p[index(id)];}
inline double noise(std::uint32_t& state)noexcept {state=state?state:1;state^=state<<13;state^=state>>17;state^=state<<5;return static_cast<double>(state)/2147483648.0-1;}
struct Drive {
  std::array<dsp::Interpolator,2> up{};std::array<dsp::Decimator,2> down{};std::array<Lowpass,2> tone{};std::array<Dc,2> dc{};
  double gain{2},toneCoefficient{.5},output{1},inputPower{},outputPower{},compensation{1};
  void configure(const Controls& p,double rate)noexcept {gain=dbGain(get(p,Param::fx_drive_amount));toneCoefficient=pole(800*dsp::exp2(get(p,Param::fx_drive_tone)*.043),rate);output=dbGain(get(p,Param::fx_drive_output));}
  Stereo tick(Stereo in,unsigned mode,double rate)noexcept {
    const std::array<double,2> input{in.left,in.right};std::array<double,2> wet{};
    for(unsigned c=0;c<2;c++){auto samples=up[c].tick(input[c],4);for(unsigned i=0;i<4;i++){
      const double dry=samples[i],x=std::clamp(dry*gain,-6.0,6.0);double shaped;
      if(mode==0)shaped=dsp::soft(x+.06*x*x);else if(mode==1)shaped=dsp::soft(x);else if(mode==2)shaped=dsp::soft(x/(1+.08*std::abs(x)));else shaped=dsp::soft(x*3);
      samples[i]=shaped/std::sqrt(gain)-dry;
    }wet[c]=dc[c].tick(input[c]+tone[c].tick(down[c].tick(samples,4),toneCoefficient),rate);}
    const double a=1/(rate*.02);inputPower+=a*((in.left*in.left+in.right*in.right)*.5-inputPower);outputPower+=a*((wet[0]*wet[0]+wet[1]*wet[1])*.5-outputPower);
    const double target=std::clamp(std::sqrt((inputPower+1e-12)/(outputPower+1e-12)),.025,8.0);compensation+=a*(target-compensation);
    return {wet[0]*compensation*output,wet[1]*compensation*output};
  }
};
struct Ensemble {
  std::array<Lowpass,2> inputFilter{},outputFilter{};double phase{},rateHz{.6},depth{.5},width{.8},coefficient{.6},envelope{};std::uint32_t random{1};
  void configure(const Controls& p,double rate)noexcept {rateHz=get(p,Param::fx_ensemble_rate);depth=get(p,Param::fx_ensemble_depth)*.01;width=get(p,Param::fx_ensemble_width)*.01;coefficient=pole(9000,rate);}
  Stereo tick(Stereo in,unsigned mode,double rate,Storage& memory,const Access& a)noexcept {
    const double l=inputFilter[0].tick(in.left,coefficient),r=inputFilter[1].tick(in.right,coefficient);memory.ensemble[0].write(l,a);memory.ensemble[1].write(r,a);
    const unsigned heads=mode==2?3:1;double left=0,right=0;envelope+=(std::max(std::abs(l),std::abs(r))-envelope)/(rate*.025);
    for(unsigned h=0;h<heads;h++){const double offset=h/3.0,base=mode==0?.012:mode==1?.018:.022;const double p=dsp::wrap(phase+offset),q=dsp::wrap(phase+offset+width*.25);
      const double d=base+depth*.005*(dsp::sine(p)+.15*dsp::sine(dsp::wrap(p*3))),e=base+depth*.005*(dsp::sine(q)+.15*dsp::sine(dsp::wrap(q*3)));
      left+=memory.ensemble[0].read(d*rate,a);right+=memory.ensemble[1].read(e*rate,a);
    }
    phase=dsp::wrap(phase+rateHz/rate);const double clockNoise=noise(random)*4e-6*std::min(envelope*8,1.0);left=outputFilter[0].tick(left/heads+clockNoise,coefficient);right=outputFilter[1].tick(right/heads-clockNoise,coefficient);
    return {left,right};
  }
};
struct Phaser {
  std::array<std::array<double,12>,2> state{};std::array<double,2> feedbackState{},coefficient{.8,.8},target{.8,.8};double phase{},rateHz{.3},depth{.7},feedback{.2},spread{.125};
  void configure(const Controls& p,double rate,double bpm)noexcept {rateHz=get(p,Param::fx_phaser_sync)>.5?bpm/(60*divisionQuarters[static_cast<unsigned>(std::round(get(p,Param::fx_phaser_division)))]):get(p,Param::fx_phaser_rate);depth=get(p,Param::fx_phaser_depth)*.01;feedback=get(p,Param::fx_phaser_feedback)*.01;spread=get(p,Param::fx_phaser_spread)/360+(get(p,Param::fx_phaser_quadrature)>.5?.25:0);
    for(unsigned c=0;c<2;c++){const double f=std::clamp(650*dsp::exp2(3*depth*dsp::sine(dsp::wrap(phase+c*spread))),30.0,rate*.35),g=dsp::tangent(dsp::pi*f/rate);target[c]=(1-g)/(1+g);}}
  Stereo tick(Stereo in,unsigned mode,double rate)noexcept {const unsigned count=4*(mode+1);std::array<double,2> v{in.left,in.right};for(unsigned c=0;c<2;c++){coefficient[c]+=(target[c]-coefficient[c])*.125;double x=v[c]+softLimit(feedbackState[c]*feedback);for(unsigned s=0;s<12;s++){const double y=-coefficient[c]*x+state[c][s];state[c][s]=dsp::flush(x+coefficient[c]*y);x=y;if(s+1==count)v[c]=y;}feedbackState[c]=v[c];v[c]/=std::sqrt(1+feedback*feedback);}phase=dsp::wrap(phase+rateHz/rate);return {v[0],v[1]};}
};
struct Delay {
  std::array<Tap,2> tap{};std::array<Lowpass,2> high{},low{};double seconds{.375},feedback{.4},hp{.01},lp{.5},duck{.2},envelope{},phase{};double pingpong{1},pingTarget{1};
  void configure(const Controls& p,double rate,double bpm,unsigned mode)noexcept {seconds=get(p,Param::fx_delay_sync)>.5?60*divisionQuarters[static_cast<unsigned>(std::round(get(p,Param::fx_delay_division)))]/bpm:get(p,Param::fx_delay_time)*.001;seconds=std::clamp(seconds,2/rate,maximumDelaySeconds);feedback=get(p,Param::fx_delay_feedback)*.01;hp=pole(get(p,Param::fx_delay_highpass),rate);lp=pole(std::min(get(p,Param::fx_delay_lowpass),mode==0?11000.0:mode==1?6000.0:20000.0),rate);duck=get(p,Param::fx_delay_duck)*.01;pingTarget=get(p,Param::fx_delay_pingpong);}
  Stereo tick(Stereo in,unsigned mode,double rate,Storage& memory,const Access& a)noexcept {
    const double target=seconds*rate,wow=mode==0?target*(.0012*dsp::sine(phase)+.00018*dsp::sine(dsp::wrap(phase*21.6129))):0;std::array<double,2> wet{};
    for(unsigned c=0;c<2;c++){tap[c].configure(target+wow,static_cast<unsigned>(rate*.02),mode==0);wet[c]=tap[c].read(memory.delay[c],a);}
    const std::array<double,2> input{in.left,in.right};for(unsigned c=0;c<2;c++){pingpong+=(pingTarget-pingpong)*.0625;double value=wet[c]*(1-pingpong)+wet[1-c]*pingpong;value-=high[c].tick(value,hp);value=low[c].tick(value,lp);if(mode!=2)value=dsp::soft(value*(mode==0?1.2:1.05))/(mode==0?1.2:1.05);memory.delay[c].write(softLimit(input[c]+value*feedback),a);}
    const double level=std::max(std::abs(in.left),std::abs(in.right));envelope+=(level-envelope)/(rate*(level>envelope?.004:.15));const double duckGain=1/(1+envelope*duck*8);phase=dsp::wrap(phase+.31/rate);return {wet[0]*duckGain,wet[1]*duckGain};
  }
};
struct Reverb {
  std::array<Tap,2> predelay{};std::array<Tap,16> tap{};std::array<Lowpass,16> damp{};std::array<double,16> gains{};double size{.5},decay{2.5},preSeconds{.02},coefficient{.5},width{.8},kick{},kickPhase{},envelope{},previousLevel{};unsigned springs{3};std::uint32_t random{1};
  inline static constexpr std::array<double,16> times{.0307,.0371,.0413,.0439,.0533,.0593,.0671,.0719,.0797,.0893,.0971,.1039,.1133,.1277,.1399,.1493};
  void configure(const Controls& p,double rate,unsigned mode,unsigned springCount)noexcept {size=get(p,Param::fx_reverb_size)*.01;decay=get(p,Param::fx_reverb_decay);preSeconds=get(p,Param::fx_reverb_predelay)*.001;coefficient=pole(15000*dsp::exp2(-get(p,Param::fx_reverb_damping)*.045),rate);width=get(p,Param::fx_reverb_width)*.01;springs=springCount;
    for(unsigned i=0;i<16;i++){const double seconds=mode==0?times[i]*(.7+.5*size):times[i]*(mode==1?.28+.4*size:.6+1.1*size);gains[i]=dsp::exp2(-9.965784284662087*seconds/decay);tap[i].pending=seconds*rate;}}
  double allpass(double input,unsigned line,double seconds,double rate,Storage& memory,const Access& a)noexcept {const double delayed=memory.dispersion[line].read(seconds*rate,a),gain=.62+.1*size,output=delayed-gain*input;memory.dispersion[line].write(input+gain*output,a);return output;}
  Stereo tick(Stereo in,unsigned mode,double rate,Storage& memory,const Access& a)noexcept {
    const std::array<double,2> dry{in.left,in.right};std::array<double,2> input{};for(unsigned c=0;c<2;c++){predelay[c].configure(std::max(2.0,preSeconds*rate),static_cast<unsigned>(rate*.02));input[c]=preSeconds<=0?dry[c]:predelay[c].read(memory.predelay[c],a);memory.predelay[c].write(dry[c],a);}
    double left=0,right=0;
    // Keep the onset detector warm in every topology. Entering Spring from
    // Plate/Hall must not turn a sustained signal into a synthetic crash.
    const double level=std::max(std::abs(input[0]),std::abs(input[1]));const bool transient=level>envelope*3+.08&&level>previousLevel+.08;previousLevel=level;envelope+=(level-envelope)/(rate*.01);
    if(mode==0){if(transient)kick=std::max(kick,std::min(1.0,level));kick*=1-1/(rate*.025);kickPhase=dsp::wrap(kickPhase+(200+3800*kick*kick)/rate);const double crash=kick*(noise(random)*.08+dsp::sine(kickPhase)*.1);
      for(unsigned arm=0;arm<3;arm++){tap[arm].configure(tap[arm].pending,static_cast<unsigned>(rate*.02));const double delayed=tap[arm].read(memory.tank[arm],a);double excitation=.5*(input[0]+input[1])+.2*(input[0]-input[1])*(arm==1?-1:1)+crash;
        for(unsigned section=0;section<4;section++)excitation=allpass(excitation,arm*4+section,(.0017+section*.0013)*(1+arm*.13)*(.7+size*.6),rate,memory,a);
        const double value=arm<springs?softLimit(excitation*.35+damp[arm].tick(delayed,coefficient)*gains[arm]):0;memory.tank[arm].write(value,a);if(arm<springs){const double pan=arm==0?-.7:arm==1?.7:0;left+=delayed*std::sqrt(1-pan)*.35;right+=delayed*std::sqrt(1+pan)*.35;}}
      for(unsigned i=3;i<16;i++)memory.tank[i].write(0,a);
    }else{
      const unsigned count=mode==1?8:16;double l=input[0],r=input[1];for(unsigned i=0;i<4;i++){l=allpass(l,i,(.0019+i*.0011),rate,memory,a);r=allpass(r,i+4,(.0023+i*.0013),rate,memory,a);}for(unsigned i=8;i<12;i++)memory.dispersion[i].write(0,a);
      std::array<double,16> values{};for(unsigned i=0;i<count;i++){tap[i].configure(tap[i].pending,static_cast<unsigned>(rate*.02));values[i]=damp[i].tick(tap[i].read(memory.tank[i],a),coefficient);left+=values[i]*(i%2?-.25:.25);right+=values[i]*(i%4<2?.25:-.25);}
      hadamard(values,count);for(unsigned i=0;i<16;i++)memory.tank[i].write(i<count?softLimit(values[i]*gains[i]+(i%2?l:r)*.25):0,a);
    }
    const double mid=(left+right)*.5,side=(left-right)*.5*width;return {mid+side,mid-side};
  }
};
struct Eq {
  std::array<std::array<Biquad,5>,2> filters{};
  void configure(const Controls& p,double rate)noexcept {for(auto& row:filters){row[0].configure(0,150,get(p,Param::fx_eq_low),rate);row[1].configure(2,get(p,Param::fx_eq_midfreq),get(p,Param::fx_eq_mid),rate);row[2].configure(1,6000,get(p,Param::fx_eq_high),rate);row[3].configure(3,get(p,Param::fx_eq_highpass),0,rate);row[4].configure(4,get(p,Param::fx_eq_lowpass),0,rate);}}
  Stereo tick(Stereo in)noexcept {std::array<double,2> v{in.left,in.right};for(unsigned c=0;c<2;c++)for(auto& f:filters[c])v[c]=f.tick(v[c]);return {v[0],v[1]};}
};
struct Comp {
  double threshold{-18},ratio{3},attack{.002},release{.0002},makeup{1},envelope{},gain{1};
  void configure(const Controls& p,double rate)noexcept {threshold=get(p,Param::fx_comp_threshold);ratio=get(p,Param::fx_comp_ratio);attack=1-dsp::exp(-1/(rate*get(p,Param::fx_comp_attack)*.001));release=1-dsp::exp(-1/(rate*get(p,Param::fx_comp_release)*.001));makeup=dbGain(get(p,Param::fx_comp_makeup));}
  Stereo tick(Stereo in)noexcept {const double level=std::max(std::abs(in.left),std::abs(in.right));envelope+=(level-envelope)*(level>envelope?attack:release);const double over=decibels(envelope)-threshold,knee=6;double reduction=0;if(over>knee*.5)reduction=over*(1-1/ratio);else if(over>-knee*.5)reduction=(over+knee*.5)*(over+knee*.5)/(2*knee)*(1-1/ratio);const double target=dbGain(-reduction);gain+=(target-gain)*(target<gain?attack:release);return {in.left*gain*makeup,in.right*gain*makeup};}
};
}

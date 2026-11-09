#pragma once
#include "Primitives.h"
namespace natura::fx {
class Output {
public:
  void prepare(double rate)noexcept {rate_=rate;pole_=dsp::exp(-2*dsp::pi*2.5/rate);up_={};down_={};previous_={};blocked_={};volume_=0;ready_=false;peak_=0;}
  Stereo tick(Stereo input,double volume,double limiter)noexcept {
    if(!ready_){volume_=volume;ready_=true;}volume_+=(volume-volume_)/(rate_*.005);
    std::array<double,2> values{input.left*volume_,input.right*volume_};
    for(unsigned c=0;c<2;c++){
      auto samples=up_[c].tick(values[c],2);
      for(unsigned i=0;i<2;i++){
        // Guard and measure the actual oversampled limiter input, including
        // interpolation overshoot. Transparent below +10.88 dBFS.
        const double sign=samples[i]<0?-1:1,a=std::abs(samples[i]);
        if(a>3.5)samples[i]=sign*(3.5+.45*dsp::soft((a-3.5)/.45));
        peak_=std::max(peak_,std::abs(samples[i]));
        const double clipped=.9660508789898133*dsp::soft(samples[i]/.9660508789898133);samples[i]+=limiter*(clipped-samples[i]);
      }
      const double value=down_[c].tick(samples,2);blocked_[c]=dsp::flush(value-previous_[c]+pole_*blocked_[c]);previous_[c]=value;
    }
    return {blocked_[0],blocked_[1]};
  }
  double peak()const noexcept{return peak_;}
private:
  std::array<dsp::Interpolator,2> up_{};std::array<dsp::Decimator,2> down_{};std::array<double,2> previous_{},blocked_{};
  double rate_{48000},pole_{},volume_{},peak_{};bool ready_{};
};
}

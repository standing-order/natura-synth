#pragma once
#include "../dsp/Math.h"
#include "../generated/Modulation.h"
namespace natura::mod {
struct LfoSettings { double rate{1},fade{},phase{},depth{1};unsigned shape{},division{15},trigger{2};bool sync{},bipolar{true}; };
inline double frequency(const LfoSettings& s,double bpm,unsigned numerator,unsigned denominator) noexcept {
  if(!s.sync)return s.rate;
  const unsigned base=std::min(9u,s.division/3),variant=s.division%3;
  const double quarters=base<4?(8u>>base)*numerator*4.0/denominator:divisionQuarters[base];
  return bpm/(60*quarters*(variant==1?1.5:variant==2?2.0/3:1));
}
class Lfo {
public:
  void seed(std::uint32_t seed) noexcept {random_=seed?seed:1;from_=randomValue();to_=randomValue();next_=randomValue();phase_=0;}
  void reset() noexcept {phase_=0;}
  void advance(double increment) noexcept {
    increment_=increment;
    phase_+=increment;
    while(phase_>=1){phase_-=1;from_=to_;to_=next_;next_=randomValue();}
  }
  double value(const LfoSettings& s)const noexcept {
    const double shifted=phase_+s.phase,p=dsp::wrap(shifted),a=shifted>=1?to_:from_,b=shifted>=1?next_:to_;double v=0;
    switch(s.shape){
      case 0:v=dsp::sine(p);break;
      case 1:v=1-4*std::abs(p-0.5);break;
      case 2:v=2*p-1;break;
      case 3:v=1-2*p;break;
      case 4:v=p<0.5?1:-1;break;
      case 5:v=a;break;
      default:v=a+(b-a)*p*p*(3-2*p);break;
    }
    return (s.bipolar?v:(v+1)*0.5)*s.depth;
  }
  double phase()const noexcept{return phase_;}
  double increment()const noexcept{return increment_;}
private:
  double randomValue() noexcept {random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;return random_/2147483648.0-1;}
  std::uint32_t random_{1};double phase_{},from_{},to_{},next_{},increment_{};
};
}

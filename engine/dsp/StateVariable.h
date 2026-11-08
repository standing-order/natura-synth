#pragma once
#include "Math.h"
namespace natura::dsp {
class StateVariable {
public:
  void reset() noexcept { one_=two_=0; }
  double tick(double input,double cutoff,double resonance,double rate,double mode) noexcept {
    if(cutoff!=cutoff_ || resonance!=resonance_ || rate!=rate_){
      const double g=tangent(pi*std::clamp(cutoff,5.0,rate*0.2)/rate);
      k_=2-1.9*std::clamp(resonance*0.1,0.0,1.0);
      a_=1/(1+g*(g+k_));b_=g*a_;c_=g*b_;
      cutoff_=cutoff;resonance_=resonance;rate_=rate;
    }
    const double difference=input-two_;
    const double band=a_*one_+b_*difference;
    const double low=two_+b_*one_+c_*difference;
    one_=flush(2*band-one_);two_=flush(2*low-two_);
    const double high=input-k_*band-low,notch=high+low;
    const double values[]{low,band,high,notch};
    const auto index=static_cast<unsigned>(std::clamp(mode,0.0,3.0));
    return flush(index==3?notch:values[index]+(values[index+1]-values[index])*(mode-index));
  }
private:
  double one_{},two_{},cutoff_{-1},resonance_{-1},rate_{},a_{},b_{},c_{},k_{};
};
}

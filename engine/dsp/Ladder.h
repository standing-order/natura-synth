#pragma once
#include "Math.h"
#include <array>
namespace natura::dsp {
class Ladder {
public:
  void reset() noexcept { state_.fill(0); last_ = 0; seed_ = true; }
  NATURA_INLINE double tick(double input, double cutoff, double emphasis, double bassComp, double rate, double mode = 0) noexcept {
    if(cutoff!=cutoff_ || rate!=rate_){
      const double g=tangent(pi*std::clamp(cutoff,5.0,rate*0.2)/rate);
      G_=g/(1+g);cutoff_=cutoff;rate_=rate;
    }
    const double G=G_, k=emphasis*(4.0/8.5);
    std::array<double,4> memory{}, poles{};
    for (unsigned i = 0; i < 4; i++) memory[i] = state_[i]*(1-G);
    double y = last_;
    // Solve y = cascade(input - k*y) implicitly. The Jacobian follows
    // the chain through all four nonlinear pole inputs and feedback.
    bool converged=false;
    for (int iteration = 0; iteration < 3; iteration++) {
      double x = input-k*y;
      double derivative = -k;
      for (unsigned i = 0; i < 4; i++) {
        const auto nonlinear=softWithDerivative(x);
        derivative *= G*nonlinear.derivative;
        x = G*nonlinear.value+memory[i];poles[i]=x;
      }
      const double residual=y-x;
      if(std::abs(residual)<1e-10){converged=true;break;}
      y -= residual/(1-derivative);
    }
    if(!converged){
      double x=input-k*y;
      for(unsigned i=0;i<4;i++){x=G*soft(x)+memory[i];poles[i]=x;}
    }
    for (unsigned i = 0; i < 4; i++) {
      state_[i] = flush(2*poles[i]-state_[i]);
    }
    if (seed_ && emphasis > 8.5) { state_[0] += 1e-5; seed_ = false; }
    last_ = flush(poles[3]);
    double result = poles[3];
    if(mode>0 && mode<1)result=poles[3]+(poles[1]-poles[3])*mode;
    if(mode==1)result=poles[1];
    if(mode>=1 && mode<=2){
      const double band=4*(poles[1]-2*poles[2]+poles[3]);
      result=mode==2?band:poles[1]+(band-poles[1])*(mode-1);
    }
    if(mode>2){
      const double band=4*(poles[1]-2*poles[2]+poles[3]);
      const double high=soft(input-k*y)-4*poles[0]+6*poles[1]-4*poles[2]+poles[3];
      result=mode==3?high:band+(high-band)*(mode-2);
    }
    // At DC the linear ladder's gain is 1/(1+k).
    const double compensation=std::clamp(bassComp,0.0,1.0);
    return flush(result*(1+k*compensation*(2-compensation)));
  }
private:
  std::array<double,4> state_{};
  double last_{};
  double cutoff_{-1},rate_{},G_{};
  bool seed_{true};
};
}

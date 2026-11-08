#pragma once
#include "../dsp/Envelope.h"
namespace natura::mod {
class ModEnvelope {
public:
  void prepare(double rate) noexcept {env_.prepare(rate);gate_=false;}
  void configure(double a,double d,double s,double r,unsigned curve,bool loop)noexcept {env_.configure(a,d,s,r,curve);loop_=loop;}
  void noteOn(bool retrigger)noexcept {gate_=true;env_.noteOn(retrigger);}
  void noteOff()noexcept {gate_=false;env_.noteOff();}
  void panic()noexcept {gate_=false;env_.panic();}
  double tick()noexcept {
    const double value=env_.tick();
    if(loop_&&gate_){if(env_.stage()==dsp::Envelope::Stage::Sustain)env_.noteOff();else if(env_.stage()==dsp::Envelope::Stage::Idle)env_.noteOn(true);}
    return value;
  }
  double value()const noexcept{return env_.value();}
private:
  dsp::Envelope env_{};bool gate_{},loop_{};
};
}

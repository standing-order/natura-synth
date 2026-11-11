#pragma once
#include "Matrix.h"
#include "Lfo.h"
#include "ModEnvelope.h"
namespace natura::mod {
using ParameterValues=std::array<double,parameters.size()>;
inline LfoSettings settings(const ParameterValues& p,unsigned lfo)noexcept {
  const unsigned i=index(lfo?Param::lfo2_rate:Param::lfo1_rate);
  return {p[i],p[i+4],p[i+5],p[i+8],static_cast<unsigned>(std::round(p[i+1])),static_cast<unsigned>(std::round(p[i+3])),static_cast<unsigned>(std::round(p[i+7])),p[i+2]>0.5,p[i+6]>0.5};
}
inline double lfoFrequency(const LfoSettings& s,const ParameterValues& p)noexcept {return frequency(s,p[index(Param::clock_tempo)],static_cast<unsigned>(std::round(p[index(Param::clock_numerator)])),2u<<static_cast<unsigned>(std::round(p[index(Param::clock_denominator)])));}
class VoiceMod {
public:
  Sources sources{};ParameterValues effective{};
  void prepare(double rate,unsigned voice)noexcept {rate_=rate;env_.prepare(rate);seed(1,voice);base_.fill(-1e20);lastOutput_.fill(-1e20);control_=0;age_=0;initialized_=false;invalidate();}
  void invalidate()noexcept {baseEpoch_=0;}
  void seed(std::uint32_t seed,unsigned voice)noexcept {for(unsigned i=0;i<2;i++)lfo_[i].seed(seed^(0x9e3779b9u*(voice*2+i+1)));}
  void configure(const ParameterValues& p)noexcept {env_.configure(p[index(Param::modenv_attack)],p[index(Param::modenv_decay)],p[index(Param::modenv_sustain)],p[index(Param::modenv_release)],static_cast<unsigned>(std::round(p[index(Param::modenv_curve)])),p[index(Param::modenv_loop)]>0.5);}
  void noteOn(const ParameterValues& p,bool retrigger)noexcept {configure(p);env_.noteOn(retrigger);age_=0;for(unsigned i=0;i<2;i++){lfoSettings_[i]=settings(p,i);if(lfoSettings_[i].trigger==1)lfo_[i].reset();}}
  void noteOff()noexcept {env_.noteOff();}
  void panic()noexcept {env_.panic();}
  void idle(const ParameterValues& p,const std::array<Lfo,2>& global)noexcept {
    if((control_++&15)==0)configure(p);
    env_.tick();++age_;initialized_=false;
    for(unsigned i=0;i<2;i++)lfo_[i].advance(global[i].increment());
  }
  // Epoch zero keeps the direct caller API uncached. Engine-owned values carry
  // a revision that changes on every smoothing sample and patch replacement.
  void frame(const ParameterValues& p,const Plan& plan,const std::array<Lfo,2>& global,std::uint64_t epoch=0)noexcept {
    if((control_&15)==0)configure(initialized_?effective:p);
    if(!initialized_)for(unsigned i=0;i<2;i++)lfoSettings_[i]=settings(p,i);
    if(!epoch||baseEpoch_!=epoch||!initialized_){effective=p;baseEpoch_=epoch;}initialized_=true;
    sources[static_cast<unsigned>(Source::ModEnv)]=env_.tick();
    for(unsigned i=0;i<2;i++){
      const auto s=lfoSettings_[i];const unsigned source=static_cast<unsigned>(Source::Lfo1)+i;
      if(plan.sourceMask&(1u<<source)){
        const double fade=s.fade>0?std::min(1.0,age_/(rate_*s.fade)):1;
        sources[source]=(s.trigger==2?global[i]:lfo_[i]).value(s)*fade;
      }
      lfo_[i].advance(lfoFrequency(s,p)/rate_);
    }
    ++age_;
    for(unsigned i=0;i<4;i++)sources[static_cast<unsigned>(Source::Macro1)+i]=p[index(Param::macro1_value)+i];
    sources[static_cast<unsigned>(Source::Constant)]=1;
    if((control_++&15)==0){
      target_.fill(0);
      for(unsigned i=0;i<slots;i++){const auto& r=plan.routes[i];if(!r.source||r.destination>=parameters.size()||((audioSource(r.source)||audioSource(r.via))&&audioDestination(r.destination)))continue;
        target_[r.destination]+=contribution(r,sources,plan.blending&&r.destination!=index(Param::selection_evolve)?plan.amountsA[i]*(1-plan.blendT):p[index(Param::matrix1_amount)+i])*parameters[r.destination].modSpan;
      }
      for(unsigned m=0;m<macroCount;m++)for(const auto& t:plan.macros[m])if(t.destination<parameters.size())target_[t.destination]+=(t.low+(t.high-t.low)*sources[static_cast<unsigned>(Source::Macro1)+m]-t.anchor)*(plan.blending&&t.destination!=index(Param::selection_evolve)?1-plan.blendT:1);
      if(plan.blending){for(unsigned i=0;i<slots;i++){const auto& r=plan.alternateRoutes[i];if(!r.source||r.destination>=parameters.size()||r.destination==index(Param::selection_evolve)||((audioSource(r.source)||audioSource(r.via))&&audioDestination(r.destination)))continue;target_[r.destination]+=contribution(r,sources,plan.amountsB[i]*plan.blendT)*parameters[r.destination].modSpan;}for(unsigned m=0;m<macroCount;m++)for(const auto& t:plan.alternateMacros[m])if(t.destination<parameters.size()&&t.destination!=index(Param::selection_evolve))target_[t.destination]+=(t.low+(t.high-t.low)*sources[static_cast<unsigned>(Source::Macro1)+m]-t.anchor)*plan.blendT;}
      for(unsigned j=0;j<plan.destinationCount;j++){const auto d=plan.destinations[j];step_[d]=(target_[d]-offset_[d])/16;}
    }
    for(unsigned j=0;j<plan.destinationCount;j++){const auto d=plan.destinations[j];offset_[d]+=step_[d];if(base_[d]!=p[d]){base_[d]=p[d];normalized_[d]=normalized(d,p[d]);}const double value=normalized_[d]+offset_[d];if(!epoch||lastOutput_[d]!=value){lastOutput_[d]=value;physicalOutput_[d]=physical(d,value);}effective[d]=physicalOutput_[d];}
    for(unsigned i=0;i<2;i++)lfoSettings_[i]=settings(effective,i);
  }
  void audio(const ParameterValues& p,const Plan& plan,double oscillator,double noise)noexcept {
    sources[static_cast<unsigned>(Source::Osc3)]=oscillator;sources[static_cast<unsigned>(Source::Noise)]=noise;
    // Restore only the audio-rate destinations before summing all matching slots.
    for(unsigned j=0;j<plan.destinationCount;j++){const auto d=plan.destinations[j];if(audioDestination(d))audioOffset_[d]=0;}
    for(unsigned i=0;i<slots;i++){const auto& r=plan.routes[i];if(!r.source||r.destination>=parameters.size()||!audioDestination(r.destination)||!(audioSource(r.source)||audioSource(r.via)))continue;audioOffset_[r.destination]+=contribution(r,sources,plan.blending?plan.amountsA[i]*(1-plan.blendT):p[index(Param::matrix1_amount)+i])*parameters[r.destination].modSpan;}
    if(plan.blending)for(unsigned i=0;i<slots;i++){const auto& r=plan.alternateRoutes[i];if(!r.source||r.destination>=parameters.size()||!audioDestination(r.destination)||!(audioSource(r.source)||audioSource(r.via)))continue;audioOffset_[r.destination]+=contribution(r,sources,plan.amountsB[i]*plan.blendT)*parameters[r.destination].modSpan;}
    for(unsigned j=0;j<plan.destinationCount;j++){const auto d=plan.destinations[j];if(audioDestination(d))effective[d]=physical(d,normalized_[d]+offset_[d]+audioOffset_[d]);}
  }
private:
  ModEnvelope env_{};std::array<Lfo,2> lfo_{};std::array<LfoSettings,2> lfoSettings_{};double rate_{48000};std::uint64_t age_{};unsigned control_{};bool initialized_{};
  std::uint64_t baseEpoch_{};
  ParameterValues base_{},normalized_{},offset_{},target_{},step_{},audioOffset_{},lastOutput_{},physicalOutput_{};
};
}

#pragma once
#include "../Engine.h"
#include "../generated/Selection.h"
#include "Loudness.h"
namespace natura::selection {
class SoundFitness {
public:
  bool begin(Engine& engine,const Session& source,unsigned rate,bool demo=false){
    if(requiresExternal(source.values,source.morph))return false;
    lufs_=rate==48000;if(lufs_)loudness_.reset();
    if(!engine.prepare(rate,4)||!engine.restoreSession(source))return false;
    engine.setParameter(index(Param::seq_enabled),demo?1:0);engine.setParameter(index(Param::clock_source),0);engine.setParameter(index(Param::clock_send),0);engine.setParameter(index(Param::clock_metronome),0);engine.setParameter(index(Param::clock_countin),0);engine.setPower(true);
    if(demo){if(!engine.transport(Engine::Transport::Restart))return false;}else if(!engine.noteOn(48,100))return false;
    total_=demo?static_cast<unsigned>(std::llround(4.*rate*60/source.values[index(Param::clock_tempo)])):static_cast<unsigned>(rate*soundSeconds);rendered_=0;peak_=pre_=sum_=dcL_=dcR_=0;finite_=true;return true;
  }
  unsigned render(Engine& engine){if(rendered_==total_)return 0;const auto count=std::min<unsigned>(Engine::maxBlock,total_-rendered_);if(!engine.render(count))return 0;pre_=std::max(pre_,engine.preLimiterPeak());for(unsigned i=0;i<count;i++){const double l=engine.left()[i],r=engine.right()[i];finite_&=std::isfinite(l)&&std::isfinite(r);peak_=std::max({peak_,std::abs(l),std::abs(r)});sum_+=l*l+r*r;dcL_+=l;dcR_+=r;if(lufs_)loudness_.sample(l,r);}rendered_+=count;return count;}
  double value(unsigned kind)const {if(kind==0)return peak_;if(kind==1)return rendered_?std::sqrt(sum_/(rendered_*2.)):0;if(kind==2)return pre_;if(kind==3)return rendered_?std::max(std::abs(dcL_),std::abs(dcR_))/rendered_:0;if(kind==4)return rendered_;if(kind==5)return finite_&&rendered_==total_&&peak_>=std::pow(10.,silenceDb/20)&&pre_<=std::pow(10.,peakMaximumDb/20)&&value(3)<=maximumDc;if(kind==7)return lufs_?loudness_.integrated():-200;return total_;}
  bool match(Session& source,double referenceRms)const {if(!std::isfinite(referenceRms)||referenceRms<=0||value(1)<=0)return false;const auto i=index(Param::selection_gain);const double gain=source.values[i]*referenceRms/value(1);if(gain<parameters[i].minimum||gain>parameters[i].maximum)return false;source.values[i]=static_cast<float>(gain);return true;}
  bool matched(double referenceRms)const{return referenceRms>0&&std::abs(value(1)/referenceRms-1)<=rmsTolerancePercent*.01;}
private:unsigned total_{},rendered_{};double peak_{},pre_{},sum_{},dcL_{},dcR_{};bool finite_{},lufs_{};Loudness48 loudness_{};
};
}

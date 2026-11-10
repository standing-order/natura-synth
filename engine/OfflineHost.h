#pragma once
#include "SessionCodec.h"
#include "selection/PatternGenome.h"
#include "io/Export.h"
#include "io/Wav.h"
#include "seq/MidiSong.h"
namespace natura {
// Offline operations and host handoff storage. No methods here are called by
// the audio process loop; the live host only snapshots or applies an edit.
class OfflineHost {
public:
  std::array<double,SessionCodec::capacity> data{};Session staging{},base{};
  std::array<seq::Pattern,8> parents{};io::Export exporter{};seq::MidiSong midi{};
  std::array<std::uint8_t,Engine::maxBlock*6> wav{};
  unsigned snapshot(Engine& engine)noexcept{engine.captureSession(staging);return SessionCodec::write(staging,data.data(),data.size());}
  bool read(unsigned size)noexcept{return size<=data.size()&&SessionCodec::read(staging,data.data(),size);}
  bool applyPattern(Engine& engine,unsigned pattern)noexcept {
    if(pattern>=seq::patternCount)return false;
    engine.beginEdit();engine.sequencer().patterns[pattern]=staging.patterns[staging.pattern];engine.sequenceCommand(2,pattern,static_cast<unsigned>(seq::PatternField::gain),0,engine.sequencer().patterns[pattern].get(seq::PatternField::gain),0,0);engine.endEdit();return true;
  }
  bool candidate(unsigned kind,unsigned a,unsigned b,double amount,unsigned locks,unsigned seed)noexcept {
    if(kind>2||a>=seq::patternCount||(kind!=2&&b>=seq::patternCount)||amount<seq::mutationAmountMinimum||amount>seq::mutationAmountMaximum||locks>=32)return false;
    staging=base;std::uint32_t random=seed?seed:1;
    auto left=base.patterns[a],right=base.patterns[b];
    if(kind==2){std::array<unsigned,8> kept{};unsigned count=0;for(unsigned i=0;i<8;i++)if(b&(1u<<i))kept[count++]=i;if(!count)return false;left=parents[kept[seq::random(random)%count]];right=parents[kept[seq::random(random)%count]];}
    staging.patterns[staging.pattern]=kind==0?selection::mutatePattern(left,amount,locks,random):selection::mutatePattern(selection::breedPattern(left,right,locks,random),amount*.1,locks,random);return true;
  }
  bool fitnessBegin(Engine& engine,unsigned rate)noexcept {
    if(!engine.prepare(rate,8)||!engine.restoreSession(staging))return false;
    engine.setParameter(index(Param::quality_mode),2);engine.setParameter(index(Param::clock_send),0);engine.setParameter(index(Param::clock_source),0);engine.setParameter(index(Param::clock_metronome),0);engine.setParameter(index(Param::clock_countin),0);engine.setParameter(index(Param::seq_enabled),1);engine.setPower(true);engine.transport(Engine::Transport::Restart);
    fitnessFrames_=static_cast<unsigned>(std::llround(2*engine.transportClock().bar(static_cast<unsigned>(engine.baseTarget(index(Param::clock_numerator))),2u<<static_cast<unsigned>(engine.baseTarget(index(Param::clock_denominator))))*rate*60/engine.baseTarget(index(Param::clock_tempo))));
    rendered_=0;peak_=pre_=sum_=dcLeft_=dcRight_=0;finite_=true;return true;
  }
  unsigned fitnessRender(Engine& engine)noexcept {
    if(rendered_>=fitnessFrames_)return 0;
    const unsigned count=std::min<unsigned>(Engine::maxBlock,fitnessFrames_-rendered_);if(!engine.render(count))return 0;
    pre_=std::max(pre_,engine.preLimiterPeak());
    for(unsigned i=0;i<count;i++){const double l=engine.left()[i],r=engine.right()[i];finite_&=std::isfinite(l)&&std::isfinite(r);peak_=std::max({peak_,std::abs(l),std::abs(r)});sum_+=l*l+r*r;dcLeft_+=l;dcRight_+=r;}
    rendered_+=count;return count;
  }
  double fitness(unsigned kind)const noexcept {
    if(kind==0)return peak_;if(kind==1)return rendered_?std::sqrt(sum_/(rendered_*2.)):0;if(kind==2)return pre_;if(kind==3)return rendered_?std::max(std::abs(dcLeft_),std::abs(dcRight_))/rendered_:0;
    if(kind==4)return rendered_;if(kind==5)return finite_&&rendered_==fitnessFrames_&&peak_>=.001&&pre_<=.8912509381337456&&fitness(3)<=.01;return fitnessFrames_;
  }
  bool match(double parentRms)noexcept {const double rms=fitness(1);if(!std::isfinite(parentRms)||rms<=0)return false;auto& p=staging.patterns[staging.pattern];const double gain=p.get(seq::PatternField::gain)*parentRms/rms;return p.set(static_cast<unsigned>(seq::PatternField::gain),gain);}
  bool matched(double parentRms)const noexcept {return std::isfinite(parentRms)&&parentRms>0&&std::abs(fitness(1)/parentRms-1)<=seq::fitnessRmsTolerancePercent*.01;}
private:
  unsigned fitnessFrames_{},rendered_{};double peak_{},pre_{},sum_{},dcLeft_{},dcRight_{};bool finite_{true};
};
}

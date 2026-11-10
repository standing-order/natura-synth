#pragma once
#include "generated/Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace natura::seq {
// Integer numerator: one quarter is 600 * sampleRate units, each frame adds
// tempo in tenths of BPM. A nearest-sample comparison never accumulates error.
class Clock {
public:
  void prepare(double rate)noexcept {rate_=rate;denominator_=static_cast<std::uint64_t>(std::llround(rate*600));reset();running_=false;tempo(120);lastPulse_=~std::uint64_t{};lastStamp_=-1;pulseCount_=intervalCount_=intervalAt_=0;intervals_.fill(0);filtered_=120;}
  void tempo(double bpm)noexcept {const auto& p=definition(Param::clock_tempo);if(std::isfinite(bpm))increment_=static_cast<unsigned>(std::llround(std::clamp(bpm,static_cast<double>(p.minimum),static_cast<double>(p.maximum))*10));}
  double tempo()const noexcept {return increment_*.1;}
  void play(bool restart=false)noexcept {if(restart)reset();if(!running_)phaseStamp_=-1;running_=true;}
  void stop()noexcept {running_=false;}
  void reset()noexcept {position_=0;pulseCount_=0;phaseStamp_=-1;}
  void seek(unsigned spp)noexcept {position_=static_cast<std::uint64_t>(spp)*denominator_/4;pulseCount_=spp*6;phaseStamp_=-1;}
  bool running()const noexcept{return running_;}
  double beat()const noexcept{return static_cast<double>(position_)/denominator_;}
  bool reached(double beat)const noexcept{return static_cast<double>(position_)+increment_*.5>beat*static_cast<double>(denominator_);}
  void tick()noexcept {if(running_)position_+=increment_;}
  void advance(unsigned frames)noexcept {if(running_)position_+=static_cast<std::uint64_t>(increment_)*frames;}
  unsigned framesUntil(double beat)const noexcept {if(reached(beat))return 0;return static_cast<unsigned>(std::max(0.,std::ceil((beat*denominator_-position_)/increment_-.5)));}
  void pulse(std::uint64_t frame,double timestampFrame=-1)noexcept {
    const double stamp=timestampFrame>=0?timestampFrame:static_cast<double>(frame);
    if(lastStamp_>=0&&stamp>lastStamp_){const double interval=stamp-lastStamp_;
      // A 24-pulse moving window cancels periodic timestamp jitter. Reject a
      // missing pulse rather than interpreting it as a sudden tempo halving.
      if(!intervalCount_||interval<rate_*60/(filtered_*24)*1.8){const bool first=intervalCount_==0;intervals_[intervalAt_++%intervals_.size()]=interval;intervalCount_=std::min<unsigned>(intervalCount_+1,intervals_.size());double sum=0;for(unsigned i=0;i<intervalCount_;i++)sum+=intervals_[i];const double measured=rate_*60*intervalCount_/(sum*24);filtered_=first?measured:filtered_+.25*(measured-filtered_);tempo(filtered_);}
    }
    lastPulse_=frame;lastStamp_=stamp;
    if(running_){double desired=static_cast<double>(pulseCount_++)/24;
      if(timestampFrame>=0){
        if(phaseStamp_<0){phaseStamp_=stamp;phaseFrame_=frame;}
        // Device timestamps measure phase too. Compensate variable callback
        // delivery relative to the first pulse instead of chasing that jitter.
        desired+=(static_cast<double>(frame)-phaseFrame_-(stamp-phaseStamp_))*filtered_/(rate_*60);
      }
      // Phase correction changes speed, never moves backwards or retriggers.
      const double correction=std::clamp((desired-beat())*2,-.1,.1);tempo(filtered_*(1+correction));}
  }
  double lockedTempo()const noexcept{return filtered_;}
  std::uint64_t lastPulse()const noexcept{return lastPulse_;}
  double bar(unsigned numerator,unsigned denominator)const noexcept{return numerator*4.0/denominator;}
private:
  std::uint64_t position_{},denominator_{28800000},lastPulse_{~std::uint64_t{}},pulseCount_{};
  unsigned increment_{1200},intervalCount_{},intervalAt_{};double rate_{48000},filtered_{120},lastStamp_{-1},phaseStamp_{-1},phaseFrame_{};bool running_{};std::array<double,24> intervals_{};
};
inline double swingBeat(double beat,double amount,bool eighth=false,double bar=0)noexcept {
  const double grid=eighth?.5:.25,pair=grid*2,barStart=bar>0?std::floor((beat+1e-10)/bar)*bar:0;
  const double start=barStart+std::floor((beat-barStart+1e-10)/pair)*pair,local=beat-start;
  // A lone final subdivision in an odd meter stays straight. Downbeats and
  // the duration of every complete pair remain fixed.
  if(bar>0&&barStart+bar-start<pair-1e-9)return beat;
  const double first=pair*amount*.01;
  return start+(local<=grid?local*first/grid:first+(local-grid)*(pair-first)/grid);
}
}

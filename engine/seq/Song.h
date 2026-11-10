#pragma once
#include "Sequencer.h"
namespace natura::seq {
struct SongEntry {unsigned pattern{},repeats{1};int transpose{};bool operator==(const SongEntry&)const=default;};
struct Song {
  std::array<SongEntry,songEntries> entries{};unsigned count{};bool loop{};
  bool operator==(const Song&)const=default;
  bool set(unsigned at,unsigned pattern,unsigned repeats,int transpose)noexcept {
    if(at>=songEntries||at>count||pattern>=patternCount||repeats<songRepeatMinimum||repeats>songRepeatMaximum||transpose<songTransposeMinimum||transpose>songTransposeMaximum)return false;
    entries[at]={pattern,repeats,transpose};count=std::max(count,at+1);return true;
  }
  bool remove(unsigned at)noexcept {if(at>=count)return false;for(unsigned i=at+1;i<count;i++)entries[i-1]=entries[i];entries[--count]={};return true;}
  double beats(const std::array<Pattern,patternCount>& patterns)const noexcept {double total=0;for(unsigned i=0;i<count;i++){const auto& p=patterns[entries[i].pattern];total+=p.cycle()*p.division()*entries[i].repeats;}return total;}
};
class SongPlayer {
public:
  void stop()noexcept{running_=false;}
  bool running()const noexcept{return running_;}unsigned position()const noexcept{return position_;}double boundary()const noexcept{return boundary_;}
  template<class Sink>bool start(const Song& song,Sequencer& seq,double beat,Sink&& sink)noexcept {if(!song.count)return false;position_=0;running_=true;enter(song,seq,beat,sink);return true;}
  template<class Sink>void resume(const Song& song,Sequencer& seq,const Clock& clock,Sink&& sink)noexcept {if(position_>=song.count||clock.reached(boundary_)){start(song,seq,clock.beat(),sink);return;}const auto& e=song.entries[position_];running_=true;seq.songTranspose(e.transpose);seq.limitVisits(static_cast<std::uint64_t>(seq.patterns[e.pattern].cycle())*e.repeats);}
  template<class Sink>bool tick(const Song& song,Sequencer& seq,const Clock& clock,Sink&& sink)noexcept {
    if(!running_||!clock.running()||!clock.reached(boundary_))return false;
    const double beat=boundary_;
    if(++position_>=song.count){if(!song.loop){seq.release(sink);running_=false;seq.songTranspose(0);return true;}position_=0;}
    enter(song,seq,beat,sink);return false;
  }
private:
  template<class Sink>void enter(const Song& song,Sequencer& seq,double beat,Sink&& sink)noexcept {
    const auto& e=song.entries[position_];seq.changeAt(e.pattern,beat,sink);seq.songTranspose(e.transpose);
    const auto& p=seq.patterns[e.pattern];seq.limitVisits(static_cast<std::uint64_t>(p.cycle())*e.repeats);boundary_=beat+p.cycle()*p.division()*e.repeats;
  }
  unsigned position_{};double boundary_{};bool running_{};
};
}

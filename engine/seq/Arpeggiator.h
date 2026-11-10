#pragma once
#include "Sequencer.h"
namespace natura::seq {
class Arpeggiator {
public:
  void prepare()noexcept {held_={};pedalHeld_={};pedal_.fill(false);orders_.fill(0);velocities_.fill(100);notes_.fill(0);active_.fill(false);count_=0;serial_=ordinal_=0;next_=0;off_=0;seed_=1;chordCount_=0;lastDivision_=-1;dirty_=true;memory_=lastLatch_=false;octaves_=mode_=0;}
  void seed(std::uint32_t value)noexcept {seed_=value?value:1;}
  bool capture()noexcept {chordCount_=0;unsigned root=0;for(unsigned n=0;n<128&&chordCount_<chordNotes;n++)if(orders_[n]){if(!chordCount_)root=n;chord_[chordCount_++]=static_cast<int>(n)-static_cast<int>(root);}dirty_=true;return chordCount_>0;}
  unsigned chordCount()const noexcept{return chordCount_;}int chord(unsigned i)const noexcept{return i<chordCount_?chord_[i]:0;}
  void restoreChord(const std::array<int,chordNotes>& chord,unsigned count)noexcept {chord_=chord;chordCount_=std::min(count,chordNotes);dirty_=true;}
  bool hasNotes()const noexcept {for(auto order:orders_)if(order)return true;return false;}
  void note(unsigned n,unsigned velocity,unsigned channel,bool latch,bool accent=false,bool slide=false)noexcept {
    if(n>=128||channel>=held_.size())return;
    bool any=false;for(const auto& ch:held_)for(bool down:ch)any|=down;
    for(const auto& ch:pedalHeld_)for(bool down:ch)any|=down;
    if(velocity&&!any){ordinal_=0;if(latch)orders_.fill(0);}
    held_[channel][n]=velocity>0;pedalHeld_[channel][n]=!velocity&&pedal_[channel];
    if(velocity){orders_[n]=++serial_;velocities_[n]=velocity;noteAccent_[n]=accent;noteSlide_[n]=slide;}
    else {bool down=false;for(unsigned c=0;c<held_.size();c++)down|=held_[c][n]||pedalHeld_[c][n];if(!down&&!latch)orders_[n]=0;}
    dirty_=true;
  }
  template<class Sink>void release(Sink&& sink)noexcept {for(unsigned n=0;n<active_.size();n++)if(active_[n]){sink(Event{Kind::Off,n});active_[n]=false;}off_=std::numeric_limits<double>::infinity();}
  void sustain(unsigned channel,bool down,bool latch)noexcept {if(channel>=held_.size())return;pedal_[channel]=down;if(!down)for(unsigned n=0;n<128;n++)if(pedalHeld_[channel][n]){pedalHeld_[channel][n]=false;bool held=false;for(unsigned c=0;c<held_.size();c++)held|=held_[c][n]||pedalHeld_[c][n];if(!held&&!latch)orders_[n]=0;}dirty_=true;}
  void clearChannel(unsigned channel)noexcept {if(channel>=held_.size())return;for(unsigned n=0;n<128;n++)if(held_[channel][n]||pedalHeld_[channel][n]){held_[channel][n]=pedalHeld_[channel][n]=false;bool down=false;for(unsigned c=0;c<held_.size();c++)down|=held_[c][n]||pedalHeld_[c][n];if(!down)orders_[n]=0;}dirty_=true;}
  void clear()noexcept {held_={};pedalHeld_={};pedal_.fill(false);orders_.fill(0);count_=0;dirty_=true;}
  void reset(double beat=0)noexcept {next_=minimumStart_=beat;ordinal_=0;lastDivision_=-1;}
  template<class Sink>void tick(const Clock& clock,const std::array<double,parameters.size()>& p,Sink&& sink)noexcept {
    if(!clock.running())return;
    const auto get=[&](Param id){return p[index(id)];};
    const unsigned octaves=static_cast<unsigned>(get(Param::arp_octaves)),mode=static_cast<unsigned>(get(Param::arp_mode));
    const bool memory=get(Param::arp_chordmemory)>.5,latch=get(Param::arp_latch)>.5;
    if(lastLatch_&&!latch){for(unsigned n=0;n<128;n++){bool down=false;for(unsigned c=0;c<held_.size();c++)down|=held_[c][n]||pedalHeld_[c][n];if(!down)orders_[n]=0;}dirty_=true;}lastLatch_=latch;
    if(dirty_||octaves!=octaves_||memory!=memory_||mode!=mode_){build(octaves,memory,mode);dirty_=false;octaves_=octaves;memory_=memory;mode_=mode;}
    if(clock.reached(off_))release(sink);
    const double division=divisions[static_cast<unsigned>(get(Param::arp_division))];
    if(division!=lastDivision_){nextStep_=static_cast<std::uint64_t>(std::ceil((std::max(clock.beat(),minimumStart_)-1e-10)/division));next_=nextStep_*division;lastDivision_=division;ordinal_=0;}
    const double amount=get(Param::arp_globalswing)>.5?get(Param::clock_swing):get(Param::arp_swing);const bool eighth=get(Param::clock_swingdivision)>.5;
    const double bar=clock.bar(static_cast<unsigned>(get(Param::clock_numerator)),2u<<static_cast<unsigned>(get(Param::clock_denominator)));
    const double start=swingBeat(next_,amount,eighth,bar);
    if(!clock.reached(start))return;
    if(count_){release(sink);const unsigned period=count_>1?count_*2-2:1;const unsigned at=static_cast<unsigned>(ordinal_%period);
      const unsigned selected=mode==1?count_-1-static_cast<unsigned>(ordinal_%count_):mode==2?(at<count_?at:period-at):mode==4?random(seed_)%count_:static_cast<unsigned>(ordinal_%count_);
      const unsigned count=mode==5?count_:1;for(unsigned i=0;i<count;i++){const unsigned n=notes_[mode==5?i:selected];sink(Event{Kind::On,n,outputVelocities_[n],0,outputSlide_[n],outputAccent_[n]});active_[n]=true;}
      off_=start+(swingBeat(next_+division,amount,eighth,bar)-start)*get(Param::arp_gate)*.01;
      if(get(Param::arp_gate)==0)release(sink);
    }
    ++ordinal_;next_=++nextStep_*division;
  }
private:
  void build(unsigned octaves,bool memory,unsigned mode)noexcept {
    std::array<unsigned,128> ordered{};unsigned used=0;for(unsigned n=0;n<128;n++)if(orders_[n])ordered[used++]=n;
    if(mode==3)for(unsigned i=1;i<used;i++){unsigned at=i;const auto n=ordered[i];while(at&&orders_[ordered[at-1]]>orders_[n]){ordered[at]=ordered[at-1];--at;}ordered[at]=n;}
    count_=0;std::array<bool,128> seen{};for(unsigned o=0;o<octaves;o++)for(unsigned i=0;i<used;i++)for(unsigned c=0;c<(memory&&chordCount_?chordCount_:1);c++){
      const int n=static_cast<int>(ordered[i]+o*12)+(memory&&chordCount_?chord_[c]:0);if(n>=0&&n<128&&!seen[n]){notes_[count_++]=static_cast<unsigned>(n);outputVelocities_[n]=velocities_[ordered[i]];outputAccent_[n]=noteAccent_[ordered[i]];outputSlide_[n]=noteSlide_[ordered[i]];seen[n]=true;}
    }
    if(mode!=3)std::sort(notes_.begin(),notes_.begin()+count_);
  }
  std::array<std::array<bool,128>,20> held_{},pedalHeld_{};std::array<bool,20> pedal_{};std::array<std::uint64_t,128> orders_{};std::array<unsigned,128> velocities_{},notes_{},outputVelocities_{};std::array<bool,128> active_{},noteAccent_{},noteSlide_{},outputAccent_{},outputSlide_{};std::array<int,chordNotes> chord_{};
  unsigned count_{},chordCount_{},octaves_{},mode_{};std::uint64_t serial_{},ordinal_{},nextStep_{};std::uint32_t seed_{1};double minimumStart_{},next_{},off_{},lastDivision_{-1};bool dirty_{true},memory_{},lastLatch_{};
};
}

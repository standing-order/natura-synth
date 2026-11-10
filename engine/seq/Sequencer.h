#pragma once
#include "Clock.h"
#include "Pattern.h"
#include <limits>
namespace natura::seq {
enum class Kind {Off,Lock,Lane,On,Step,Pattern};
struct Event {Kind kind{};unsigned a{},b{};double value{};bool slide{},accent{},legato{};};
class Sequencer {
  struct Queued {double beat{};Event event{};unsigned token{};};
public:
  std::array<Pattern,patternCount> patterns{};
  void prepare()noexcept {for(auto& p:patterns){for(unsigned i=0;i<p.values.size();i++)p.values[i]=patternFields[i].initial;p.lockParameters.fill(~0u);for(auto& step:p.steps)step=Step{};}selected_=0;seed_=1;reset(0);revision_=0;transpose_=songTranspose_=0;fill_=false;}
  void limitVisits(std::uint64_t count)noexcept {visitLimit_=count;}
  double nextBeat()const noexcept {double next=switchBeat_;if(!visitLimit_||visit_<visitLimit_)next=std::min(next,origin_+visit_*patterns[selected_].division()-patterns[selected_].division()*.5);if(queueSize_)next=std::min(next,queue_[0].beat);return next;}
  void seed(std::uint32_t seed)noexcept {seed_=seed?seed:1;}
  unsigned selected()const noexcept{return selected_;}unsigned queued()const noexcept{return pending_;}unsigned step()const noexcept{return playhead_;}
  unsigned revision()const noexcept{return revision_;}unsigned errors()const noexcept{return errors_;}
  bool active(unsigned note)const noexcept{return note<active_.size()&&active_[note];}
  unsigned lanePosition(unsigned lane)const noexcept{return lane<laneCount?lanePositions_[lane]:0;}
  struct Location {unsigned step{};double beat{};};
  Location recordLocation(double beat)const noexcept {unsigned head=playhead_;if(!visit_){const auto& p=patterns[selected_];const auto direction=static_cast<unsigned>(p.get(PatternField::direction));auto randomState=seed_;head=direction==1?p.length()-1:direction==3?random(randomState)%p.length():0;}Location at{head,lastStepBeat_};for(unsigned i=0;i<queueSize_;i++)if(queue_[i].event.kind==Kind::Step&&std::abs(queue_[i].beat-beat)<std::abs(at.beat-beat))at={queue_[i].event.a,queue_[i].beat};return at;}
  void songTranspose(int value)noexcept{songTranspose_=value;}
  template<class Sink>void changeAt(unsigned pattern,double beat,Sink&& sink)noexcept {release(sink);selected_=pattern;reset(beat);++revision_;sink(Event{Kind::Pattern,pattern});}
  bool edit(unsigned pattern,unsigned step,unsigned field,double value)noexcept {if(pattern>=patternCount||step>=stepCount||!patterns[pattern].steps[step].set(field,value))return false;if(field==static_cast<unsigned>(StepField::note)){auto& p=patterns[pattern];auto& st=p.steps[step];st.set(field,snap(static_cast<int>(st.get(StepField::note)),static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root))));}++revision_;return true;}
  bool settings(unsigned pattern,unsigned field,double value)noexcept {if(pattern>=patternCount||!patterns[pattern].set(field,value))return false;++revision_;return true;}
  bool notes(unsigned p,unsigned s,unsigned slot,unsigned note)noexcept {if(p>=patternCount||s>=stepCount||slot>=polyphony||note>127)return false;auto& st=patterns[p].steps[s];note=snap(static_cast<int>(note),static_cast<unsigned>(patterns[p].get(PatternField::scale)),static_cast<unsigned>(patterns[p].get(PatternField::root)));st.notes[slot]=note;st.noteCount=std::max(st.noteCount,slot+1);if(!slot)st.values[static_cast<unsigned>(StepField::note)]=note;++revision_;return true;}
  bool noteCount(unsigned p,unsigned s,unsigned count)noexcept {if(p>=patternCount||s>=stepCount||count<1||count>polyphony)return false;patterns[p].steps[s].noteCount=count;++revision_;return true;}
  bool lock(unsigned p,unsigned s,unsigned slot,unsigned parameter,double value,bool enabled)noexcept {if(p>=patternCount||s>=stepCount||slot>=lockCount)return false;if(!enabled){patterns[p].steps[s].locked[slot]=false;++revision_;return true;}if(parameter>=parameters.size()||!parameters[parameter].automatable||!std::isfinite(value)||value<parameters[parameter].minimum||value>parameters[parameter].maximum)return false;auto& pattern=patterns[p];if(pattern.lockParameters[slot]!=parameter){pattern.lockParameters[slot]=parameter;for(auto& step:pattern.steps)step.locked[slot]=false;}pattern.steps[s].locks[slot]=value;pattern.steps[s].locked[slot]=enabled;++revision_;return true;}
  bool lane(unsigned p,unsigned s,unsigned lane,double value)noexcept {if(p>=patternCount||s>=stepCount||lane>=laneCount||!std::isfinite(value)||value<laneMinimum||value>laneMaximum)return false;patterns[p].steps[s].lanes[lane]=value;++revision_;return true;}
  void transpose(int value)noexcept {transpose_=std::clamp(value,-127,127);}void fill(bool value)noexcept{fill_=value;}
  void reset(double beat)noexcept {origin_=lastStepBeat_=beat;visit_=0;visitLimit_=0;queueSize_=0;pending_=~0u;switchBeat_=std::numeric_limits<double>::infinity();active_.fill(false);plannedActive_.fill(false);tokens_.fill(0);plannedTokens_.fill(0);previousTie_=previousSlide_=false;playhead_=0;walk_=0;errors_=0;serial_=0;lastDivision_=-1;}
  void seek(double beat,bool absolute=true)noexcept {const double base=absolute?0:origin_;const unsigned head=playhead_;reset(base);visit_=static_cast<std::uint64_t>(std::max(0.,std::ceil((beat-base)/patterns[selected_].division()-1e-9)));playhead_=head;}
  bool select(unsigned pattern,unsigned boundary,const Clock& clock,double bar)noexcept {
    if(pattern>=patternCount||boundary>3)return false;
    if(!clock.running()){selected_=pattern;reset(clock.beat());++revision_;return true;}
    pending_=pattern;const double unit=boundary==0?patterns[selected_].cycle()*patterns[selected_].division():boundary==1?bar:1;
    switchBeat_=boundary==3?clock.beat():boundary==0?origin_+(std::floor((clock.beat()-origin_)/unit+1e-9)+1)*unit:(std::floor(clock.beat()/unit+1e-9)+1)*unit;++revision_;return true;
  }
  template<class Sink> void release(Sink&& sink)noexcept {for(unsigned n=0;n<active_.size();n++)if(active_[n]){sink(Event{Kind::Off,n});active_[n]=false;}previousTie_=previousSlide_=false;}
  template<class Sink> void tick(const Clock& clock,double swing,bool eighth,Sink&& sink,double bar=0)noexcept {
    if(!clock.running())return;
    if(pending_<patternCount&&clock.reached(switchBeat_)){release(sink);selected_=pending_;const double at=switchBeat_;reset(at);++revision_;sink(Event{Kind::Pattern,selected_});}
    const auto& pattern=patterns[selected_];const double duration=pattern.division();
    if(lastDivision_>0&&duration!=lastDivision_){const auto queued=pending_;const double at=switchBeat_;release(sink);reset(clock.beat());pending_=queued;switchBeat_=at;sink(Event{Kind::Pattern,selected_});}
    lastDivision_=duration;
    // Plan half a step early for negative micro-timing. The bounded queue holds
    // at most two steps plus note-offs; no heap or render-block dependence.
    while((!visitLimit_||visit_<visitLimit_)&&origin_+visit_*duration<switchBeat_&&clock.reached(origin_+visit_*duration-duration*.5)){
      plan(pattern,origin_+visit_*duration,duration,swing,eighth,bar);++visit_;
    }
    while(queueSize_&&clock.reached(queue_[0].beat)){
      const auto q=queue_[0];for(unsigned i=1;i<queueSize_;i++)queue_[i-1]=queue_[i];--queueSize_;
      const auto& e=q.event;
      if(e.kind==Kind::Off){if(tokens_[e.a]!=q.token||!active_[e.a])continue;active_[e.a]=false;}
      if(e.kind==Kind::On){if(active_[e.a]&&q.token==tokens_[e.a])continue;active_[e.a]=true;tokens_[e.a]=q.token;}
      if(e.kind==Kind::Step){playhead_=e.a;lastStepBeat_=q.beat;for(unsigned l=0;l<laneCount;l++)lanePositions_[l]=static_cast<unsigned>(e.value)%static_cast<unsigned>(pattern.get(l?PatternField::lane2Length:PatternField::lane1Length));}
      sink(e);
    }
  }
private:
  void push(double beat,Event event,unsigned token=0)noexcept {if(queueSize_==queue_.size()){++errors_;return;}unsigned at=queueSize_;while(at&&queue_[at-1].beat>beat){queue_[at]=queue_[at-1];--at;}queue_[at]={std::max(origin_,beat),event,token};++queueSize_;}
  unsigned stepIndex(const Pattern& p)noexcept {
    const auto n=p.length();const auto direction=static_cast<unsigned>(p.get(PatternField::direction));
    switch(direction){case 1:return n-1-static_cast<unsigned>(visit_%n);case 2:{const unsigned period=n>1?2*n-2:1,index=static_cast<unsigned>(visit_%period);return index<n?index:period-index;}case 3:return random(seed_)%n;case 4:if(visit_)walk_=static_cast<unsigned>(std::clamp(static_cast<int>(walk_)+(random(seed_)&1?1:-1),0,static_cast<int>(n-1)));return walk_;default:return static_cast<unsigned>(visit_%n);}
  }
  void plan(const Pattern& p,double nominal,double duration,double swing,bool eighth,double bar)noexcept {
    const unsigned index=stepIndex(p);const auto& step=p.steps[index];const auto loop=visit_/p.cycle();
    const double amount=p.get(PatternField::swingOverride)>.5?p.get(PatternField::swing):swing;
    const double start=swingBeat(nominal,amount,eighth,bar),end=swingBeat(nominal+duration,amount,eighth,bar);
    push(start,{Kind::Step,index,0,static_cast<double>(visit_)});
    for(unsigned l=0;l<laneCount;l++){const auto length=static_cast<unsigned>(p.get(l?PatternField::lane2Length:PatternField::lane1Length));push(start,{Kind::Lane,l,0,p.steps[visit_%length].lanes[l]});}
    for(unsigned l=0;l<lockCount;l++)if(step.locked[l]&&p.lockParameters[l]<parameters.size())push(start,{Kind::Lock,p.lockParameters[l],0,step.locks[l]});
    const bool on=step.get(StepField::on)>.5&&condition(static_cast<unsigned>(step.get(StepField::condition)),loop,fill_);
    const auto roll=random(seed_);const bool played=on&&static_cast<double>(roll)/4294967296.0<step.get(StepField::probability)*.01;
    const bool slide=step.get(StepField::slide)>.5,tied=step.get(StepField::tie)>.5||slide;
    if(!played){for(unsigned n=0;n<plannedActive_.size();n++)if(plannedActive_[n]){push(start,{Kind::Off,n},plannedTokens_[n]);plannedActive_[n]=false;}previousTie_=previousSlide_=false;return;}
    const unsigned repeats=static_cast<unsigned>(step.get(StepField::ratchet));const unsigned count=p.get(PatternField::poly)>.5?step.noteCount:1;
    const double offset=duration*step.get(StepField::micro)*.01;
    const double at=std::max(origin_,start+offset),span=end-start;
    std::array<bool,128> next{};for(unsigned i=0;i<count;i++)next[snap(static_cast<int>(step.notes[i])+transpose_+songTranspose_,static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root)))]=true;
    // New notes precede releases during a slide, preserving legato allocation.
    for(unsigned r=0;r<repeats;r++){
      const double onset=at+span*r/repeats;
      for(unsigned n=0;n<next.size();n++)if(next[n]){
        unsigned token=plannedTokens_[n];const bool carry=previousTie_&&plannedActive_[n]&&r==0;
        if(!carry){token=++serial_;push(onset,{Kind::On,n,static_cast<unsigned>(step.get(StepField::velocity)),0,previousSlide_,step.get(StepField::accent)>.5,previousTie_},token);}
        plannedTokens_[n]=token;plannedActive_[n]=true;
        if(!tied||r+1<repeats){push(onset+span/repeats*step.get(StepField::gate)*.01,{Kind::Off,n},token);plannedActive_[n]=false;}
      }
      if(!r)for(unsigned n=0;n<next.size();n++)if(!next[n]&&plannedActive_[n]){push(onset,{Kind::Off,n},plannedTokens_[n]);plannedActive_[n]=false;}
    }
    previousTie_=tied;previousSlide_=slide;
  }
  std::array<Queued,256> queue_{};unsigned queueSize_{},selected_{},pending_{~0u},playhead_{},walk_{},errors_{},serial_{},revision_{};
  double origin_{},lastStepBeat_{},switchBeat_{std::numeric_limits<double>::infinity()},lastDivision_{-1};std::uint64_t visit_{},visitLimit_{};std::uint32_t seed_{1};int transpose_{},songTranspose_{};bool fill_{},previousTie_{},previousSlide_{};
  std::array<bool,128> active_{},plannedActive_{};std::array<unsigned,128> tokens_{},plannedTokens_{};std::array<unsigned,laneCount> lanePositions_{};
};
}

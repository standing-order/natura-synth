#pragma once
#include "Sequencer.h"
namespace natura::seq {
class Recorder {
  struct Held {double beat{};unsigned pattern{},step{},note{};bool down{};};
public:
  bool armed{};double quantize{recordQuantizeInitial};unsigned errors{};
  void reset()noexcept{held_={};errors=0;}
  void finish(Sequencer& seq,double beat)noexcept {for(auto& channel:held_)for(auto& held:channel)if(held.down)release(seq,held,beat);}
  void step(Sequencer& seq,unsigned index,double beat)noexcept {
    for(auto& channel:held_)for(auto& held:channel)if(held.down&&held.pattern==seq.selected()&&beat>held.beat+1e-8){
      auto& p=seq.patterns[held.pattern];const auto previous=p.steps[held.step];
      seq.edit(held.pattern,held.step,static_cast<unsigned>(StepField::tie),1);seq.edit(held.pattern,held.step,static_cast<unsigned>(StepField::gate),100);
      auto& next=p.steps[index];next.notes=previous.notes;next.noteCount=previous.noteCount;next.values[static_cast<unsigned>(StepField::note)]=next.notes[0];
      seq.edit(held.pattern,index,static_cast<unsigned>(StepField::on),1);seq.edit(held.pattern,index,static_cast<unsigned>(StepField::velocity),previous.get(StepField::velocity));seq.edit(held.pattern,index,static_cast<unsigned>(StepField::tie),0);seq.edit(held.pattern,index,static_cast<unsigned>(StepField::micro),0);
      held.step=index;held.beat=beat;
    }
  }
  void note(Sequencer& seq,const Clock& clock,unsigned note,unsigned velocity,unsigned channel)noexcept {
    if(channel>=held_.size()||note>=128)return;
    auto& held=held_[channel][note];
    if(!velocity){if(held.down)release(seq,held,clock.beat());return;}
    if(!armed||!clock.running())return;
    if(held.down)release(seq,held,clock.beat());
    auto& p=seq.patterns[seq.selected()];const auto location=seq.recordLocation(clock.beat());auto& step=p.steps[location.step];
    const unsigned snapped=snap(static_cast<int>(note),static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root)));
    unsigned slot=0;
    if(p.get(PatternField::poly)>.5&&step.get(StepField::on)>.5){slot=step.noteCount;for(unsigned n=0;n<step.noteCount;n++)if(step.notes[n]==snapped)slot=n;if(slot>=polyphony){++errors;return;}}
    seq.notes(seq.selected(),location.step,slot,snapped);seq.edit(seq.selected(),location.step,static_cast<unsigned>(StepField::on),1);seq.edit(seq.selected(),location.step,static_cast<unsigned>(StepField::velocity),velocity);
    seq.edit(seq.selected(),location.step,static_cast<unsigned>(StepField::tie),0);
    const double offset=(clock.beat()-location.beat)*(1-quantize*.01);
    seq.edit(seq.selected(),location.step,static_cast<unsigned>(StepField::micro),std::clamp(offset/p.division()*100,-50.,50.));
    held={location.beat+offset,seq.selected(),location.step,snapped,true};
  }
  void parameter(Sequencer& seq,const Clock& clock,unsigned parameter,double value)noexcept {
    if(!armed||!clock.running()||parameter>=parameters.size()||!parameters[parameter].automatable)return;
    auto& p=seq.patterns[seq.selected()];unsigned slot=lockCount;
    for(unsigned l=0;l<lockCount;l++)if(p.lockParameters[l]==parameter){slot=l;break;}
    if(slot==lockCount)for(unsigned l=0;l<lockCount;l++)if(p.lockParameters[l]==~0u){slot=l;break;}
    if(slot==lockCount){++errors;return;}
    seq.lock(seq.selected(),seq.recordLocation(clock.beat()).step,slot,parameter,value,true);
  }
private:
  void release(Sequencer& seq,Held& held,double beat)noexcept {
    const auto& p=seq.patterns[held.pattern];const double duration=std::max(0.,beat-held.beat),division=p.division();
    // A step owns one gate and velocity for its chord. The most recent release
    // determines that shared gate; a tie extends the chord across later steps.
    seq.edit(held.pattern,held.step,static_cast<unsigned>(StepField::tie),0);seq.edit(held.pattern,held.step,static_cast<unsigned>(StepField::gate),std::clamp(duration/division*100,0.,100.));
    held.down=false;
  }
  std::array<std::array<Held,128>,20> held_{};
};
}

#pragma once
#include "seq/Pattern.h"
namespace natura::selection {
// Gene order is generated from parameters.json: notes, rhythm, accents,
// slides, parameter locks. Set bits protect the corresponding parent genes.
inline seq::Pattern breedPattern(const seq::Pattern& a,const seq::Pattern& b,unsigned protectedGenes,std::uint32_t& seed)noexcept {
  auto child=a;
  const auto choose=[&](unsigned gene){return !(protectedGenes&(1u<<gene))&&(seq::random(seed)&1);};
  if(choose(0))for(auto f:{seq::PatternField::scale,seq::PatternField::root,seq::PatternField::poly})child.values[static_cast<unsigned>(f)]=b.get(f);
  if(choose(1))for(auto f:{seq::PatternField::length,seq::PatternField::division,seq::PatternField::direction,seq::PatternField::swing,seq::PatternField::swingOverride,seq::PatternField::lane1Length,seq::PatternField::lane2Length})child.values[static_cast<unsigned>(f)]=b.get(f);
  for(unsigned i=0;i<seq::stepCount;i++){
    auto& step=child.steps[i];const auto& other=b.steps[i];
    if(choose(0)){step.notes=other.notes;step.noteCount=other.noteCount;step.values[static_cast<unsigned>(seq::StepField::note)]=other.get(seq::StepField::note);}
    if(choose(1)){for(auto f:{seq::StepField::on,seq::StepField::gate,seq::StepField::tie,seq::StepField::ratchet,seq::StepField::probability,seq::StepField::condition,seq::StepField::micro})step.values[static_cast<unsigned>(f)]=other.get(f);step.lanes=other.lanes;}
    if(choose(2))for(auto f:{seq::StepField::velocity,seq::StepField::accent})step.values[static_cast<unsigned>(f)]=other.get(f);
    if(choose(3))step.values[static_cast<unsigned>(seq::StepField::slide)]=other.get(seq::StepField::slide);
    // Snap only inherited notes; a locked Notes gene remains byte-identical.
    if(!(protectedGenes&1)){for(auto& note:step.notes)note=seq::snap(static_cast<int>(note),static_cast<unsigned>(child.get(seq::PatternField::scale)),static_cast<unsigned>(child.get(seq::PatternField::root)));step.values[static_cast<unsigned>(seq::StepField::note)]=step.notes[0];}
  }
  if(choose(4)){child.lockParameters=b.lockParameters;for(unsigned s=0;s<seq::stepCount;s++){child.steps[s].locked=b.steps[s].locked;child.steps[s].locks=b.steps[s].locks;}}
  return child;
}
inline seq::Pattern mutatePattern(const seq::Pattern& parent,double amount,unsigned protectedGenes,std::uint32_t& seed)noexcept {
  auto child=parent;amount=std::clamp(amount,0.,100.);
  const auto change=[&](unsigned gene){return !(protectedGenes&(1u<<gene))&&seq::random(seed)/4294967296.0<amount*.01;};
  for(auto& step:child.steps){
    if(change(0)){for(auto& note:step.notes)note=seq::snap(static_cast<int>(note)+static_cast<int>(seq::random(seed)%25)-12,static_cast<unsigned>(child.get(seq::PatternField::scale)),static_cast<unsigned>(child.get(seq::PatternField::root)));step.values[static_cast<unsigned>(seq::StepField::note)]=step.notes[0];}
    if(change(1)){step.set(static_cast<unsigned>(seq::StepField::on),seq::random(seed)&1);step.set(static_cast<unsigned>(seq::StepField::gate),10+seq::random(seed)%91);step.set(static_cast<unsigned>(seq::StepField::ratchet),1+seq::random(seed)%4);}
    if(change(2)){step.set(static_cast<unsigned>(seq::StepField::velocity),32+seq::random(seed)%96);step.set(static_cast<unsigned>(seq::StepField::accent),seq::random(seed)&1);}
    if(change(3))step.set(static_cast<unsigned>(seq::StepField::slide),seq::random(seed)&1);
    if(change(4))for(unsigned l=0;l<seq::lockCount;l++)if(step.locked[l]){const unsigned p=child.lockParameters[l];if(p<parameters.size()){const auto& def=parameters[p];double value=step.locks[l]+(static_cast<double>(seq::random(seed))/4294967296.0-.5)*(def.maximum-def.minimum)*amount*.01;value=std::clamp(value,static_cast<double>(def.minimum),static_cast<double>(def.maximum));if(def.quantum>0)value=std::round(value/def.quantum)*def.quantum;step.locks[l]=std::clamp(value,static_cast<double>(def.minimum),static_cast<double>(def.maximum));}}
  }
  return child;
}
}

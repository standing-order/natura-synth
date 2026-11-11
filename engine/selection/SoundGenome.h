#pragma once
#include "../Session.h"
#include "../generated/Selection.h"
#include "../voice/Genes.h"
namespace natura::selection {
inline bool soundParameter(unsigned i)noexcept {const auto id=parameters[i].id;return !id.starts_with("clock.")&&!id.starts_with("seq.")&&!id.starts_with("test.")&&!id.starts_with("midi.")&&id!="quality.mode"&&id!="master.volume"&&id!="master.reference"&&id!="master.tune"&&!id.starts_with("selection.");}
inline double unitRandom(std::uint32_t& seed)noexcept{return randomStep(seed)/4294967296.;}
inline void flattenSound(const Session& parent,Session& out)noexcept {out=parent;if(parent.morph.active){const auto amount=mod::normalized(index(Param::selection_evolve),parent.values[index(Param::selection_evolve)]);morphValues(parent.morph,amount,parent.values,out.values);out.plan=amount<.5?parent.morph.a.plan:parent.morph.b.plan;out.effects=amount<.5?parent.morph.a.effects:parent.morph.b.effects;out.morph=Morph{};}}
inline void mutateSound(const Session& parent,Session& child,double amount,unsigned locks,std::uint32_t& seed)noexcept {
  flattenSound(parent,child);amount=std::clamp(amount,amountMinimum,amountMaximum)*.01;
  for(unsigned i=0;i<parameters.size();i++){const auto& m=mutations[i];if(!m.enabled||!soundParameter(i)||(locks&(1u<<m.group))||unitRandom(seed)>amount)continue;
    double value=mod::normalized(i,child.values[i])+(unitRandom(seed)*2-1)*m.span*amount;
    value=mod::physical(i,value);if(parameters[i].quantum>0)value=std::round(value/parameters[i].quantum)*parameters[i].quantum;
    if(m.maxSteps)value=std::clamp(value,parent.values[i]-m.maxSteps,parent.values[i]+m.maxSteps);child.values[i]=std::clamp(value,m.low,m.high);
  }
}
inline void breedSound(const Session& a,const Session& b,Session& child,unsigned locks,bool perParameter,std::uint32_t& seed)noexcept {
  child=a;std::array<bool,6> fromB{};for(unsigned g=0;g<6;g++)fromB[g]=!(locks&(1u<<g))&&(randomStep(seed)&1);
  for(unsigned i=0;i<parameters.size();i++){const auto g=mutations[i].group;if(soundParameter(i)&&!(locks&(1u<<g))&&(perParameter?(randomStep(seed)&1):fromB[g]))child.values[i]=b.values[i];}
  if(fromB[4])child.plan=b.plan;if(fromB[5])child.effects=b.effects;
}
}

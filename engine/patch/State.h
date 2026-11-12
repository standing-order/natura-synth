#pragma once
#include "../Session.h"
namespace natura::patch {
inline unsigned scopeId(std::string_view id)noexcept {if(id.empty())return 1;std::uint32_t hash=2166136261u;for(unsigned char c:id){hash^=c;hash*=16777619u;}return hash|0x80000000u;}
inline bool mergeSound(Session& live,const Session& sound,bool withPattern)noexcept {
  for(unsigned i=0;i<parameters.size();i++)if(!parameters[i].id.starts_with("clock.")&&!parameters[i].id.starts_with("seq.")&&i!=index(Param::quality_mode))live.values[i]=sound.values[i];
  live.plan=sound.plan;live.effects=sound.effects;live.seed=sound.seed;live.patch=sound.patch;live.morph=sound.morph;live.tuning=sound.tuning;live.mappingScope=sound.mappingScope;
  for(auto& m:live.mappings)if(m.scope==sound.mappingScope)m={};
  for(const auto& m:sound.mappings)if(m.parameter<parameters.size()&&m.scope==sound.mappingScope){bool copied=false;for(auto& slot:live.mappings)if(slot.parameter==mod::noDestination){slot=m;copied=true;break;}if(!copied)return false;}
  if(withPattern){
    live.patterns[live.pattern]=sound.patterns[sound.pattern];
    live.values[index(Param::seq_enabled)]=sound.values[index(Param::seq_enabled)];
  }
  return true;
}
}

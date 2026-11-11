#pragma once
#include "../mod/Matrix.h"
#include "../generated/Effects.h"
namespace natura::selection {
struct Sound {std::array<double,parameters.size()> values{};mod::Plan plan{};std::array<unsigned,fx::moduleCount> effects{};bool operator==(const Sound&)const=default;};
struct Morph {bool active{};Sound a{},b{};bool operator==(const Morph&)const=default;};
inline bool morphParameter(unsigned i)noexcept{const auto id=parameters[i].id;return !id.starts_with("clock.")&&!id.starts_with("seq.")&&!id.starts_with("test.")&&!id.starts_with("midi.")&&id!="quality.mode"&&id!="master.volume"&&id!="master.reference"&&id!="master.tune"&&id!="controllers.wheel"&&id!="selection.evolve";}
inline double interpolate(unsigned i,double a,double b,double amount)noexcept{return parameters[i].quantum>0?(amount<.5?a:b):a+(b-a)*amount;}
inline bool requiresExternal(const std::array<double,parameters.size()>& values,const Morph& morph)noexcept {
  const auto source=index(Param::input_source),enabled=index(Param::mixer_fifth_enabled),level=index(Param::mixer_fifth);if(!morph.active)return values[source]>.5&&values[enabled]>.5&&values[level]>0;
  const auto maximum=std::max(morph.a.values[level],morph.b.values[level]);return maximum>0&&((morph.a.values[source]>.5&&morph.a.values[enabled]>.5)||(morph.b.values[source]>.5&&morph.b.values[enabled]>.5));
}
inline void morphValues(const Morph& morph,double t,const std::array<double,parameters.size()>& base,std::array<double,parameters.size()>& out)noexcept{out=base;t=std::clamp(t,0.,1.);for(unsigned i=0;i<parameters.size();i++)if(morphParameter(i))out[i]=interpolate(i,morph.a.values[i],morph.b.values[i],t);}
inline mod::Plan morphPlan(const Morph& morph)noexcept{auto plan=morph.a.plan;plan.blending=true;plan.alternateRoutes=morph.b.plan.routes;plan.alternateMacros=morph.b.plan.macros;for(unsigned i=0;i<mod::slots;i++){plan.amountsA[i]=morph.a.values[index(Param::matrix1_amount)+i];plan.amountsB[i]=morph.b.values[index(Param::matrix1_amount)+i];}plan.compile();return plan;}
template<class T>inline Sound sound(const T& s)noexcept{return {s.values,s.plan,s.effects};}
template<class T>inline Sound snapshotSound(const T& s)noexcept{auto out=sound(s);if(s.morph.active){const auto t=mod::normalized(index(Param::selection_evolve),s.values[index(Param::selection_evolve)]);morphValues(s.morph,t,s.values,out.values);out.plan=t<.5?s.morph.a.plan:s.morph.b.plan;out.effects=t<.5?s.morph.a.effects:s.morph.b.effects;}return out;}
}

#pragma once
#include "../mod/Matrix.h"
#include "../generated/Effects.h"
namespace natura::selection {
struct Sound {std::array<double,parameters.size()> values{};mod::Plan plan{};std::array<unsigned,fx::moduleCount> effects{};bool operator==(const Sound&)const=default;};
struct Morph {bool active{};Sound a{},b{};bool operator==(const Morph&)const=default;};
inline bool morphParameter(unsigned i)noexcept{const auto id=parameters[i].id;return !id.starts_with("clock.")&&!id.starts_with("seq.")&&!id.starts_with("test.")&&!id.starts_with("midi.")&&id!="quality.mode"&&id!="master.volume"&&id!="master.reference"&&id!="master.tune"&&id!="selection.evolve";}
inline double interpolate(unsigned i,double a,double b,double amount)noexcept{return parameters[i].quantum>0?(amount<.5?a:b):a+(b-a)*amount;}
inline void morphValues(const Morph& morph,double t,const std::array<double,parameters.size()>& base,std::array<double,parameters.size()>& out)noexcept{out=base;t=std::clamp(t,0.,1.);for(unsigned i=0;i<parameters.size();i++)if(morphParameter(i))out[i]=interpolate(i,morph.a.values[i],morph.b.values[i],t);}
inline mod::Plan morphPlan(const Morph& morph)noexcept{auto plan=morph.a.plan;plan.blending=true;plan.alternateRoutes=morph.b.plan.routes;plan.alternateMacros=morph.b.plan.macros;for(unsigned i=0;i<mod::slots;i++){plan.amountsA[i]=morph.a.values[index(Param::matrix1_amount)+i];plan.amountsB[i]=morph.b.values[index(Param::matrix1_amount)+i];}plan.compile();return plan;}
template<class T>inline Sound sound(const T& s)noexcept{return {s.values,s.plan,s.effects};}
}

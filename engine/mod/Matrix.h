#pragma once
#include "../generated/Parameters.h"
#include "../generated/Modulation.h"
#include "../dsp/Math.h"
#include <array>
#include <cstring>
namespace natura::mod {
inline constexpr unsigned noDestination=static_cast<unsigned>(parameters.size());
using Sources=std::array<double,sourceCount>;
// Parameter ranges are immutable; calculate their logarithmic spans at startup.
inline const auto logarithmicSpans=[]()noexcept {
  std::array<double,parameters.size()> spans{};
  for(unsigned i=0;i<parameters.size();i++)if(parameters[i].logarithmic)spans[i]=dsp::log2(static_cast<double>(parameters[i].maximum)/parameters[i].minimum);
  return spans;
}();
inline double normalized(unsigned i,double value)noexcept {
  const auto& p=parameters[i];const double minimum=p.minimum,maximum=p.maximum;value=std::clamp(value,minimum,maximum);
  return p.logarithmic?dsp::log2(value/minimum)/logarithmicSpans[i]:(value-minimum)/(maximum-minimum);
}
inline double physical(unsigned i,double value)noexcept {
  const auto& p=parameters[i];const double minimum=p.minimum,maximum=p.maximum;value=std::clamp(value,0.0,1.0);
  if(value==0)return minimum;
  if(value==1)return maximum;
  return p.logarithmic?minimum*dsp::exp2(value*logarithmicSpans[i]):minimum+(maximum-minimum)*value;
}
inline double curve(double x,unsigned shape)noexcept {
  if(shape==1)return x*std::abs(x);
  if(shape==2)return x<0?-std::sqrt(-x):std::sqrt(x);
  if(shape==3)return std::round(x*8)/8;
  return x;
}
inline bool audioSource(unsigned source)noexcept {return source==static_cast<unsigned>(Source::Osc3)||source==static_cast<unsigned>(Source::Noise);}
inline bool audioDestination(unsigned d)noexcept {return d==index(Param::osc1_pitch)||d==index(Param::osc2_pitch)||d==index(Param::osc3_pitch)||d==index(Param::filter_cutoff)||d==index(Param::filter2_cutoff)||d==index(Param::osc1_fm);}
struct Route {unsigned source{},destination{noDestination},via{},curve{};bool operator==(const Route&)const=default;};
struct MacroTarget {unsigned destination{noDestination};double low{},high{1},anchor{};bool operator==(const MacroTarget&)const=default;};
struct Plan {
  bool operator==(const Plan&)const=default;
  std::array<Route,slots> routes{};
  std::array<std::array<MacroTarget,macroTargets>,macroCount> macros{};
  std::array<std::array<char,labelBytes+1>,macroCount> labels{};
  // Alternate genes are a prepared runtime projection for Evolve. Canonical
  // documents store its two parents, never this compiled projection.
  std::array<Route,slots> alternateRoutes{};
  std::array<std::array<MacroTarget,macroTargets>,macroCount> alternateMacros{};
  std::array<double,slots> amountsA{},amountsB{};bool blending{};double blendT{};
  std::array<unsigned,(slots+macroCount*macroTargets)*2> destinations{};
  unsigned destinationCount{};std::uint32_t sourceMask{};bool active{},audio{};unsigned movingShapeMask{};
  Plan()noexcept {for(unsigned i=0;i<macroCount;i++){labels[i][0]='M';labels[i][1]='A';labels[i][2]='C';labels[i][3]='R';labels[i][4]='O';labels[i][5]=' ';labels[i][6]=static_cast<char>('1'+i);}}
  void compile()noexcept {
    destinationCount=sourceMask=movingShapeMask=0;active=audio=false;
    constexpr std::array<Param,3> widths{Param::osc1_width,Param::osc2_width,Param::osc3_width},shapes{Param::osc1_shape,Param::osc2_shape,Param::osc3_shape};
    const auto add=[&](unsigned d){for(unsigned osc=0;osc<3;osc++)if(d==index(widths[osc])||d==index(shapes[osc]))movingShapeMask|=1u<<osc;for(unsigned j=0;j<destinationCount;j++)if(destinations[j]==d)return;destinations[destinationCount++]=d;};
    for(const auto& r:routes)if(r.source&&r.destination<parameters.size()){
      active=true;sourceMask|=(1u<<r.source)|(1u<<r.via);add(r.destination);
      audio|=(audioSource(r.source)||audioSource(r.via))&&audioDestination(r.destination);
    }
    for(const auto& macro:macros)for(const auto& t:macro)if(t.destination<parameters.size()){active=true;add(t.destination);}
    if(blending){for(const auto& r:alternateRoutes)if(r.source&&r.destination<parameters.size()){active=true;sourceMask|=(1u<<r.source)|(1u<<r.via);add(r.destination);audio|=(audioSource(r.source)||audioSource(r.via))&&audioDestination(r.destination);}for(const auto& macro:alternateMacros)for(const auto& t:macro)if(t.destination<parameters.size()){active=true;add(t.destination);}}
  }
  bool setRoute(unsigned slot,unsigned source,unsigned destination,unsigned via,unsigned shape)noexcept {
    if(slot>=slots||source>=sourceCount||via>=sourceCount||shape>=curveCount||(source&&destination!=noDestination&&(destination>=parameters.size()||!parameters[destination].modulatable)))return false;
    routes[slot]={source,source?destination:noDestination,via,shape};compile();return true;
  }
  int assign(unsigned source,unsigned destination)noexcept {
    if(!source||source>=sourceCount||destination>=parameters.size()||!parameters[destination].modulatable)return -1;
    for(unsigned i=0;i<slots;i++){
      if(!routes[i].source){setRoute(i,source,destination,0,0);return static_cast<int>(i);}
    }
    return -1;
  }
  bool setMacro(unsigned macro,unsigned slot,unsigned destination,double low,double high,double anchor)noexcept {
    if(macro>=macroCount||slot>=macroTargets||!std::isfinite(low)||!std::isfinite(high)||!std::isfinite(anchor))return false;
    if(destination!=noDestination&&(destination>=parameters.size()||!parameters[destination].modulatable))return false;
    macros[macro][slot]={destination,std::clamp(low,0.0,1.0),std::clamp(high,0.0,1.0),std::clamp(anchor,0.0,1.0)};compile();return true;
  }
  bool label(unsigned macro,const char* text,unsigned bytes)noexcept {
    if(macro>=macroCount||!bytes||bytes>labelBytes)return false;
    unsigned points=0;
    for(unsigned i=0;i<bytes;){const unsigned char c=static_cast<unsigned char>(text[i]);unsigned n=0;std::uint32_t cp=0;
      if(c>=32&&c<127){n=1;cp=c;}else if(c>=0xc2&&c<=0xdf){n=2;cp=c&31;}else if(c>=0xe0&&c<=0xef){n=3;cp=c&15;}else if(c>=0xf0&&c<=0xf4){n=4;cp=c&7;}else return false;
      if(i+n>bytes)return false;
      for(unsigned j=1;j<n;j++){const auto b=static_cast<unsigned char>(text[i+j]);if((b&0xc0)!=0x80)return false;cp=(cp<<6)|(b&63);}
      if((n==2&&cp<128)||(n==3&&cp<2048)||(n==4&&cp<65536)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||++points>labelCodepoints)return false;
      i+=n;
    }
    labels[macro].fill(0);std::memcpy(labels[macro].data(),text,bytes);return true;
  }
};
inline double contribution(const Route& r,const Sources& s,double amount)noexcept {return curve(s[r.source],r.curve)*(r.via?s[r.via]:1)*amount;}
inline const Plan emptyPlan{};
}

#pragma once
#include "Session.h"
#include "patch/BasicPatches.h"
#include <limits>
#include <type_traits>
namespace natura {
// Private host/worker handoff, not the M8 project file format. Numeric fields
// are explicit, versioned and validated; there is no compiler-ABI struct dump.
class SessionCodec {
public:
  static constexpr unsigned capacity=44000,version=7;
  static unsigned write(const Session& session,double* output,unsigned size)noexcept {
    SessionCodec codec(output,size,false);codec.number(unsigned{version});codec.walk(const_cast<Session&>(session));return codec.ok_?codec.at_:0;
  }
  static bool read(Session& session,const double* input,unsigned size)noexcept {
    SessionCodec codec(const_cast<double*>(input),size,true);unsigned header=0;codec.number(header);if(header<2||header>version)return false;codec.version_=header;codec.walk(session);if(!codec.ok_||codec.at_!=size||!valid(session))return false;session.plan.compile();return true;
  }
  static bool validate(const Session& s)noexcept{return valid(s);}
private:
  SessionCodec(double* data,unsigned size,bool reading)noexcept:data_(data),size_(size),reading_(reading){}
  template<class T>void number(T& value)noexcept {
    if(!ok_||at_==size_){ok_=false;return;}
    if(reading_){const double d=data_[at_++];if(!std::isfinite(d)){ok_=false;return;}if constexpr(std::is_integral_v<T>){if(d<std::numeric_limits<T>::lowest()||d>std::numeric_limits<T>::max()||d!=std::trunc(d)){ok_=false;return;}}value=static_cast<T>(d);}
    else data_[at_++]=value;
  }
  void number(unsigned&& value)noexcept{number(value);}
  template<class T,std::size_t N>void array(std::array<T,N>& values)noexcept{for(auto& value:values)number(value);}
  void plan(mod::Plan& p)noexcept {for(auto& r:p.routes){number(r.source);number(r.destination);number(r.via);number(r.curve);}for(auto& macro:p.macros)for(auto& t:macro){number(t.destination);number(t.low);number(t.high);number(t.anchor);}for(auto& label:p.labels)array(label);}
  void walk(Session& s)noexcept {
    array(s.values);number(s.pattern);number(s.patch);number(s.seed);array(s.effects);number(s.chordCount);array(s.chord);
    for(auto& r:s.plan.routes){number(r.source);number(r.destination);number(r.via);number(r.curve);}
    for(auto& macro:s.plan.macros)for(auto& t:macro){number(t.destination);number(t.low);number(t.high);number(t.anchor);}
    for(auto& label:s.plan.labels)array(label);
    for(auto& p:s.patterns){array(p.values);array(p.lockParameters);for(auto& st:p.steps){array(st.values);array(st.notes);number(st.noteCount);array(st.lanes);array(st.locks);array(st.locked);}}
    number(s.song.count);number(s.song.loop);for(auto& e:s.song.entries){number(e.pattern);number(e.repeats);number(e.transpose);}
    if(version_>=3){number(s.songMode);for(auto& m:s.mappings){number(m.parameter);number(m.cc);number(m.channel);number(m.scope);number(m.low);number(m.high);}}
    else{s.songMode=false;s.mappings.fill({});}
    if(version_>=4){number(s.morph.active);for(auto* sound:{&s.morph.a,&s.morph.b}){array(sound->values);array(sound->effects);plan(sound->plan);if(reading_)sound->plan.compile();}}else s.morph.active=false;
    if(version_>=5)number(s.mappingScope);else s.mappingScope=s.patch+1;
    if(version_>=6){
      auto& t=s.tuning;number(t.scaleLoaded);number(t.mappingLoaded);number(t.scale.count);array(t.scale.cents);
      if(reading_)t.table={};
      auto& m=t.mapping;number(m.count);number(m.first);number(m.last);number(m.middle);number(m.reference);number(m.frequency);number(m.octave);array(m.degrees);
      if(version_>=7){number(t.table.external);if(t.table.external){array(t.table.pitch);array(t.table.mapped);for(auto& row:t.table.channelPitch)array(row);for(auto& row:t.table.channelMapped)array(row);}}
      if(reading_&&!t.rebuild())ok_=false;
    }else s.tuning={};
  }
  static bool valid(const Session& s)noexcept {
    for(unsigned i=0;i<parameters.size();i++)if(!validValue(i,s.values[i]))return false;
    if(!s.mappingScope||s.pattern>=seq::patternCount||s.patch>=basicPatches.size()||s.chordCount>seq::chordNotes||s.song.count>seq::songEntries)return false;
    for(auto c:s.chord)if(c<0||c>127)return false;
    std::array<bool,fx::moduleCount> seen{};for(unsigned i=0;i<fx::moduleCount;i++){const auto m=s.effects[i];if(m>=fx::moduleCount||seen[m]||(i>=fx::movableCount&&m!=i))return false;seen[m]=true;}
    if(!validPlan(s.plan)||!s.tuning.valid())return false;
    for(const auto& p:s.patterns){
      for(unsigned f=0;f<p.values.size();f++){const auto& b=seq::patternFields[f];const auto v=p.values[f];if(v<b.minimum||v>b.maximum||(b.integer&&v!=std::trunc(v)))return false;}
      for(const auto parameter:p.lockParameters)if(parameter!=~0u&&(parameter>=parameters.size()||!parameters[parameter].automatable))return false;
      for(const auto& st:p.steps){
        if(st.noteCount<1||st.noteCount>seq::polyphony)return false;
        for(const auto n:st.notes)if(n>127)return false;
        for(unsigned f=0;f<st.values.size();f++){const auto& b=seq::stepFields[f];const auto v=st.values[f];if(v<b.minimum||v>b.maximum||(b.integer&&v!=std::trunc(v)))return false;}
        for(const auto l:st.lanes)if(l<seq::laneMinimum||l>seq::laneMaximum)return false;
        for(unsigned l=0;l<seq::lockCount;l++)if(st.locked[l]){const auto parameter=p.lockParameters[l];if(parameter>=parameters.size()||st.locks[l]<parameters[parameter].minimum||st.locks[l]>parameters[parameter].maximum)return false;}
      }
    }
    for(unsigned i=0;i<s.song.count;i++){const auto& e=s.song.entries[i];if(e.pattern>=seq::patternCount||e.repeats<seq::songRepeatMinimum||e.repeats>seq::songRepeatMaximum||e.transpose<seq::songTransposeMinimum||e.transpose>seq::songTransposeMaximum)return false;}
    for(const auto& m:s.mappings)if(m.parameter>mod::noDestination||m.cc>127||m.channel>16||!std::isfinite(m.low)||!std::isfinite(m.high)||m.low<0||m.low>1||m.high<0||m.high>1||(m.parameter<parameters.size()&&!parameters[m.parameter].learnable))return false;
    if(s.morph.active)for(const auto* sound:{&s.morph.a,&s.morph.b}){for(unsigned i=0;i<parameters.size();i++)if(!validValue(i,sound->values[i]))return false;if(!validPlan(sound->plan))return false;std::array<bool,fx::moduleCount> used{};for(unsigned i=0;i<fx::moduleCount;i++){const auto n=sound->effects[i];if(n>=fx::moduleCount||used[n]||(i>=fx::movableCount&&n!=i))return false;used[n]=true;}}
    return true;
  }
  static bool validValue(unsigned i,double v)noexcept {const auto& p=parameters[i];return std::isfinite(v)&&v>=p.minimum&&v<=p.maximum&&(p.quantum<1||v==std::round(v/p.quantum)*p.quantum);}
  static bool validPlan(const mod::Plan& p)noexcept {
    if(p.blending)return false;
    for(const auto& r:p.routes)if(r.source>=mod::sourceCount||r.via>=mod::sourceCount||r.curve>=mod::curveCount||r.destination>mod::noDestination||(r.destination<parameters.size()&&!parameters[r.destination].modulatable))return false;
    for(const auto& macro:p.macros)for(const auto& t:macro)if(t.destination>mod::noDestination||(t.destination<parameters.size()&&!parameters[t.destination].modulatable)||!std::isfinite(t.low)||!std::isfinite(t.high)||!std::isfinite(t.anchor)||t.low<0||t.low>1||t.high<0||t.high>1||t.anchor<0||t.anchor>1)return false;
    mod::Plan validation;for(unsigned i=0;i<mod::macroCount;i++){const auto& label=p.labels[i];if(label.back()!=0||!validation.label(i,label.data(),std::strlen(label.data())))return false;}return true;
  }
  double* data_;unsigned size_,at_{},version_{version};bool reading_,ok_{true};
};
}

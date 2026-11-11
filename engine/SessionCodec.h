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
  static constexpr unsigned capacity=42000,version=3;
  static unsigned write(const Session& session,double* output,unsigned size)noexcept {
    SessionCodec codec(output,size,false);codec.number(unsigned{version});codec.walk(const_cast<Session&>(session));return codec.ok_?codec.at_:0;
  }
  static bool read(Session& session,const double* input,unsigned size)noexcept {
    SessionCodec codec(const_cast<double*>(input),size,true);unsigned header=0;codec.number(header);if(header!=version&&header!=2)return false;codec.version_=header;codec.walk(session);if(!codec.ok_||codec.at_!=size||!valid(session))return false;session.plan.compile();return true;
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
  void walk(Session& s)noexcept {
    array(s.values);number(s.pattern);number(s.patch);number(s.seed);array(s.effects);number(s.chordCount);array(s.chord);
    for(auto& r:s.plan.routes){number(r.source);number(r.destination);number(r.via);number(r.curve);}
    for(auto& macro:s.plan.macros)for(auto& t:macro){number(t.destination);number(t.low);number(t.high);number(t.anchor);}
    for(auto& label:s.plan.labels)array(label);
    for(auto& p:s.patterns){array(p.values);array(p.lockParameters);for(auto& st:p.steps){array(st.values);array(st.notes);number(st.noteCount);array(st.lanes);array(st.locks);array(st.locked);}}
    number(s.song.count);number(s.song.loop);for(auto& e:s.song.entries){number(e.pattern);number(e.repeats);number(e.transpose);}
    if(version_>=3){number(s.songMode);for(auto& m:s.mappings){number(m.parameter);number(m.cc);number(m.channel);number(m.scope);number(m.low);number(m.high);}}
    else{s.songMode=false;s.mappings.fill({});}
  }
  static bool valid(const Session& s)noexcept {
    for(unsigned i=0;i<parameters.size();i++)if(s.values[i]<parameters[i].minimum||s.values[i]>parameters[i].maximum)return false;
    if(s.pattern>=seq::patternCount||s.patch>=basicPatches.size()||s.chordCount>seq::chordNotes||s.song.count>seq::songEntries)return false;
    for(auto c:s.chord)if(c<0||c>127)return false;
    std::array<bool,fx::moduleCount> seen{};for(unsigned i=0;i<fx::moduleCount;i++){const auto m=s.effects[i];if(m>=fx::moduleCount||seen[m]||(i>=fx::movableCount&&m!=i))return false;seen[m]=true;}
    for(const auto& r:s.plan.routes)if(r.source>=mod::sourceCount||r.via>=mod::sourceCount||r.curve>=mod::curveCount||r.destination>mod::noDestination||(r.destination<parameters.size()&&!parameters[r.destination].modulatable))return false;
    for(const auto& macro:s.plan.macros)for(const auto& t:macro)if(t.destination>mod::noDestination||(t.destination<parameters.size()&&!parameters[t.destination].modulatable)||t.low<0||t.low>1||t.high<0||t.high>1||t.anchor<0||t.anchor>1)return false;
    for(const auto& label:s.plan.labels)if(label.back()!=0)return false;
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
    for(const auto& m:s.mappings)if(m.parameter>mod::noDestination||m.cc>127||m.channel>16||m.scope>basicPatches.size()||!std::isfinite(m.low)||!std::isfinite(m.high)||m.low<0||m.low>1||m.high<0||m.high>1||(m.parameter<parameters.size()&&!parameters[m.parameter].learnable))return false;
    return true;
  }
  double* data_;unsigned size_,at_{},version_{version};bool reading_,ok_{true};
};
}

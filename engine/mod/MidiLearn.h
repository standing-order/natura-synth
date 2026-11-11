#pragma once
#include "Matrix.h"
#include <charconv>
#include <string_view>
namespace natura::mod {
struct Mapping {unsigned parameter{noDestination},cc{},channel{16},scope{};double low{},high{1};bool operator==(const Mapping&)const=default;};
class MidiLearn {
public:
  std::array<Mapping,learnMappings> mappings{};
  bool arm(unsigned parameter,unsigned scope,bool omni,double low,double high)noexcept {
    if(parameter>=parameters.size()||!parameters[parameter].learnable||!std::isfinite(low)||!std::isfinite(high))return false;
    pending_={parameter,0,omni?16u:0u,scope,std::clamp(low,0.0,1.0),std::clamp(high,0.0,1.0)};armed_=true;return true;
  }
  void cancel()noexcept {armed_=false;}
  bool armed()const noexcept{return armed_;}
  unsigned revision()const noexcept{return revision_;}
  void restore(const std::array<Mapping,learnMappings>& values)noexcept{mappings=values;armed_=false;++revision_;}
  bool captured(unsigned channel,unsigned cc)noexcept {
    if(!armed_)return true;
    auto value=pending_;value.cc=cc;if(value.channel!=16)value.channel=channel;
    unsigned free=learnMappings;
    for(unsigned i=0;i<learnMappings;i++)if(mappings[i].parameter==noDestination){if(free==learnMappings)free=i;}else if(mappings[i].parameter==value.parameter&&mappings[i].scope==value.scope){free=i;break;}
    if(free==learnMappings)return false;
    mappings[free]=value;armed_=false;++revision_;return true;
  }
  bool remove(unsigned slot)noexcept {if(slot>=learnMappings)return false;mappings[slot]={};++revision_;return true;}
  bool range(unsigned slot,double low,double high)noexcept {if(slot>=learnMappings||mappings[slot].parameter==noDestination||!std::isfinite(low)||!std::isfinite(high)||low<0||low>1||high<0||high>1)return false;mappings[slot].low=low;mappings[slot].high=high;++revision_;return true;}
  template<class Apply> bool apply(unsigned channel,unsigned cc,unsigned value,unsigned scope,Apply&& callback)const noexcept {
    bool used=false;
    for(const auto& m:mappings)if(m.parameter<parameters.size()&&m.cc==cc&&(m.channel==16||m.channel==channel)&&(m.scope==0||m.scope==scope)){
      bool shadowed=false;
      if(m.scope==0)for(const auto& local:mappings)if(local.parameter==m.parameter&&local.scope==scope&&scope&&(local.channel==16||local.channel==channel))shadowed=true;
      used=true;if(!shadowed)callback(m.parameter,physical(m.parameter,m.low+(m.high-m.low)*value/127.0));
    }
    return used;
  }
  unsigned write(char* output,unsigned capacity)const noexcept {
    unsigned at=0;const auto append=[&](std::string_view s){if(at+s.size()>capacity)return false;for(char c:s)output[at++]=c;return true;};
    const auto number=[&](std::uint64_t n){char b[24];const auto r=std::to_chars(b,b+sizeof b,n,16);return r.ec==std::errc{}&&append({b,static_cast<std::size_t>(r.ptr-b)});};
    if(!append("NATURA-MIDI-1\n"))return 0;
    for(const auto& m:mappings)if(m.parameter<parameters.size()){
      if(!append(parameters[m.parameter].id)||!append(" ")||!number(m.cc)||!append(" ")||!number(m.channel)||!append(" ")||!number(m.scope)||!append(" ")||!number(std::bit_cast<std::uint64_t>(m.low))||!append(" ")||!number(std::bit_cast<std::uint64_t>(m.high))||!append("\n"))return 0;
    }
    return at;
  }
  // Call on a preallocated staging registry, then copy on success.
  bool read(std::string_view text,unsigned patchCount)noexcept {
    constexpr std::string_view header="NATURA-MIDI-1\n";
    if(!text.starts_with(header)||text.size()>stateBytes)return false;
    text.remove_prefix(header.size());mappings.fill({});unsigned count=0;
    const auto token=[&](std::string_view& row){const auto at=row.find(' ');const auto out=row.substr(0,at);row=at==std::string_view::npos?std::string_view{}:row.substr(at+1);return out;};
    while(!text.empty()){
      if(count==learnMappings)return false;
      const auto end=text.find('\n');if(end==std::string_view::npos)return false;
      auto row=text.substr(0,end);text.remove_prefix(end+1);const auto id=token(row);unsigned p=0;while(p<parameters.size()&&parameters[p].id!=id)++p;
      if(p==parameters.size()||!parameters[p].learnable)return false;
      std::array<std::uint64_t,5> numbers{};
      for(auto& n:numbers){const auto t=token(row);const auto r=std::from_chars(t.data(),t.data()+t.size(),n,16);if(t.empty()||r.ec!=std::errc{}||r.ptr!=t.data()+t.size())return false;}
      const double lo=std::bit_cast<double>(numbers[3]),hi=std::bit_cast<double>(numbers[4]);
      if(!row.empty()||numbers[0]>127||numbers[1]>16||numbers[2]>patchCount||!std::isfinite(lo)||!std::isfinite(hi)||lo<0||lo>1||hi<0||hi>1)return false;
      for(unsigned i=0;i<count;i++)if(mappings[i].parameter==p&&mappings[i].scope==numbers[2])return false;
      mappings[count++]={p,static_cast<unsigned>(numbers[0]),static_cast<unsigned>(numbers[1]),static_cast<unsigned>(numbers[2]),lo,hi};
    }
    armed_=false;++revision_;return true;
  }
private:
  Mapping pending_{};bool armed_{};unsigned revision_{};
};
}

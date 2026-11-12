#pragma once
#include "../dsp/Math.h"
#include <array>
#include <limits>
namespace natura::tuning {
inline constexpr unsigned maximumDegrees=1024,maximumMap=128,maximumFileBytes=65536;
inline constexpr int unmapped=std::numeric_limits<int>::min(),maximumDegree=1000000;
struct Scale {
  unsigned count{12};
  std::array<double,maximumDegrees+1> cents=[] {std::array<double,maximumDegrees+1> a{};for(unsigned i=0;i<=12;i++)a[i]=i*100.;return a;}();
  double degree(std::int64_t n)const noexcept {if(!count)return 0;auto q=n/count,r=n%count;if(r<0){r+=count;--q;}return q*cents[count]+cents[static_cast<unsigned>(r)];}
  bool operator==(const Scale&)const=default;
};
struct Mapping {
  unsigned count{},first{},last{127},middle{60},reference{69};double frequency{440};int octave{};
  std::array<int,maximumMap> degrees{};
  bool degree(int note,unsigned scaleSize,std::int64_t& out)const noexcept {
    const auto n=note-static_cast<int>(middle);if(!count){out=n;return true;}
    auto q=n/static_cast<int>(count),r=n%static_cast<int>(count);if(r<0){r+=count;--q;}
    if(degrees[static_cast<unsigned>(r)]==unmapped)return false;
    out=std::int64_t(q)*(octave?octave:static_cast<int>(scaleSize))+degrees[static_cast<unsigned>(r)];return true;
  }
  bool operator==(const Mapping&)const=default;
};
struct Table {
  std::array<double,128> pitch=[] {std::array<double,128> a{};for(unsigned i=0;i<128;i++)a[i]=i;return a;}();
  std::array<bool,128> mapped=[] {std::array<bool,128> a{};a.fill(true);return a;}();
  bool operator==(const Table&)const=default;
};
struct State {
  Scale scale{};Mapping mapping{};Table table{};bool scaleLoaded{},mappingLoaded{};
  bool operator==(const State&)const=default;
  bool standard()const noexcept{return !scaleLoaded&&!mappingLoaded;}
  bool rebuild()noexcept {
    if(scale.count>maximumDegrees||mapping.count>maximumMap||mapping.first>mapping.last||mapping.last>127||mapping.middle>127||mapping.reference>127||!std::isfinite(mapping.frequency)||mapping.frequency<.01||mapping.frequency>1000000||std::abs(std::int64_t(mapping.octave))>maximumDegree||scale.cents[0]!=0)return false;
    for(unsigned i=0;i<scale.cents.size();i++)if(!std::isfinite(scale.cents[i])||std::abs(scale.cents[i])>96000||(i>scale.count&&scale.cents[i]!=0))return false;
    for(unsigned i=0;i<mapping.degrees.size();i++){const auto d=mapping.degrees[i];if((d!=unmapped&&std::abs(std::int64_t(d))>maximumDegree)||(i>=mapping.count&&d!=0))return false;}
    if(!scaleLoaded&&scale!=Scale{})return false;
    if(!mappingLoaded&&mapping!=Mapping{})return false;
    std::int64_t reference=0;if(!mapping.degree(mapping.reference,scale.count,reference))return false;
    const double anchor=scale.degree(reference),offset=12*dsp::log2(mapping.frequency/440.);
    for(unsigned n=0;n<128;n++){
      std::int64_t degree=0;const bool used=n>=mapping.first&&n<=mapping.last&&mapping.degree(n,scale.count,degree);
      const double pitch=used?69+(scale.degree(degree)-anchor)/100+offset:static_cast<double>(n);
      // Unsupported extreme keys are silent, rather than producing invalid DSP.
      table.mapped[n]=used&&std::isfinite(pitch)&&pitch>=-120&&pitch<=240;table.pitch[n]=table.mapped[n]?pitch:static_cast<double>(n);
    }
    return true;
  }
  bool valid()const noexcept {auto copy=*this;return copy.rebuild()&&copy.table==table;}
};
}

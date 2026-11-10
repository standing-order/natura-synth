#pragma once
#include "generated/Sequencer.h"
#include "generated/Parameters.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace natura::seq {
struct Step {
  bool operator==(const Step&)const=default;
  std::array<double,stepFields.size()> values{};
  std::array<unsigned,polyphony> notes{};unsigned noteCount{1};
  std::array<double,laneCount> lanes{};
  std::array<double,lockCount> locks{};std::array<bool,lockCount> locked{};
  Step()noexcept {for(unsigned i=0;i<values.size();i++)values[i]=stepFields[i].initial;notes.fill(static_cast<unsigned>(get(StepField::note)));}
  double get(StepField f)const noexcept{return values[static_cast<unsigned>(f)];}
  bool set(unsigned f,double value)noexcept {if(f>=stepFields.size()||!std::isfinite(value)||value<stepFields[f].minimum||value>stepFields[f].maximum)return false;values[f]=stepFields[f].integer?std::round(value):value;if(f==static_cast<unsigned>(StepField::note))notes[0]=static_cast<unsigned>(std::round(value));return true;}
};
struct Pattern {
  bool operator==(const Pattern&)const=default;
  std::array<double,patternFields.size()> values{};std::array<Step,stepCount> steps{};
  std::array<unsigned,lockCount> lockParameters{};
  Pattern()noexcept {for(unsigned i=0;i<values.size();i++)values[i]=patternFields[i].initial;lockParameters.fill(~0u);}
  double get(PatternField f)const noexcept{return values[static_cast<unsigned>(f)];}
  unsigned length()const noexcept{return static_cast<unsigned>(get(PatternField::length));}
  unsigned cycle()const noexcept{return get(PatternField::direction)==2&&length()>1?length()*2-2:length();}
  double division()const noexcept{return divisions[static_cast<unsigned>(get(PatternField::division))];}
  bool set(unsigned f,double value)noexcept {if(f>=values.size()||!std::isfinite(value)||value<patternFields[f].minimum||value>patternFields[f].maximum)return false;values[f]=patternFields[f].integer?std::round(value):value;return true;}
};
inline unsigned snap(int note,unsigned scale,unsigned root)noexcept {
  note=std::clamp(note,0,127);const auto mask=scaleMasks[std::min(scale,scaleCount-1)];
  for(int distance=0;distance<12;distance++){const int low=note-distance,high=note+distance;if(low>=0&&(mask&(1u<<((low+12-static_cast<int>(root))%12))))return static_cast<unsigned>(low);if(high<128&&(mask&(1u<<((high+12-static_cast<int>(root))%12))))return static_cast<unsigned>(high);}
  return static_cast<unsigned>(note);
}
inline bool condition(unsigned value,std::uint64_t loop,bool fill)noexcept {switch(value){case 1:return loop%2==0;case 2:return loop%2==1;case 3:case 4:case 5:case 6:return loop%4==value-3;case 7:return fill;case 8:return !fill;default:return true;}}
inline std::uint32_t random(std::uint32_t& state)noexcept {state=state?state:1;state^=state<<13;state^=state>>17;state^=state<<5;return state;}
}

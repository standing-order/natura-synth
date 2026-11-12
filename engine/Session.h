#pragma once
#include "seq/Song.h"
#include "mod/Matrix.h"
#include "mod/MidiLearn.h"
#include "generated/Effects.h"
#include "selection/Evolve.h"
#include "tuning/Tuning.h"
#include <memory>
#include <new>
namespace natura {
struct Session {
  std::array<double,parameters.size()> values{};
  mod::Plan plan{};
  std::array<seq::Pattern,seq::patternCount> patterns{};
  seq::Song song{};
  std::array<unsigned,fx::moduleCount> effects{};
  std::array<int,seq::chordNotes> chord{};unsigned chordCount{},pattern{},patch{},seed{1};
  std::array<mod::Mapping,mod::learnMappings> mappings{};unsigned mappingScope{1};bool songMode{};
  selection::Morph morph{};
  tuning::State tuning{};
  bool operator==(const Session&)const=default;
};
// Storage is allocated once during prepare(). Gesture boundaries copy data;
// rendering and every note/CC inside a take allocate nothing.
class History {
public:
  bool prepare()noexcept {if(!states_)states_.reset(new(std::nothrow) Session[capacity]);start_=cursor_=count_=depth_=0;return states_!=nullptr;}
  template<class Capture>void begin(Capture&& capture)noexcept {if(!states_)return;if(depth_++==0)capture(states_[(start_+cursor_)%capacity]);}
  template<class Capture>void end(Capture&& capture)noexcept {
    if(!depth_||--depth_)return;
    capture(scratch_);if(scratch_==states_[(start_+cursor_)%capacity])return;
    if(cursor_==capacity-1){start_=(start_+1)%capacity;--cursor_;}
    states_[(start_+(++cursor_))%capacity]=scratch_;count_=cursor_;
  }
  const Session* undo()noexcept {if(depth_||!cursor_)return nullptr;return &states_[(start_+--cursor_)%capacity];}
  const Session* redo()noexcept {if(depth_||cursor_==count_)return nullptr;return &states_[(start_+ ++cursor_)%capacity];}
  unsigned undoCount()const noexcept{return cursor_;}unsigned redoCount()const noexcept{return count_-cursor_;}bool active()const noexcept{return depth_!=0;}
private:
  static constexpr unsigned capacity=seq::historyDepth+1;
  std::unique_ptr<Session[]> states_{};Session scratch_{};unsigned start_{},cursor_{},count_{},depth_{};
};
}

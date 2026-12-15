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
  template<class Capture>void begin(unsigned stamp,Capture&& capture)noexcept {
    if(!states_||depth_++!=0)return;
    const auto slot=(start_+cursor_)%capacity;
    capture(states_[slot]);stamps_[slot]=stamp;
  }
  template<class Capture>void end(unsigned stamp,Capture&& capture)noexcept {
    if(!depth_||--depth_)return;
    const auto before=(start_+cursor_)%capacity;
    capture(scratch_);if(stamp==stamps_[before]&&scratch_==states_[before])return;
    if(cursor_==capacity-1){start_=(start_+1)%capacity;--cursor_;}
    const auto after=(start_+(++cursor_))%capacity;
    states_[after]=scratch_;stamps_[after]=stamp;count_=cursor_;
  }
  const Session* undo(unsigned& stamp)noexcept {if(depth_||!cursor_)return nullptr;--cursor_;return current(stamp);}
  const Session* redo(unsigned& stamp)noexcept {if(depth_||cursor_==count_)return nullptr;++cursor_;return current(stamp);}
  unsigned undoCount()const noexcept{return cursor_;}unsigned redoCount()const noexcept{return count_-cursor_;}bool active()const noexcept{return depth_!=0;}
private:
  static constexpr unsigned capacity=seq::historyDepth+1;
  // Host presentation keys follow undo slots, but never enter a portable Session.
  std::array<unsigned,capacity> stamps_{};
  const Session* current(unsigned& stamp)const noexcept {
    const auto slot=(start_+cursor_)%capacity;
    stamp=stamps_[slot];return &states_[slot];
  }
  std::unique_ptr<Session[]> states_{};Session scratch_{};unsigned start_{},cursor_{},count_{},depth_{};
};
}

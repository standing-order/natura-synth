#pragma once
#include "Sequencer.h"
#include "MidiFile.h"
namespace natura::seq {
// Supply preallocated scratch from an offline host, never the audio callback.
inline bool exportPatternMidi(const Pattern& pattern,MidiFile& file,Sequencer& scratch,double bpm,double swing,bool eighth,double accent,std::uint32_t seed,unsigned numerator,unsigned denominator)noexcept {
  scratch.prepare();scratch.patterns[0]=pattern;scratch.seed(seed);scratch.limitVisits(pattern.cycle());Clock clock;clock.prepare(MidiFile::ppq);clock.tempo(60);clock.play(true);
  file.count=0;file.bpm=bpm;file.numerator=numerator;file.denominator=denominator;
  std::array<unsigned,128> open{};open.fill(~0u);bool ok=true;
  const auto end=static_cast<unsigned>(std::llround(pattern.cycle()*pattern.division()*MidiFile::ppq));
  const auto tail=static_cast<unsigned>(std::ceil(pattern.division()*MidiFile::ppq*2));
  for(unsigned tick=0;tick<=end+tail;tick++){
    scratch.tick(clock,swing,eighth,[&](Event event){
      if(event.kind==Kind::On){if(open[event.a]!=~0u)file.notes[open[event.a]].duration=tick-file.notes[open[event.a]].tick;if(file.count==file.notes.size()){ok=false;return;}open[event.a]=file.count;file.notes[file.count++]={tick,0,event.a,static_cast<unsigned>(std::clamp(event.b+(event.accent?accent*32:0),1.,127.)),0};}
      if(event.kind==Kind::Off&&open[event.a]!=~0u){auto& note=file.notes[open[event.a]];note.duration=tick-note.tick;open[event.a]=~0u;}
    },clock.bar(numerator,denominator));clock.tick();
  }
  for(unsigned n=0;n<open.size();n++)if(open[n]!=~0u){auto& note=file.notes[open[n]];note.duration=std::max(end,note.tick)-note.tick;}
  return ok&&!scratch.errors()&&file.write();
}
}

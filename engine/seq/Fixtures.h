#pragma once
#include "Sequencer.h"
namespace natura::seq {
struct Fixture {const char* name;const char* description;unsigned patch;double tempo,swing;unsigned numerator,denominator;bool arp;};
inline constexpr std::array<Fixture,5> fixtures {{
  {"Clockwork Seed","Straight sixteenths at 120 BPM; one note per exact clock division.",0,120,50,4,4,false},
  {"Moss Pocket","92 BPM, 57 percent swing, accents, slides, ties and ratchets.",16,92,57,4,4,false},
  {"Seven Stones","Seven eighth notes in 7/8, with a descending minor phrase.",14,110,50,7,8,false},
  {"River Chords","Four-note chords, probability and independent 16/15/7 lane cycles.",12,120,50,4,4,false},
  {"Prism Ladder","Four-note sequencer chords feed a two-octave up/down arpeggiator.",15,124,54,4,4,true}
}};
inline bool loadFixture(Sequencer& seq,unsigned which)noexcept {
  if(which>=fixtures.size())return false;
  seq.prepare();auto& p=seq.patterns[0];
  const auto setting=[&](PatternField f,double v){p.set(static_cast<unsigned>(f),v);};
  const auto step=[&](unsigned s,StepField f,double v){p.steps[s].set(static_cast<unsigned>(f),v);};
  const std::array<unsigned,16> phrase{48,55,60,63,55,48,58,55,48,60,63,67,65,63,55,58};
  for(unsigned s=0;s<16;s++){step(s,StepField::on,1);step(s,StepField::note,phrase[s]);step(s,StepField::velocity,s%4?84:112);}
  if(which==1){for(unsigned s:{0u,4u,8u,12u})step(s,StepField::accent,1);for(unsigned s:{2u,6u,10u})step(s,StepField::slide,1);step(10,StepField::tie,1);step(11,StepField::note,63);step(7,StepField::ratchet,3);step(15,StepField::ratchet,2);step(3,StepField::micro,-8);step(13,StepField::micro,12);}
  if(which==2){setting(PatternField::length,7);setting(PatternField::division,4);setting(PatternField::scale,2);for(unsigned s=0;s<7;s++)step(s,StepField::note,snap(60-static_cast<int>(s)*2,static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root))));}
  if(which>=3){setting(PatternField::poly,1);setting(PatternField::length,16);setting(PatternField::division,which==4?6:2);setting(PatternField::lane1Length,15);setting(PatternField::lane2Length,7);
    for(unsigned s=0;s<16;s++){const unsigned root=48+(s/4%4)*2;p.steps[s].notes={root,root+3,root+7,root+10};p.steps[s].noteCount=4;step(s,StepField::note,root);step(s,StepField::gate,which==4?100:70);if(which==3&&s%4==3)step(s,StepField::probability,50);p.steps[s].lanes[0]=(s%15)/14.;p.steps[s].lanes[1]=1-(s%7)/6.;}
  }
  seq.patterns[1]=p;for(auto& st:seq.patterns[1].steps){for(auto& n:st.notes)n=std::min(127u,n+12);st.set(static_cast<unsigned>(StepField::note),st.notes[0]);}
  return true;
}
}

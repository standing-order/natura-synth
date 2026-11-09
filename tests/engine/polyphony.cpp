#include "Engine.h"
#include "dsp/StateVariable.h"
#include "Spectrum.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
#include <iostream>
using natura::Param;
namespace {
void set(natura::Engine& e,Param p,float value){REQUIRE(e.setParameter(natura::index(p),value));}
void advance(natura::Engine& e,unsigned count){while(count){auto n=std::min(count,4096u);REQUIRE(e.render(n));count-=n;}}
std::vector<float> poly(unsigned rate,unsigned block,unsigned factor,unsigned seed,double dna){
  natura::Engine e;REQUIRE(e.prepare(rate,factor));set(e,Param::voice_mode,2);set(e,Param::voice_dna,dna);set(e,Param::filter2_routing,2);set(e,Param::mixer_fifth_enabled,1);set(e,Param::mixer_fifth,4);e.setSeed(seed);e.setPower(true);
  for(unsigned n:{48u,55u,60u,63u,67u,70u,74u,79u})e.noteOn(n,100,73);
  e.midi(0xe0,0,96,rate/4);e.noteOff(55,rate/2);
  std::vector<float> out(rate/2);
  for(unsigned at=0;at<out.size();){const auto n=std::min(block,static_cast<unsigned>(out.size()-at));e.render(n);std::copy_n(e.left(),n,out.data()+at);at+=n;}
  return out;
}
}
TEST_CASE("Polyphony releases independently and bounds combined unison to 32 voices"){
  natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_mode,2);set(e,Param::voice_polyphony,16);set(e,Param::unison_enabled,1);set(e,Param::unison_count,8);e.setPower(true);
  for(unsigned n=48;n<52;n++)e.noteOn(n,100);
  advance(e,2400);REQUIRE(e.activeVoices()==32);
  e.noteOff(48);advance(e,24000);REQUIRE(e.activeVoices()==24);
  e.noteOn(60,100);e.noteOn(62,100);advance(e,2400);REQUIRE(e.activeVoices()==32);REQUIRE(e.steals()>0);
  e.allNotesOff();advance(e,4800);REQUIRE(e.activeVoices()==0);
}
TEST_CASE("MIDI sustain and equal pitches on different channels remain independent"){
  natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_mode,2);e.setPower(true);
  e.midi(0x91,60,100);e.midi(0x92,60,100);advance(e,2400);REQUIRE(e.activeVoices()==2);
  e.midi(0xb1,64,127);e.midi(0x81,60,0);e.midi(0x82,60,0);advance(e,24000);REQUIRE(e.activeVoices()==1);
  e.midi(0xb1,64,0);advance(e,24000);REQUIRE(e.activeVoices()==0);
}
TEST_CASE("MPE zones and RPN bend sensitivity preserve independent member expression"){
  natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_mode,2);advance(e,128);REQUIRE(e.target(natura::index(Param::midi_members))==15);set(e,Param::midi_mpe,1);e.setPower(true);
  e.midi(0x91,60,100);e.midi(0x92,64,100);e.midi(0xe1,127,127);e.midi(0xe2,0,0);advance(e,2400);
  REQUIRE(e.activeVoices()==2);REQUIRE(e.expressionBend(1)==48);REQUIRE(e.expressionBend(2)==-48);
  e.midi(0xe0,127,127);advance(e,128);REQUIRE(e.expressionBend(1)==50);REQUIRE(e.expressionBend(2)==-46);
  e.midi(0xb1,101,0);e.midi(0xb1,100,0);e.midi(0xb1,6,12);advance(e,128);REQUIRE(e.expressionBend(1)==14);REQUIRE(e.expressionBend(2)==-10);
  e.midi(0xbf,101,0);e.midi(0xbf,100,6);e.midi(0xbf,6,4);advance(e,4800);
  REQUIRE(e.activeVoices()==0);REQUIRE(e.target(natura::index(Param::midi_uppermembers))==4);REQUIRE(e.target(natura::index(Param::midi_members))==10);
  e.midi(0x9e,60,100);e.midi(0xee,127,127);advance(e,128);REQUIRE(e.expressionBend(14)==48);
}
TEST_CASE("Computer keys release their original note after octave changes"){
  natura::Engine e;REQUIRE(e.prepare(48000));e.setPower(true);e.keyboard(0,true);advance(e,1000);REQUIRE(e.note()==48);
  e.keyboard(14,true);REQUIRE(e.keyboardOctave()==4);e.keyboard(0,false);advance(e,24000);REQUIRE(e.voiceLevel()==0);
  e.keyboard(0,true);advance(e,128);REQUIRE(e.note()==60);e.allNotesOff();e.keyboard(0,true);advance(e,128);REQUIRE(e.voiceLevel()>0);
  for(unsigned i=0;i<20;i++)e.keyboard(15,true);REQUIRE(e.keyboardVelocity()==16);
}
TEST_CASE("MIDI timestamp mapping lands on an exact engine sample"){
  natura::Engine e;REQUIRE(e.prepare(48000));e.setHostFrame(48000);e.setPower(true);
  REQUIRE(e.midiTimestamp(0x90,60,100,1001.0,1000.0,1.0));e.render(48);REQUIRE(e.voiceLevel()==0);e.render(1);REQUIRE(e.voiceLevel()>0);
  REQUIRE_FALSE(e.midiTimestamp(0x90,60,100,NAN,0,0));
}
TEST_CASE("DNA polyphonic audio repeats across blocks seeds rates and qualities"){
  for(unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned factor:{2u,4u,8u}){
    const auto reference=poly(rate,128,factor,123,0.35);REQUIRE(poly(rate,17,factor,123,0.35)==reference);
    REQUIRE(poly(rate,4096,factor,124,0.35)!=reference);
    REQUIRE(poly(rate,128,factor,123,0)==poly(rate,4096,factor,124,0));
  }
}
TEST_CASE("Filter two provides stable LP BP HP and notch responses"){
  constexpr double rate=192000,cutoff=1200;
  for(unsigned mode=0;mode<4;mode++){
    std::array<double,3> energy{};unsigned j=0;
    for(double f:{120.,1200.,12000.}){natura::dsp::StateVariable filter;for(unsigned n=0;n<48000;n++){double v=filter.tick(0.01*std::sin(2*natura::dsp::pi*f*n/rate),cutoff,0,rate,mode);REQUIRE(std::isfinite(v));if(n>24000)energy[j]+=v*v;}++j;}
    std::cout<<"SVF mode="<<mode<<" low="<<energy[0]<<" centre="<<energy[1]<<" high="<<energy[2]<<'\n';
    if(mode==0)REQUIRE(energy[0]>energy[2]*1000);
    if(mode==1){REQUIRE(energy[1]>energy[0]*10);REQUIRE(energy[1]>energy[2]*10);}
    if(mode==2)REQUIRE(energy[2]>energy[0]*1000);
    if(mode==3){REQUIRE(energy[0]>energy[1]*1000);REQUIRE(energy[2]>energy[1]*1000);}
  }
}
TEST_CASE("Quality topology routing and stealing transitions suppress click residuals"){
  for(unsigned scenario=0;scenario<5;scenario++){
    natura::Engine e;REQUIRE(e.prepare(48000));e.loadBasicPatch(4);set(e,Param::voice_dna,0);e.setPower(true);e.noteOn(48,100);
    std::vector<double> audio(48000);
    for(unsigned i=0;i<audio.size();i++){
      if(i==9600){if(scenario==0)set(e,Param::quality_mode,0);if(scenario==1){set(e,Param::voice_mode,3);set(e,Param::unison_count,8);}if(scenario==2)set(e,Param::filter2_routing,2);if(scenario==3){set(e,Param::voice_mode,2);set(e,Param::voice_polyphony,1);}if(scenario==4)set(e,Param::dna_asymmetry,1);}
      if(i==19200){if(scenario==0)set(e,Param::quality_mode,2);if(scenario==1)set(e,Param::voice_mode,1);if(scenario==2)set(e,Param::filter2_routing,0);if(scenario==3)e.noteOn(55,100);if(scenario==4)set(e,Param::voice_dna,1);}
      e.render(1);audio[i]=e.left()[0];
    }
    const double db=20*std::log10(measurement::highpassPeak(audio));std::cout<<"M2 CLICK scenario="<<scenario<<" residualDb="<<db<<'\n';REQUIRE(db<-50);
  }
}
TEST_CASE("Feedback and external extremes remain finite at every rate and quality"){
  double peak=0;
  for(unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned factor:{2u,4u,8u}){
    natura::Engine e;REQUIRE(e.prepare(rate,factor));set(e,Param::voice_mode,2);set(e,Param::unison_enabled,1);set(e,Param::unison_count,4);set(e,Param::mixer_fifth,10);set(e,Param::mixer_fifth_enabled,1);set(e,Param::filter_emphasis,10);set(e,Param::filter2_resonance,10);set(e,Param::filter2_routing,2);e.setPower(true);
    for(unsigned n=48;n<56;n++)e.noteOn(n,127);
    // Two seconds per configuration includes feedback, hostile external values,
    // oversampling transitions and all four secondary-filter taps.
    for(unsigned at=0;at<rate*2;at+=128){
      if(at>=rate)set(e,Param::input_source,1);
      if(at%8192==0)set(e,Param::filter2_mode,(at/8192)%4);
      for(unsigned i=0;i<128;i++){e.inputLeft()[i]=i%3==0?NAN:i%3==1?INFINITY:16;e.inputRight()[i]=-16;}
      e.render(128);for(unsigned i=0;i<128;i++){REQUIRE(std::isfinite(e.left()[i]));REQUIRE(std::isfinite(e.right()[i]));peak=std::max(peak,static_cast<double>(std::abs(e.left()[i])));}
    }
  }
  std::cout<<"M2 STABILITY peak="<<peak<<'\n';REQUIRE(peak<=0.967);
}
TEST_CASE("Released MPE tails freeze member bend while manager bend remains live"){
  natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_mode,2);set(e,Param::midi_mpe,1);set(e,Param::voice_dna,0);set(e,Param::ampenv_release,2);e.setPower(true);
  e.midi(0x91,60,100);advance(e,4800);const double initial=e.voiceFrequency(0);
  e.midi(0x81,60,0);e.midi(0xe1,127,127);e.midi(0x91,64,100);advance(e,4800);
  REQUIRE(e.voiceFrequency(0)==Catch::Approx(initial));REQUIRE(e.voiceFrequency(1)>1000);
  e.midi(0xe0,127,127);advance(e,4800);REQUIRE(e.voiceFrequency(0)==Catch::Approx(initial*std::exp2(2.0/12)).epsilon(0.000001));
}
TEST_CASE("Input interpolation and decimation retain the audible passband"){
  for(unsigned factor:{2u,4u,8u})for(double f:{100.,1000.,15000.}){
    natura::dsp::Interpolator up;natura::dsp::Decimator down;double input=0,output=0;
    for(unsigned n=0;n<48000;n++){const double v=0.1*std::sin(2*natura::dsp::pi*f*n/48000);const double y=down.tick(up.tick(v,factor),factor);if(n>24000){input+=v*v;output+=y*y;}}
    const double db=10*std::log10(output/input);std::cout<<"INPUT os="<<factor<<" hz="<<f<<" gainDb="<<db<<'\n';REQUIRE(std::abs(db)<0.1);
  }
}
TEST_CASE("DNA asymmetry and curvature retain waveform alias rejection"){
  constexpr unsigned size=65536;double worst=-300;
  for(double morph:{0.,1.,2.,3.,4.,5.})for(unsigned factor:{4u,8u})for(unsigned f=0;f<3;f++){
    const unsigned bin=f==0?1365:f==1?5463:10927;auto shape=natura::dsp::Oscillator::Shape::from(morph,0.5);shape.analog(.055,.25);
    natura::dsp::Oscillator osc;natura::dsp::Decimator down;std::vector<double> audio(size);
    for(unsigned n=0;n<size+4096;n++){std::array<double,8> sub{};for(unsigned u=0;u<factor;u++)sub[u]=osc.tick(static_cast<double>(bin)/(size*factor),shape);const double y=down.tick(sub,factor);if(n>=4096)audio[n-4096]=y;}
    const double alias=measurement::aliasDb(audio,bin);worst=std::max(worst,alias);INFO("shape "<<morph<<" factor "<<factor<<" frequency "<<f<<" alias "<<alias);REQUIRE(alias<=(f==0?-70:f==1?-55:-40));
  }
  std::cout<<"DNA ALIAS worstDb="<<worst<<'\n';
}
TEST_CASE("Voice stealing prefers the oldest released voice and then the quietest"){
  for(unsigned scenario=0;scenario<2;scenario++){
    natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_mode,2);set(e,Param::voice_polyphony,2);set(e,Param::voice_dna,0);set(e,Param::ampenv_velocity,1);set(e,Param::ampenv_release,2);e.setPower(true);
    e.noteOn(48,scenario?127:100);e.noteOn(60,scenario?16:100);advance(e,4800);
    if(!scenario){e.noteOff(48);advance(e,128);e.noteOff(60);advance(e,128);}
    e.noteOn(67,100);advance(e,1000);REQUIRE(e.steals()==1);
    const auto slot=scenario?1u:0u;REQUIRE(e.voiceFrequency(slot)==Catch::Approx(440*std::exp2(-2.0/12)).epsilon(.000001));
  }
}
TEST_CASE("Velocity curves and default CC maps use the generated parameter definitions"){
  std::array<double,4> energy{};
  for(unsigned curve=0;curve<4;curve++){
    natura::Engine e;REQUIRE(e.prepare(48000));set(e,Param::voice_dna,0);set(e,Param::midi_velocitycurve,curve);set(e,Param::ampenv_velocity,1);set(e,Param::ampenv_sustain,1);e.setPower(true);e.midi(0x90,60,32);
    advance(e,4800);e.render(4096);for(unsigned i=0;i<4096;i++)energy[curve]+=e.left()[i]*e.left()[i];
    e.midi(0xb0,74,127);e.midi(0xb0,71,0);advance(e,128);
    REQUIRE(e.target(natura::index(Param::filter_cutoff))==natura::definition(Param::filter_cutoff).maximum);REQUIRE(e.target(natura::index(Param::filter_emphasis))==natura::definition(Param::filter_emphasis).minimum);
  }
  REQUIRE(energy[0]>energy[1]);REQUIRE(energy[1]>energy[2]);REQUIRE(energy[3]>energy[0]);
}
TEST_CASE("Randomized polyphonic feedback and input survive sixty seconds at every rate"){
  constexpr std::array<Param,13> controls{Param::filter_cutoff,Param::filter_emphasis,Param::filter_drive,Param::filter_mode,Param::filter2_cutoff,Param::filter2_resonance,Param::filter2_mode,Param::filter2_routing,Param::mixer_fifth,Param::input_source,Param::voice_dna,Param::dna_asymmetry,Param::dna_curvature};
  for(unsigned rate:{44100u,48000u,96000u,192000u}){
    natura::Engine e;REQUIRE(e.prepare(rate));set(e,Param::voice_mode,2);set(e,Param::mixer_fifth_enabled,1);set(e,Param::master_limiter,0);e.setSeed(123);e.setPower(true);e.holdFixture();
    std::uint32_t random=123;double peak=0,sum=0,energy=0;
    for(unsigned at=0;at<rate*60;){
      if(at%16384==0){for(auto control:controls){const auto& p=natura::definition(control);const double u=natura::randomStep(random)/4294967296.0;set(e,control,p.minimum+u*(p.maximum-p.minimum));}set(e,Param::quality_mode,natura::randomStep(random)%3);}
      const auto n=std::min(128u,rate*60-at);
      for(unsigned i=0;i<n;i++){const float input=static_cast<float>(natura::randomStep(random)/2147483648.0-1)*16;e.inputLeft()[i]=input;e.inputRight()[i]=input*0.75f;}
      REQUIRE(e.render(n));for(unsigned i=0;i<n;i++){REQUIRE(std::isfinite(e.left()[i]));REQUIRE(std::isfinite(e.right()[i]));peak=std::max(peak,static_cast<double>(std::abs(e.left()[i])));sum+=e.left()[i];energy+=static_cast<double>(e.left()[i])*e.left()[i];}at+=n;
    }
    const double dc=sum/(rate*60);std::cout<<"M2 RANDOM rate="<<rate<<" seconds=60 peak="<<peak<<" dc="<<dc<<'\n';REQUIRE(peak<8);REQUIRE(std::abs(dc)<0.005);REQUIRE(energy>1);
  }
}
TEST_CASE("Live mono priority changes apply before notes on the next sample"){
  natura::Engine e;REQUIRE(e.prepare(48000));e.setPower(true);e.noteOn(48,100);e.noteOn(67,100);advance(e,1000);REQUIRE(e.note()==67);
  set(e,Param::voice_priority,1);e.noteOn(60,100);advance(e,1);REQUIRE(e.note()==48);
  set(e,Param::voice_priority,2);e.noteOn(55,100);advance(e,1);REQUIRE(e.note()==67);
}

TEST_CASE("Panel held-note masks follow chords, sustain, channel release and panic") {
  natura::Engine e;REQUIRE(e.prepare(48000));e.setPower(true);
  set(e,Param::voice_mode,2);set(e,Param::voice_polyphony,8);advance(e,512);
  for(unsigned note:{0u,31u,32u,63u,64u,95u,96u,127u})REQUIRE(e.noteOn(note,100,0,17));
  advance(e,128);
  for(unsigned bank=0;bank<4;bank++)REQUIRE(e.heldMask(bank)==0x80000001u);
  REQUIRE(e.heldMask(4)==0);REQUIRE(e.midi(0xb0,64,127));advance(e,128);
  for(unsigned note:{0u,31u,32u,63u,64u,95u,96u,127u})REQUIRE(e.noteOff(note,0,17));
  advance(e,128);for(unsigned bank=0;bank<4;bank++)REQUIRE(e.heldMask(bank)==0x80000001u);
  REQUIRE(e.midi(0xb0,64,0));advance(e,128);for(unsigned bank=0;bank<4;bank++)REQUIRE(e.heldMask(bank)==0);
  REQUIRE(e.noteOn(60,100,0,0));REQUIRE(e.noteOn(64,100,0,1));advance(e,128);
  REQUIRE(e.heldMask(1)==(std::uint32_t{1}<<28));REQUIRE(e.heldMask(2)==1);
  REQUIRE(e.midi(0xb0,123,0));advance(e,128);REQUIRE(e.heldMask(1)==0);REQUIRE(e.heldMask(2)==1);
  e.allNotesOff();for(unsigned bank=0;bank<4;bank++)REQUIRE(e.heldMask(bank)==0);
  REQUIRE(e.eventErrors()==0);
}

TEST_CASE("Panel Hold and a physical pedal coexist without changing external channels") {
  natura::Engine e;REQUIRE(e.prepare(48000));e.setPower(true);set(e,Param::voice_mode,2);set(e,Param::voice_polyphony,8);advance(e,512);
  REQUIRE(e.learn(natura::index(Param::filter_cutoff),false,true));REQUIRE(e.keyboard(17,true));REQUIRE(e.midiLearn().armed());e.cancelLearn();REQUIRE(e.noteOn(48,100,0,17));REQUIRE(e.noteOn(60,100,0,0));advance(e,128);
  REQUIRE(e.noteOff(48,0,17));REQUIRE(e.noteOff(60,0,0));advance(e,128);REQUIRE(e.heldMask(1)==(1u<<16));
  REQUIRE(e.midi(0xb0,64,127));advance(e,128);REQUIRE(e.keyboard(17,false));advance(e,128);REQUIRE(e.heldMask(1)==(1u<<16));
  REQUIRE(e.keyboard(17,true));REQUIRE(e.midi(0xb0,64,0));advance(e,128);REQUIRE(e.heldMask(1)==(1u<<16));
  REQUIRE(e.keyboard(17,false));advance(e,128);REQUIRE(e.heldMask(1)==0);
  REQUIRE(e.keyboard(17,true));REQUIRE(e.noteOn(64,100,0,17));advance(e,128);e.allNotesOff();REQUIRE(e.heldMask(2)==0);
  REQUIRE(e.noteOn(64,100,0,17));advance(e,128);REQUIRE(e.noteOff(64,0,17));advance(e,128);REQUIRE(e.heldMask(2)==0);
  REQUIRE(e.keyboard(17,true));set(e,Param::midi_mpe,1);set(e,Param::midi_members,2);advance(e,1024);REQUIRE(e.noteOn(67,100,0,17));advance(e,128);REQUIRE(e.noteOff(67,0,17));advance(e,128);REQUIRE(e.heldMask(2)==8);REQUIRE(e.keyboard(17,false));advance(e,128);REQUIRE(e.heldMask(2)==0);REQUIRE(e.eventErrors()==0);
}

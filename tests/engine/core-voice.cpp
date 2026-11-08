#include "Engine.h"
#include "patch/BasicPatches.h"
#include "dsp/Mixer.h"
#include "Spectrum.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <iostream>

namespace {
void advance(natura::Engine& e,unsigned count){
  while(count){const unsigned n=std::min(count,4096u);REQUIRE(e.render(n));count-=n;}
}
std::vector<float> phrase(unsigned rate,unsigned block,unsigned patch){
  natura::Engine e;REQUIRE(e.prepare(rate));REQUIRE(e.loadBasicPatch(patch));e.setSeed(123);e.setPower(true);
  REQUIRE(e.noteOn(48,100,73));REQUIRE(e.noteOn(55,112,1000));REQUIRE(e.noteOff(55,2000));REQUIRE(e.noteOff(48,3000));
  std::vector<float> audio(rate);
  for(unsigned frame=0;frame<rate;){const auto n=std::min(block,rate-frame);REQUIRE(e.render(n));std::copy_n(e.left(),n,audio.data()+frame);frame+=n;}
  return audio;
}
}
TEST_CASE("Mono voice obeys Last Vintage and High held-note priorities"){
  for(unsigned priority=0;priority<3;priority++){
    natura::Engine e;REQUIRE(e.prepare(48000));e.setParameter(natura::index(natura::Param::voice_priority),priority);e.setPower(true);
    REQUIRE(e.noteOn(60,100));advance(e,1000);REQUIRE(e.noteOn(48,100));advance(e,1000);REQUIRE(e.noteOn(67,100));advance(e,1000);
    REQUIRE(e.note()==(priority==1?48:67));
    REQUIRE(e.noteOff(67));advance(e,1000);REQUIRE(e.note()==(priority==2?60:48));
    REQUIRE(e.noteOff(48));advance(e,1000);REQUIRE(e.note()==60);
    e.allNotesOff();advance(e,4800);REQUIRE(e.voiceLevel()==0);
  }
}
TEST_CASE("Note events land on their sample and audio is block independent"){
  for(unsigned rate : {44100u,48000u,96000u,192000u}){
    const auto baseline=phrase(rate,128,3);
    for(unsigned i=0;i<73;i++)REQUIRE(baseline[i]==0);
    REQUIRE(std::any_of(baseline.begin()+74,baseline.end(),[](float v){return std::abs(v)>0.01f;}));
    for(unsigned block : {1u,17u,64u,512u,4096u})REQUIRE(phrase(rate,block,3)==baseline);
  }
}
TEST_CASE("Glide finishes on time and constant rate scales with distance"){
  for(unsigned mode : {0u,1u}){
    natura::Engine e;REQUIRE(e.prepare(48000));e.setParameter(natura::index(natura::Param::voice_glide),0.1f);
    e.setParameter(natura::index(natura::Param::voice_glidemode),mode);
    e.setPower(true);e.noteOn(48,100);advance(e,6000);e.noteOn(72,100);
    advance(e,2400);REQUIRE(e.pitch()>48);REQUIRE(e.pitch()<72);
    advance(e,mode?7200:2400);REQUIRE(e.pitch()==Catch::Approx(72).margin(0.0001));
  }
}
TEST_CASE("Every basic patch renders finite non-silent audio and releases"){
  for(unsigned patch=0;patch<natura::basicPatches.size();patch++){
    natura::Engine e;REQUIRE(e.prepare(48000));REQUIRE(e.loadBasicPatch(patch));e.setPower(true);e.noteOn(48,100);
    double peak=0,energy=0;
    for(unsigned frame=0;frame<144000;frame+=128){REQUIRE(e.render(128));for(unsigned i=0;i<128;i++){REQUIRE(std::isfinite(e.left()[i]));peak=std::max(peak,std::abs(static_cast<double>(e.left()[i])));energy+=e.left()[i]*e.left()[i];}}
    std::cout<<"PATCH "<<patch<<" peakDb="<<20*std::log10(peak)<<" rmsDb="<<10*std::log10(energy/144000)<<'\n';
    REQUIRE(peak>0.01);REQUIRE(peak<0.967);e.allNotesOff();advance(e,4800);REQUIRE(e.voiceLevel()==0);
  }
}
TEST_CASE("Queue limits reject invalid input without losing recoverability"){
  natura::Engine e;REQUIRE(e.prepare(48000));
  REQUIRE_FALSE(e.noteOn(128,100));REQUIRE_FALSE(e.noteOn(48,128));
  for(unsigned i=0;i<256;i++)REQUIRE(e.noteOn(48,100,10000+i));
  REQUIRE_FALSE(e.noteOn(49,100));REQUIRE(e.eventErrors()==3);
  e.allNotesOff();REQUIRE(e.noteOn(48,100));e.setPower(true);advance(e,4096);REQUIRE(e.voiceLevel()>0);
}
TEST_CASE("Legato-only glide uses held notes rather than a lingering release tail"){
  natura::Engine e;REQUIRE(e.prepare(48000));e.setParameter(natura::index(natura::Param::voice_glide),0.1f);
  e.setParameter(natura::index(natura::Param::voice_glidelegato),1);e.setPower(true);
  e.noteOn(48,100);advance(e,2400);e.noteOff(48);advance(e,128);REQUIRE(e.voiceLevel()>0);
  e.noteOn(72,100);advance(e,1);REQUIRE(e.pitch()==72);
}
TEST_CASE("Oscillator pitch stays within half a cent from C0 through C8"){
  double worst=0;
  for(unsigned note=12;note<=108;note++){
    const double expected=440*std::exp2((static_cast<double>(note)-69)/12);
    const double frequency=440*natura::dsp::exp2((static_cast<double>(note)-69)/12);
    natura::dsp::Oscillator osc;natura::dsp::Decimator dec;
    const auto shape=natura::dsp::Oscillator::Shape::from(0,0.5);
    double previous=0,first=0,last=0;unsigned crossings=0;
    for(unsigned i=0;i<48000;i++){
      std::array<double,8> values{};for(unsigned j=0;j<4;j++)values[j]=osc.tick(frequency/(48000*4),shape);
      const double sample=dec.tick(values,4);
      if(i>4800 && previous<0 && sample>=0){const double at=i-sample/(sample-previous);if(!crossings)first=at;last=at;++crossings;}
      previous=sample;
    }
    REQUIRE(crossings>3);const double measured=(crossings-1)*48000/(last-first);
    worst=std::max(worst,std::abs(1200*std::log2(measured/expected)));
  }
  std::cout<<"PITCH worstCents="<<worst<<'\n';REQUIRE(worst<0.5);
}
TEST_CASE("Pulse-width endpoints reach the advertised bounds for every pulse detent"){
  const auto& p=natura::definition(natura::Param::osc1_width);
  for(double shape : {3.,4.,5.}){
    REQUIRE(natura::dsp::Oscillator::Shape::from(shape,p.minimum,p.minimum,p.maximum).duty==Catch::Approx(p.minimum));
    REQUIRE(natura::dsp::Oscillator::Shape::from(shape,p.maximum,p.minimum,p.maximum).duty==Catch::Approx(p.maximum));
  }
}
TEST_CASE("Bass compensation keeps the default resonant low end within three dB"){
  constexpr double rate=192000;
  for(double cutoff : {200.,500.,1600.}){
    std::array<double,2> energy{};
    for(unsigned scenario=0;scenario<2;scenario++){
      natura::dsp::Ladder filter;double phase=0;
      for(unsigned i=0;i<rate*2;i++){
        const double sample=filter.tick(0.0001*std::sin(phase),cutoff,scenario?8:0,0.5,rate);
        phase+=2*natura::dsp::pi*50/rate;if(i>rate)energy[scenario]+=sample*sample;
      }
    }
    const double drop=10*std::log10(energy[1]/energy[0]);std::cout<<"BASS cutoff="<<cutoff<<" deltaDb="<<drop<<'\n';REQUIRE(drop>=-3);
  }
}
TEST_CASE("Mixer drive increases harmonics smoothly above its clean level"){
  constexpr unsigned size=65536,bin=1365;
  std::array<double,2> distortion{};
  for(unsigned setting=0;setting<2;setting++){
    const double level=setting?2:0.5;std::vector<double> audio(size);
    for(unsigned i=0;i<size;i++)audio[i]=natura::dsp::mixerSaturation(level*std::sin(2*natura::dsp::pi*bin*i/size));
    const auto s=measurement::spectrum(audio);
    distortion[setting]=std::abs(s[bin*2])+std::abs(s[bin*3]);
    distortion[setting]/=std::abs(s[bin]);
  }
  REQUIRE(distortion[1]>distortion[0]*5);
}
TEST_CASE("Drive limiter and filter-mode transitions avoid single-sample branch jumps"){
  for(const auto parameter : {natura::Param::master_drive,natura::Param::master_limiter,natura::Param::filter_mode}){
    natura::Engine changed,reference;REQUIRE(changed.prepare(48000));REQUIRE(reference.prepare(48000));
    for(auto* engine : {&changed,&reference}){
      engine->loadBasicPatch(4);engine->setParameter(natura::index(natura::Param::master_volume),0.8f);
      engine->setPower(true);engine->noteOn(48,100);advance(*engine,48000);
    }
    changed.setParameter(natura::index(parameter),parameter==natura::Param::master_drive?0.1f:parameter==natura::Param::filter_mode?3.0f:0.0f);
    double previous=0,worst=0;
    for(unsigned i=0;i<1200;i++){changed.render(1);reference.render(1);const double difference=changed.left()[0]-reference.left()[0];worst=std::max(worst,std::abs(difference-previous));previous=difference;}
    std::cout<<"TRANSITION parameter="<<natura::definition(parameter).id<<" residualSlew="<<worst<<'\n';
    REQUIRE(worst<0.02);
  }
}
TEST_CASE("Core note release patch and cutoff changes stay below the click residual limit"){
  for(unsigned scenario=0;scenario<3;scenario++){
    natura::Engine engine;REQUIRE(engine.prepare(48000));engine.loadBasicPatch(4);
    engine.setPower(true);engine.noteOn(48,100,4800);engine.noteOff(48,33600);
    std::vector<double> audio(48000);
    for(unsigned frame=0;frame<audio.size();frame++){
      if(scenario==1 && frame==19200)engine.loadBasicPatch(0);
      if(scenario==2 && frame>=9600 && frame<28800 && frame%480==0){
        const double u=static_cast<double>(frame-9600)/19200;
        engine.setParameter(natura::index(natura::Param::filter_cutoff),static_cast<float>(20*std::exp2(u*std::log2(1000.0))));
      }
      engine.render(1);audio[frame]=engine.left()[0];
    }
    const double residual=20*std::log10(measurement::highpassPeak(audio));
    std::cout<<"CLICK scenario="<<scenario<<" highpassPeakDbFS="<<residual<<'\n';
    REQUIRE(residual<-50);
  }
}

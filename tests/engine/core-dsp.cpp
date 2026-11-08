#include "dsp/Oscillator.h"
#include "dsp/Halfband.h"
#include "dsp/Envelope.h"
#include "dsp/Ladder.h"
#include "Spectrum.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <iostream>

TEST_CASE("Quartic BLEP and BLAMP meet waveform alias limits") {
  constexpr unsigned size=65536;
  const std::array<unsigned,3> fundamentals{1365,5463,10927};
  const std::array<double,3> limits{-70,-55,-40};
  for(double morph : {0.0,1.0,2.0,3.0,4.0,5.0}) {
    for(unsigned f=0;f<fundamentals.size();f++) {
      double high=0;
      for(unsigned factor : {4u,8u}) {
        natura::dsp::Oscillator osc;natura::dsp::Decimator decimator;
        const auto shape=natura::dsp::Oscillator::Shape::from(morph,0.5);
        const double increment=static_cast<double>(fundamentals[f])/(size*factor);
        std::vector<double> audio(size);
        for(unsigned i=0;i<size+4096;i++) {
          std::array<double,8> sub{};
          for(unsigned j=0;j<factor;j++) sub[j]=osc.tick(increment,shape);
          const double sample=decimator.tick(sub,factor);
          if(i>=4096)audio[i-4096]=sample;
        }
        const double measured=measurement::aliasDb(audio,fundamentals[f]);
        std::cout<<"ALIAS shape="<<morph<<" hz="<<48000.0*fundamentals[f]/size<<" os="<<factor<<" dB="<<measured<<'\n';
        REQUIRE(measured<=limits[f]);
        if(factor==4)high=measured;
        else if ((morph==2 || morph==5) && high>-145) CHECK(measured<high);
      }
    }
  }
}
TEST_CASE("All contour curves hit displayed attack decay release times") {
  for(unsigned curve : {0u,1u,2u}) {
  for(double rate : {44100.,48000.,96000.,192000.}) {
    for(double time : {0.001,0.01,0.1,1.0}) {
      natura::dsp::Envelope env;env.prepare(rate);env.configure(time,time,0.4,time,curve);env.noteOn(true);
      unsigned attack=0,decay=0,release=0;
      while(env.stage()==natura::dsp::Envelope::Stage::Attack && attack<rate*2) {env.tick();++attack;}
      while(env.stage()==natura::dsp::Envelope::Stage::Decay && decay<rate*2) {env.tick();++decay;}
      env.noteOff();
      while(env.stage()!=natura::dsp::Envelope::Stage::Idle && release<rate*2) {env.tick();++release;}
      REQUIRE(attack/rate==Catch::Approx(time).epsilon(0.05));
      REQUIRE(decay/rate==Catch::Approx(time).epsilon(0.05));
      REQUIRE(release/rate==Catch::Approx(time).epsilon(0.05));
    }
  }
  }
}
TEST_CASE("Implicit ladder follows its small-signal four-pole response") {
  constexpr unsigned size=65536;constexpr double rate=192000;
  for(double cutoff : {80.,500.,2000.,8000.,18000.}) {
    natura::dsp::Ladder filter;std::vector<measurement::Complex> impulse(size);
    for(unsigned i=0;i<size;i++)impulse[i]=filter.tick(i?0:0.00001,cutoff,0,0,rate);
    const auto response=measurement::fft(std::move(impulse));
    double worst=0;
    for(unsigned bin=1;bin<size/5;bin++) {
      const double f=rate*bin/size;
      const double ratio=std::tan(natura::dsp::pi*f/rate)/std::tan(natura::dsp::pi*cutoff/rate);
      const double expected=0.00001/std::pow(1+ratio*ratio,2);
      if(expected<1e-12)continue;
      worst=std::max(worst,std::abs(20*std::log10(std::abs(response[bin])/expected)));
    }
    std::cout<<"LADDER cutoff="<<cutoff<<" maxErrorDb="<<worst<<'\n';
    REQUIRE(worst<0.5);
  }
}
TEST_CASE("Ladder self oscillation tracks the displayed pole frequency") {
  constexpr double rate=192000;
  for(int note : {24,36,48,60,72,84}) {
    const double frequency=440*std::exp2((note-69)/12.0);
    natura::dsp::Ladder filter;double previous=0,first=0,last=0;unsigned crossings=0;
    for(unsigned i=0;i<rate*5;i++) {
      const double sample=filter.tick(0,frequency,10,0,rate);
      if(i>rate*2 && previous<0 && sample>=0) {
        const double at=i-sample/(sample-previous);
        if(!crossings)first=at;last=at;++crossings;
      }
      previous=sample;
    }
    REQUIRE(crossings>10);
    const double measured=(crossings-1)*rate/(last-first);
    const double cents=1200*std::log2(measured/frequency);
    std::cout<<"SELFOSC note="<<note<<" hz="<<measured<<" cents="<<cents<<'\n';
    REQUIRE(std::abs(cents)<5);
  }
}
TEST_CASE("Hard sync and through-zero FM meet the one kHz alias limit"){
  constexpr unsigned size=65536,bin=1365;const double fundamental=48000.0*bin/size;
  for(unsigned kind=0;kind<2;kind++){
    for(unsigned factor : {4u,8u}){
      natura::dsp::Oscillator master,slave;natura::dsp::Decimator decimator;
      const auto shape=natura::dsp::Oscillator::Shape::from(2,0.5);
      std::vector<double> audio(size);double modPhase=0;
      const double base=fundamental/(48000*factor);
      for(unsigned i=0;i<size+4096;i++){
        std::array<double,8> sub{};
        for(unsigned j=0;j<factor;j++){
          if(kind==0){const double sync=master.wrapFraction(base);master.tick(base,shape);sub[j]=slave.tick(base*1.625,shape,sync);}
          else {sub[j]=slave.tick(base*(1+2*natura::dsp::sine(modPhase)),shape);modPhase=natura::dsp::wrap(modPhase+base);}
        }
        const double sample=decimator.tick(sub,factor);if(i>=4096)audio[i-4096]=sample;
      }
      const double alias=measurement::aliasDb(audio,bin);
      std::cout<<(kind?"FM":"SYNC")<<" os="<<factor<<" aliasDb="<<alias<<'\n';REQUIRE(alias<=-50);
    }
  }
}
TEST_CASE("Random audio-rate ladder modulation stays finite for sixty seconds at every rate"){
  for(double baseRate : {44100.,48000.,96000.,192000.}){
    const double rate=baseRate*4;const unsigned frames=static_cast<unsigned>(baseRate*60);
    natura::dsp::Ladder filter;std::uint32_t random=123;bool finite=true;double mean=0,peak=0,previous=0,blocked=0;
    const double pole=natura::dsp::exp(-2*natura::dsp::pi*2.5/baseRate);
    const auto next=[&](){random^=random<<13;random^=random>>17;random^=random<<5;return static_cast<double>(random)/4294967296.0;};
    for(unsigned i=0;i<frames;i++){
      const double cutoff=20*natura::dsp::exp2(next()*9.965784284662087);
      const double emphasis=next()*10,compensation=next(),input=(next()*2-1)*(1+next()*3.5);
      const int mode=static_cast<int>(next()*4);double sample=0;
      for(unsigned sub=0;sub<4;sub++)sample=filter.tick(input,cutoff,emphasis,compensation,rate,mode);
      finite &= std::isfinite(sample);
      const double vca=natura::dsp::soft(sample*0.5)*3.2;peak=std::max(peak,std::abs(vca));
      blocked=vca-previous+pole*blocked;previous=vca;mean+=blocked;
    }
    const double dc=std::abs(mean/frames);
    std::cout<<"STABILITY rate="<<baseRate<<" frames="<<frames<<" preLimiterPeak="<<peak<<" dc="<<dc<<'\n';
    REQUIRE(finite);REQUIRE(peak<4);REQUIRE(dc<0.01);
  }
}
TEST_CASE("Every ladder pole mix follows its resonant small-signal transfer"){
  constexpr unsigned size=65536;constexpr double rate=192000,cutoff=1200,k=4.0/8.5*6;
  for(unsigned mode=0;mode<4;mode++){
    natura::dsp::Ladder filter;std::vector<measurement::Complex> impulse(size);
    for(unsigned i=0;i<size;i++)impulse[i]=filter.tick(i?0:0.00001,cutoff,6,0,rate,mode);
    const auto response=measurement::fft(std::move(impulse));double worst=0;
    for(unsigned bin=1;bin<size/5;bin++){
      const double ratio=std::tan(natura::dsp::pi*bin/size)/std::tan(natura::dsp::pi*cutoff/rate);
      const measurement::Complex h=1.0/measurement::Complex(1,ratio);
      const auto h2=h*h,h3=h2*h,h4=h3*h;
      auto numerator=h4;
      if(mode==1)numerator=h2;
      if(mode==2)numerator=4.0*(h2-2.0*h3+h4);
      if(mode==3)numerator=1.0-4.0*h+6.0*h2-4.0*h3+h4;
      const double expected=0.00001*std::abs(numerator/(1.0+k*h4));
      if(expected>1e-12)worst=std::max(worst,std::abs(20*std::log10(std::abs(response[bin])/expected)));
    }
    std::cout<<"POLE-MIX mode="<<mode<<" errorDb="<<worst<<'\n';REQUIRE(worst<0.5);
  }
}

#include "Engine.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
#include <iostream>
#include "Spectrum.h"
using namespace natura;
namespace {
void advance(Engine& e,unsigned frames){while(frames){const auto n=std::min(frames,128u);REQUIRE(e.render(n));frames-=n;}}
unsigned src(mod::Source s){return static_cast<unsigned>(s);}
Values defaults(){Values p{};for(unsigned i=0;i<p.size();i++)p[i]=parameters[i].initial;return p;}
std::vector<float> fixture(unsigned block,unsigned rate=48000,unsigned factor=4){
  Engine e;REQUIRE(e.prepare(rate,factor));e.setSeed(123);e.setPower(true);
  REQUIRE(e.setRoute(0,src(mod::Source::Lfo1),index(Param::filter_cutoff),src(mod::Source::Velocity),0));
  REQUIRE(e.setRoute(1,src(mod::Source::Osc3),index(Param::osc1_pitch),0,0));
  REQUIRE(e.setParameter(index(Param::matrix1_amount),.2f));REQUIRE(e.setParameter(index(Param::matrix2_amount),.05f));
  e.noteOn(48,100,17);e.midi(0xb0,1,100,1000);e.noteOff(48,rate/2);
  std::vector<float> result(rate);for(unsigned at=0;at<rate;){const auto n=std::min(block,rate-at);REQUIRE(e.render(n));std::copy_n(e.left(),n,result.data()+at);at+=n;}return result;
}
}
TEST_CASE("M3 musical normalization is accurate and native deterministic", "[modulation]"){
  double worst=0;
  for(unsigned i=0;i<parameters.size();i++)if(parameters[i].modulatable)for(unsigned j=0;j<=100;j++){
    const double n=j/100.0,v=mod::physical(i,n),back=mod::normalized(i,v);worst=std::max(worst,std::abs(n-back));
    REQUIRE(back==Catch::Approx(n).margin(1e-10));REQUIRE(v>=parameters[i].minimum);REQUIRE(v<=parameters[i].maximum+1e-6);
  }
  INFO("maximum normalized round-trip error="<<worst);REQUIRE(worst<1e-10);
}
TEST_CASE("M3 modulation caching preserves every value through automation and route changes", "[modulation]"){
  for(unsigned rate:{44100u,48000u,96000u,192000u}){
    auto p=defaults();p[index(Param::matrix1_amount)]=.3;p[index(Param::matrix2_amount)]=.07;
    mod::Plan plan;REQUIRE(plan.setRoute(0,src(mod::Source::Lfo1),index(Param::filter_cutoff),0,0));
    REQUIRE(plan.setRoute(1,src(mod::Source::Osc3),index(Param::osc1_pitch),0,0));
    REQUIRE(plan.setMacro(0,0,index(Param::filter_drive),.1,.8,.1));
    mod::VoiceMod cached,reference;cached.prepare(rate,0);reference.prepare(rate,0);
    cached.noteOn(p,true);reference.noteOn(p,true);std::array<mod::Lfo,2> global{};std::uint64_t epoch=1;
    for(unsigned n=0;n<8192;n++){
      if(n>=1024&&n<2048){p[index(Param::filter_cutoff)]=100+10*(n-1024);p[index(Param::macro1_value)]=(n-1024)/1024.0;++epoch;}
      if(n==2500){REQUIRE(plan.setRoute(0,src(mod::Source::Lfo2),index(Param::voice_pan),0,2));cached.invalidate();}
      if(n==4000){REQUIRE(plan.setRoute(1,0,mod::noDestination,0,0));cached.invalidate();}
      if(n==5000){p=defaults();++epoch;cached.noteOn(p,true);reference.noteOn(p,true);}
      if(n>=6000&&n<6100){cached.idle(p,global);reference.idle(p,global);continue;}
      cached.frame(p,plan,global,epoch);reference.frame(p,plan,global);
      REQUIRE(cached.effective==reference.effective);REQUIRE(cached.sources==reference.sources);
      if(plan.audio)for(unsigned sub=0;sub<4;sub++){
        const double sample=std::sin((n*4+sub)*.17);cached.audio(p,plan,sample,0);reference.audio(p,plan,sample,0);
        REQUIRE(cached.effective==reference.effective);
      }
      for(unsigned i=0;i<2;i++)global[i].advance(mod::lfoFrequency(mod::settings(p,i),p)/rate);
    }
  }
}
TEST_CASE("M3 LFO rates include all meter-aware dotted and triplet divisions", "[modulation]"){
  for(unsigned meter:{3u,4u,7u})for(unsigned denominator:{4u,8u})for(unsigned division=0;division<30;division++){
    mod::LfoSettings s;s.sync=true;s.division=division;
    const double q=division/3<4?(8u>>(division/3))*meter*4.0/denominator:mod::divisionQuarters[division/3];
    const double length=q*(division%3==1?1.5:division%3==2?2.0/3:1);
    REQUIRE(mod::frequency(s,137,meter,denominator)==Catch::Approx(137/(60*length)).epsilon(1e-14));
  }
  for(double rate:{44100.,48000.,96000.,192000.})for(double hz:{.01,1.,50.}){
    mod::Lfo l;l.seed(123);const unsigned frames=static_cast<unsigned>(rate*2);
    for(unsigned n=0;n<frames;n++)l.advance(hz/rate);
    const double expected=dsp::wrap(frames*hz/rate),distance=std::abs(l.phase()-expected);
    REQUIRE(std::min(distance,1-distance)<1e-9);
  }
}
TEST_CASE("M3 all LFO shapes are seeded bounded and smooth random stays continuous with phase", "[modulation]"){
  for(unsigned shape=0;shape<7;shape++)for(bool bipolar:{false,true}){
    mod::Lfo a,b;a.seed(123);b.seed(123);mod::LfoSettings s;s.shape=shape;s.bipolar=bipolar;s.phase=.37;
    double previous=a.value(s),maxStep=0;
    for(unsigned n=0;n<192000;n++){const double value=a.value(s);REQUIRE(value==b.value(s));REQUIRE(value>=(bipolar?-1:0));REQUIRE(value<=1);maxStep=std::max(maxStep,std::abs(value-previous));previous=value;a.advance(13.7/48000);b.advance(13.7/48000);}
    if(shape==6)REQUIRE(maxStep<.001);
  }
}
TEST_CASE("M3 Mod Env loops and releases at all rates", "[modulation]"){
  for(unsigned rate:{44100u,48000u,96000u,192000u}){
    mod::ModEnvelope e;e.prepare(rate);e.configure(.01,.02,.5,.03,1,true);e.noteOn(true);unsigned peaks=0;double previous=0;
    for(unsigned n=0;n<rate;n++){const double v=e.tick();if(v==1&&previous<1)++peaks;REQUIRE(v>=0);REQUIRE(v<=1);previous=v;}
    REQUIRE(peaks>=16);REQUIRE(peaks<=18);e.noteOff();for(unsigned n=0;n<rate/20;n++)e.tick();REQUIRE(e.value()==0);
  }
}
TEST_CASE("M3 sixteen slots curves via and every implemented destination are usable", "[modulation]"){
  mod::Plan plan;for(unsigned i=0;i<mod::slots;i++)REQUIRE(plan.setRoute(i,src(mod::Source::Constant),index(Param::filter_cutoff),0,i%4));
  REQUIRE(plan.destinationCount==1);REQUIRE(plan.active);REQUIRE(plan.assign(src(mod::Source::Lfo1),index(Param::filter_cutoff))==-1);
  REQUIRE_FALSE(plan.setRoute(16,1,1,0,0));REQUIRE_FALSE(plan.setRoute(0,999,1,0,0));REQUIRE_FALSE(plan.setRoute(0,1,index(Param::voice_mode),0,0));
  mod::Sources s{};s[src(mod::Source::Lfo1)]=-.5;s[src(mod::Source::Wheel)]=.25;
  for(unsigned shape=0;shape<4;shape++){const mod::Route r{src(mod::Source::Lfo1),index(Param::filter_cutoff),src(mod::Source::Wheel),shape};const double expected=shape==1?-.25:shape==2?-std::sqrt(.5):-.5;REQUIRE(mod::contribution(r,s,.8)==Catch::Approx(expected*.2));}
  auto p=defaults();p[index(Param::matrix1_amount)]=.1;std::array<mod::Lfo,2> global{};
  for(unsigned d=0;d<parameters.size();d++)if(parameters[d].modulatable){mod::Plan one;one.setRoute(0,src(mod::Source::Constant),d,0,0);mod::VoiceMod voice;voice.prepare(48000,0);voice.noteOn(p,true);for(unsigned n=0;n<32;n++)voice.frame(p,one,global);REQUIRE(voice.effective[d]==Catch::Approx(mod::physical(d,mod::normalized(d,p[d])+.1*parameters[d].modSpan)).margin(1e-7));}
}
TEST_CASE("M3 macros have eight ranged targets each and UTF-8 labels are validated", "[modulation]"){
  Engine e;REQUIRE(e.prepare(48000));for(unsigned m=0;m<4;m++)for(unsigned t=0;t<8;t++)REQUIRE(e.setMacroTarget(m,t,index(Param::filter_cutoff),100,1000));
  REQUIRE_FALSE(e.assignMacro(0,index(Param::amp_level)));REQUIRE_FALSE(e.setMacroTarget(4,0,1,0,1));
  REQUIRE(e.setMacroLabel(0,"GROWL",5));REQUIRE(e.setMacroLabel(1,"\xc3\x89" "CHO",5));REQUIRE_FALSE(e.setMacroLabel(0,"bad\nlabel",9));REQUIRE_FALSE(e.setMacroLabel(0,"abcdefghijklmnopq",17));REQUIRE_FALSE(e.setMacroLabel(0,"\xc0\x80",2));
  Engine one;one.prepare(48000);one.setMacroTarget(0,0,index(Param::filter_cutoff),100,1000);one.setParameter(index(Param::macro1_value),1);one.noteOn(48,100);advance(one,1024);REQUIRE(one.modulationValue(index(Param::filter_cutoff))==Catch::Approx(1000).margin(1e-6));
}
TEST_CASE("M3 MIDI learn ranges scope precedence persistence and invalid imports", "[modulation]"){
  Engine e;e.prepare(48000);REQUIRE(e.learn(index(Param::filter_cutoff),false,true,.2,.8));e.midi(0xb2,20,127);advance(e,1024);REQUIRE_FALSE(e.midiLearn().armed());REQUIRE(e.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.8)).epsilon(1e-6));
  REQUIRE(e.learn(index(Param::filter_cutoff),true,false,.1,.3));e.midi(0xb2,20,127);advance(e,1024);REQUIRE(e.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.3)).epsilon(1e-6));
  std::array<char,mod::stateBytes> state{};const auto bytes=e.exportMappings(state.data(),state.size());REQUIRE(bytes>0);Engine restored;restored.prepare(48000);REQUIRE(restored.importMappings({state.data(),bytes}));restored.midi(0xb2,20,0);advance(restored,1024);REQUIRE(restored.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.1)).epsilon(1e-6));
  REQUIRE_FALSE(restored.importMappings("NATURA-MIDI-9\n"));REQUIRE_FALSE(restored.importMappings("NATURA-MIDI-1\nunknown 1 10 0 0 0\n"));restored.midi(0xb2,20,127);advance(restored,1024);REQUIRE(restored.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.3)).epsilon(1e-6));
  e.loadBasicPatch(1);advance(e,1024);e.midi(0xb2,20,127);advance(e,1024);REQUIRE(e.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.8)).epsilon(1e-6));
}
TEST_CASE("M3 expression sources preserve release velocity and random per note", "[modulation]"){
  Engine e;e.prepare(48000);e.setRoute(0,src(mod::Source::ReleaseVelocity),index(Param::filter_cutoff),0,0);e.setRoute(1,src(mod::Source::RandomNote),index(Param::voice_pan),0,0);e.midi(0x90,60,100);advance(e,1024);const double random=e.modulationSource(src(mod::Source::RandomNote));REQUIRE(random>=0);REQUIRE(random<1);
  e.midi(0xb0,64,127);e.midi(0x80,60,96);advance(e,128);REQUIRE(e.voiceLevel()>0);REQUIRE(e.modulationSource(src(mod::Source::ReleaseVelocity))==Catch::Approx(96/127.0));REQUIRE(e.modulationSource(src(mod::Source::RandomNote))==random);
}
TEST_CASE("M3 audio-rate routing is block independent at every supported rate", "[modulation]"){
  for(unsigned rate:{44100u,48000u,96000u,192000u}){const auto reference=fixture(128,rate);for(unsigned block:{1u,17u,4096u})REQUIRE(fixture(block,rate)==reference);}
}
TEST_CASE("M3 key triggers fade and shared phase behave per voice", "[modulation]"){
  auto p=defaults();p[index(Param::lfo1_rate)]=1;p[index(Param::lfo1_trigger)]=1;p[index(Param::lfo1_fade)]=.1;
  mod::Plan plan;plan.setRoute(0,src(mod::Source::Lfo1),index(Param::filter_cutoff),0,0);
  std::array<mod::Lfo,2> global{};mod::VoiceMod voice;voice.prepare(48000,0);voice.noteOn(p,true);
  for(unsigned n=0;n<1200;n++)voice.frame(p,plan,global);
  REQUIRE(std::abs(voice.sources[src(mod::Source::Lfo1)])<.25);
  voice.noteOn(p,true);voice.frame(p,plan,global);REQUIRE(voice.sources[src(mod::Source::Lfo1)]==0);
  p[index(Param::lfo1_trigger)]=2;p[index(Param::lfo1_fade)]=0;mod::VoiceMod another;another.prepare(48000,7);another.noteOn(p,true);voice.noteOn(p,true);
  for(unsigned n=0;n<1000;n++){global[0].advance(1.0/48000);voice.frame(p,plan,global);another.frame(p,plan,global);REQUIRE(voice.sources[src(mod::Source::Lfo1)]==another.sources[src(mod::Source::Lfo1)]);}
}
TEST_CASE("M3 moving PWM boundaries receive band-limited edge correction", "[modulation]"){
  dsp::Oscillator corrected,plain;corrected.reset(.5);plain.reset(.5);
  auto low=dsp::Oscillator::Shape::from(3,.49,.05,.95),high=dsp::Oscillator::Shape::from(3,.51,.05,.95);low.analog(0,0);high.analog(0,0);
  for(unsigned n=0;n<8;n++){corrected.tickMoving(0,low);plain.tick(0,low);}
  double smoothStep=0,plainStep=0,lastSmooth=0,lastPlain=0;
  for(unsigned n=0;n<12;n++){const double a=corrected.tickMoving(0,high),b=plain.tick(0,high);if(n){smoothStep=std::max(smoothStep,std::abs(a-lastSmooth));plainStep=std::max(plainStep,std::abs(b-lastPlain));}lastSmooth=a;lastPlain=b;}
  std::cout<<"M3 PWM correctedStep="<<smoothStep<<" rawStep="<<plainStep<<'\n';REQUIRE(smoothStep<plainStep*.8);
}
TEST_CASE("M3 route macro wheel and LFO transitions meet the click residual limit", "[modulation]"){
  double worst=-300;
  for(unsigned scenario=0;scenario<4;scenario++){
    Engine e;e.prepare(48000);e.loadBasicPatch(4);e.setParameter(index(Param::filter_cutoff),500);e.setPower(true);e.noteOn(48,100,4800);e.noteOff(48,33600);
    std::vector<double> audio(48000);
    for(unsigned n=0;n<audio.size();n++){
      if(n==12000){if(scenario==0)e.assignModulation(src(mod::Source::Lfo1),index(Param::filter_cutoff));if(scenario==1){e.assignMacro(0,index(Param::filter_cutoff));e.setParameter(index(Param::macro1_value),1);}if(scenario==2){e.setParameter(index(Param::controllers_osc),1);e.setParameter(index(Param::controllers_pitchdepth),.1f);e.setParameter(index(Param::osc3_range),5);e.setParameter(index(Param::osc3_lowrate),4);e.midi(0xb0,1,127);}if(scenario==3){e.assignModulation(src(mod::Source::Lfo1),index(Param::osc1_pitch));e.setParameter(index(Param::matrix1_amount),.05f);}}
      if(n==24000&&scenario==3){e.setParameter(index(Param::lfo1_shape),4);e.setParameter(index(Param::lfo1_phase),.5f);}
      if(n==24000&&scenario==0)e.setRoute(0,0,mod::noDestination,0,0);
      e.render(1);audio[n]=e.left()[0];
    }
    const double db=20*std::log10(measurement::highpassPeak(audio));worst=std::max(worst,db);std::cout<<"M3 CLICK scenario="<<scenario<<" highpassDbFS="<<db<<'\n';REQUIRE(db<-50);
  }
  std::cout<<"M3 CLICK worstDbFS="<<worst<<'\n';
}
TEST_CASE("M3 queued patch changes retain routing and parameter edits", "[modulation]"){
  Engine e;e.prepare(48000);e.setPower(true);e.noteOn(48,100);e.loadBasicPatch(1);e.loadBasicPatch(12);e.setParameter(index(Param::filter_cutoff),2222);e.setRoute(15,src(mod::Source::Constant),index(Param::voice_pan),0,0);advance(e,2048);REQUIRE(e.patch()==12);REQUIRE(e.target(index(Param::filter_cutoff))==2222);REQUIRE(e.modulation().routes[15].source==src(mod::Source::Constant));
}
TEST_CASE("M3 randomized audio-rate matrix and feedback remain stable for sixty seconds per rate", "[modulation][stability]"){
  for(unsigned rate:{44100u,48000u,96000u,192000u}){
    Engine e;e.prepare(rate);e.loadBasicPatch(12);e.setSeed(123);e.setPower(true);e.setParameter(index(Param::master_limiter),0);e.setParameter(index(Param::master_volume),.12f);e.setParameter(index(Param::mixer_fifth_enabled),1);
    e.setRoute(2,src(mod::Source::Osc3),index(Param::filter_cutoff),0,0);e.setRoute(3,src(mod::Source::Noise),index(Param::osc1_pitch),0,0);e.setRoute(4,src(mod::Source::ModEnv),index(Param::filter2_cutoff),0,0);e.setParameter(index(Param::matrix3_amount),.04f);e.setParameter(index(Param::matrix4_amount),.01f);e.setParameter(index(Param::matrix5_amount),.1f);e.setParameter(index(Param::modenv_loop),1);e.holdFixture();
    std::uint32_t random=123;double peak=0,sum=0;std::uint64_t count=0;
    for(unsigned at=0;at<rate*60;){const auto n=std::min(128u,rate*60-at);if((at&2047)==0){const double u=randomStep(random)/4294967296.0;e.setParameter(index(Param::filter_cutoff),static_cast<float>(100+dsp::exp2(u*7)*50));e.setParameter(index(Param::filter_emphasis),static_cast<float>(u*8));e.setParameter(index(Param::mixer_fifth),static_cast<float>(u*8));e.setParameter(index(Param::filter2_routing),static_cast<float>(u*2));}
      REQUIRE(e.render(n));for(unsigned i=0;i<n;i++){REQUIRE(std::isfinite(e.left()[i]));REQUIRE(std::isfinite(e.right()[i]));peak=std::max(peak,static_cast<double>(std::max(std::abs(e.left()[i]),std::abs(e.right()[i]))));if(at+i>=rate){sum+=e.left()[i];++count;}}at+=n;
    }
    std::cout<<"M3 STABILITY rate="<<rate<<" peak="<<peak<<" preLimiterPeak="<<e.preLimiterPeak()<<" meanDC="<<sum/count<<'\n';REQUIRE(e.preLimiterPeak()<=3.981071705535);REQUIRE(std::abs(sum/count)<.01);REQUIRE(e.eventErrors()==0);
  }
}

TEST_CASE("M3 per-preset learn overrides a global controller even with a different CC", "[modulation]"){
  Engine e;e.prepare(48000);e.learn(index(Param::filter_cutoff),false,true,.2,.8);e.midi(0xb0,74,127);advance(e,1024);
  e.learn(index(Param::filter_cutoff),true,true,.1,.3);e.midi(0xb0,21,127);advance(e,1024);const double value=e.target(index(Param::filter_cutoff));e.midi(0xb0,74,0);advance(e,1024);REQUIRE(e.target(index(Param::filter_cutoff))==value);
  REQUIRE(e.setMappingRange(1,.3,.6));e.midi(0xb0,21,127);advance(e,1024);REQUIRE(e.target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.6)).epsilon(1e-6));
}

TEST_CASE("M3 wheel follows MIDI channels and MPE managers with smoothed depth", "[modulation]"){
  Engine e;e.prepare(48000);e.setParameter(index(Param::voice_mode),2);e.setRoute(0,src(mod::Source::Wheel),index(Param::filter_cutoff),0,0);e.midi(0x91,60,100);e.midi(0xb1,1,127);advance(e,1024);REQUIRE(e.modulationSource(src(mod::Source::Wheel))==1);
  e.midi(0x92,64,100);advance(e,1024);REQUIRE(e.modulationSource(src(mod::Source::Wheel))==0);e.midi(0xb2,1,64);advance(e,1024);REQUIRE(e.modulationSource(src(mod::Source::Wheel))==Catch::Approx(64/127.0));
  Engine mpe;mpe.prepare(48000);mpe.loadBasicPatch(11);mpe.setRoute(0,src(mod::Source::Wheel),index(Param::filter_cutoff),0,0);mpe.midi(0x92,60,100);mpe.midi(0xb0,1,100);advance(mpe,1024);REQUIRE(mpe.modulationSource(src(mod::Source::Wheel))==Catch::Approx(100/127.0));mpe.midi(0xb2,1,0);advance(mpe,1024);REQUIRE(mpe.modulationSource(src(mod::Source::Wheel))==Catch::Approx(100/127.0));
}
TEST_CASE("M3 audio sources update destinations within a base-rate frame", "[modulation]"){
  auto p=defaults();p[index(Param::matrix1_amount)]=.1;p[index(Param::matrix2_amount)]=.1;
  mod::Plan plan;plan.setRoute(0,src(mod::Source::Osc3),index(Param::filter_cutoff),0,0);plan.setRoute(1,src(mod::Source::Noise),index(Param::osc1_fm),0,0);REQUIRE(plan.audio);
  mod::VoiceMod voice;voice.prepare(48000,0);std::array<mod::Lfo,2> global{};voice.noteOn(p,true);voice.frame(p,plan,global);
  for(unsigned sub=0;sub<8;sub++){const double value=sub/4.0-1;voice.audio(p,plan,value,-value);REQUIRE(voice.effective[index(Param::filter_cutoff)]==Catch::Approx(mod::physical(index(Param::filter_cutoff),mod::normalized(index(Param::filter_cutoff),p[index(Param::filter_cutoff)])+.1*value)).epsilon(1e-10));REQUIRE(voice.effective[index(Param::osc1_fm)]==Catch::Approx(mod::physical(index(Param::osc1_fm),mod::normalized(index(Param::osc1_fm),p[index(Param::osc1_fm)])-.1*value)).margin(1e-10));}
}

TEST_CASE("M3 Constant offsets include the base value in the visual range", "[modulation]"){
  Engine e;e.prepare(48000);e.setRoute(0,src(mod::Source::Constant),index(Param::filter_cutoff),0,0);e.setParameter(index(Param::matrix1_amount),.1f);REQUIRE(e.modulationRange(index(Param::filter_cutoff),false)==e.target(index(Param::filter_cutoff)));REQUIRE(e.modulationRange(index(Param::filter_cutoff),true)>e.target(index(Param::filter_cutoff)));
}
TEST_CASE("M3 oscillator pitch modulation also tunes oscillator three in LO mode", "[modulation]"){
  auto p=defaults();p[index(Param::voice_dna)]=0;p[index(Param::osc3_range)]=5;p[index(Param::osc3_lowrate)]=10;
  MonoVoice voice;voice.prepare(48000);voice.noteOn(48,100,false,p);voice.beginFrame(p);REQUIRE(voice.oscillatorFrequency(2)==10);
  p[index(Param::osc3_pitch)]=12;voice.beginFrame(p);REQUIRE(voice.oscillatorFrequency(2)==Catch::Approx(20).epsilon(1e-12));
}
TEST_CASE("M3 free LFO and Mod Env continue while no destination is assigned", "[modulation]"){
  auto p=defaults();p[index(Param::lfo1_trigger)]=0;mod::VoiceMod voice;voice.prepare(48000,0);voice.noteOn(p,true);std::array<mod::Lfo,2> global{};
  for(unsigned n=0;n<12000;n++){global[0].advance(1.0/48000);global[1].advance(1.0/48000);voice.idle(p,global);}
  mod::Plan plan;plan.setRoute(0,src(mod::Source::Lfo1),index(Param::filter_cutoff),0,0);voice.frame(p,plan,global);REQUIRE(voice.sources[src(mod::Source::Lfo1)]>0.999999);REQUIRE(voice.sources[src(mod::Source::ModEnv)]==Catch::Approx(.5).margin(.001));
}

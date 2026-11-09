#include "fx/Rack.h"
#include "Engine.h"
#include "Spectrum.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
#include <iostream>
using namespace natura;
namespace { fx::Controls defaults(){fx::Controls p;for(unsigned i=0;i<p.size();i++)p[i]=parameters[i].initial;return p;} }
TEST_CASE("FX snapshot overlays preserve both independent history branches", "[effects]"){
  fx::Line<4096> shared,oldReference,newReference;
  for(unsigned frame=0;frame<1000;frame++){const double value=std::sin(frame*.03);fx::Access a{frame,0,0,false};shared.write(value,a);oldReference.write(value,a);newReference.write(value,a);}
  for(unsigned frame=1000;frame<2920;frame++){
    fx::Access old{frame,0,1000,true},now{frame,0,1000,false};
    for(double delay:{2.1,7.5,131.,1500.,3000.}){CHECK(shared.read(delay,old)==oldReference.read(delay,now));CHECK(shared.read(delay,now)==newReference.read(delay,now));}
    const double a=std::sin(frame*.07),b=std::cos(frame*.013);shared.write(a,old);oldReference.write(a,now);shared.write(b,now);newReference.write(b,now);
  }
}
TEST_CASE("An inactive FX rack is exact dry and fixed slots cannot move", "[effects]"){
  fx::Rack rack;REQUIRE(rack.prepare(48000));auto p=defaults();for(unsigned i=0;i<10000;i++){const double x=std::sin(i*.13);const auto y=rack.frame({x,-x},p,p,120);CHECK(y.left==x);CHECK(y.right==-x);}REQUIRE_FALSE(rack.move(5,0));REQUIRE_FALSE(rack.move(0,6));REQUIRE(rack.move(0,4));CHECK(rack.order()==std::array<unsigned,7>{1,2,3,4,0,5,6});CHECK(rack.storageBytes()<32*1024*1024);
}
TEST_CASE("Every FX character is finite and audible at every sample rate", "[effects]"){
  const std::array<unsigned,7> modes{4,3,3,3,3,1,1};const std::array<Param,5> modeParams{Param::fx_drive_mode,Param::fx_ensemble_mode,Param::fx_phaser_stages,Param::fx_delay_mode,Param::fx_reverb_mode};
  for(const unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned module=0;module<7;module++)for(unsigned mode=0;mode<modes[module];mode++){
    fx::Rack rack;REQUIRE(rack.prepare(rate));rack.setSeed(123);auto p=defaults();p[fx::enabledParameters[module]]=1;p[fx::mixParameters[module]]=100;if(module<5)p[index(modeParams[module])]=mode;rack.invalidate();double peak=0,energy=0;
    for(unsigned frame=0;frame<rate/2;frame++){const double input=frame<rate/4?.2*std::sin(2*dsp::pi*330*frame/rate):0;const auto y=rack.frame({input,input*.8},p,p,120);REQUIRE(std::isfinite(y.left));REQUIRE(std::isfinite(y.right));peak=std::max({peak,std::abs(y.left),std::abs(y.right)});energy+=y.left*y.left+y.right*y.right;}
    INFO("rate="<<rate<<" module="<<module<<" mode="<<mode);CHECK(peak<4);CHECK(energy>1e-8);
  }
}
TEST_CASE("Delay and reverb retain their tails when bypassed", "[effects][tails]"){
  for(unsigned module:{3u,4u}){
    fx::Rack rack;REQUIRE(rack.prepare(48000));auto p=defaults();p[fx::enabledParameters[module]]=1;p[fx::mixParameters[module]]=100;p[index(Param::fx_delay_mode)]=2;p[index(Param::fx_delay_time)]=375;rack.invalidate();double tail=0,peak=0;
    for(unsigned frame=0;frame<144000;frame++){
      if(frame==7200){p[fx::enabledParameters[module]]=0;rack.invalidate();}
      const double input=frame<4800?.25*std::sin(2*dsp::pi*220*frame/48000):0;const auto y=rack.frame({input,input},p,p,120);if(frame>12000){tail+=y.left*y.left+y.right*y.right;peak=std::max({peak,std::abs(y.left),std::abs(y.right)});}
    }
    std::cout<<"FX_TAIL module="<<module<<" energy="<<tail<<" peak="<<peak<<"\n";CHECK(tail>1e-7);CHECK(peak<2);
  }
}
TEST_CASE("Digital delay retiming uses two stationary heads", "[effects][timing]"){
  fx::Rack rack;REQUIRE(rack.prepare(48000));auto p=defaults();p[index(Param::fx_delay_enabled)]=1;p[index(Param::fx_delay_mode)]=2;p[index(Param::fx_delay_mix)]=100;p[index(Param::fx_delay_time)]=100;p[index(Param::fx_delay_feedback)]=0;p[index(Param::fx_delay_duck)]=0;rack.invalidate();std::vector<double> audio(48000);
  for(unsigned frame=0;frame<audio.size();frame++){if(frame==24000){p[index(Param::fx_delay_time)]=250.25;rack.invalidate();}const double input=.1*std::min(1.0,frame/960.0)*std::sin(2*dsp::pi*1000*frame/48000);audio[frame]=rack.frame({input,input},p,p,120).left;}
  const double residual=20*std::log10(measurement::highpassPeak(audio));std::cout<<"FX_RETIME residualDb="<<residual<<"\n";CHECK(residual<-50);
}

TEST_CASE("Bypassing a silent-input delay or reverb preserves the exact tail", "[effects][tails]"){
  for(unsigned module:{3u,4u}){
    fx::Rack reference,changed;REQUIRE(reference.prepare(48000));REQUIRE(changed.prepare(48000));reference.setSeed(123);changed.setSeed(123);auto a=defaults(),b=a;a[fx::enabledParameters[module]]=b[fx::enabledParameters[module]]=1;a[fx::mixParameters[module]]=b[fx::mixParameters[module]]=100;reference.invalidate();changed.invalidate();double difference=0;
    for(unsigned n=0;n<96000;n++){if(n==7200){b[fx::enabledParameters[module]]=0;changed.invalidate();}const double x=n<4800?.2*std::sin(2*dsp::pi*220*n/48000):0;const auto y=reference.frame({x,x},a,a,120),z=changed.frame({x,x},b,b,120);if(n>=7200)difference=std::max({difference,std::abs(y.left-z.left),std::abs(y.right-z.right)});}
    std::cout<<"FX_EXACT_TAIL module="<<module<<" maxDifference="<<difference<<"\n";CHECK(difference==0);
  }
}
TEST_CASE("Full rack bypass preserves the downstream tail chain exactly", "[effects][tails]"){
  fx::Rack reference,changed;REQUIRE(reference.prepare(48000));REQUIRE(changed.prepare(48000));auto a=defaults(),b=a;
  for(unsigned m=0;m<7;m++)a[fx::enabledParameters[m]]=b[fx::enabledParameters[m]]=1;
  a[index(Param::fx_reverb_mode)]=b[index(Param::fx_reverb_mode)]=2;reference.invalidate();changed.invalidate();double difference=0,energy=0;
  for(unsigned n=0;n<144000;n++){if(n==12000){b[index(Param::fx_bypass)]=1;changed.invalidate();}const double x=n<4800?.2*std::sin(2*dsp::pi*220*n/48000):0;const auto y=reference.frame({x,x},a,a,120),z=changed.frame({x,x},b,b,120);if(n>=12000){difference=std::max({difference,std::abs(y.left-z.left),std::abs(y.right-z.right)});energy+=z.left*z.left+z.right*z.right;}}
  std::cout<<"FX_CHAIN_TAIL maxDifference="<<difference<<" energy="<<energy<<"\n";CHECK(difference==0);CHECK(energy>1e-6);
}
TEST_CASE("Rack switches, modes, order and tempo are click free", "[effects][clicks]"){
  for(const unsigned rate:{44100u,48000u,96000u,192000u}){
    fx::Rack rack;REQUIRE(rack.prepare(rate));auto p=defaults();double worst=0;std::vector<double> audio(rate*3);
    for(unsigned n=0;n<audio.size();n++){
      if(n==rate/4){for(const auto id:fx::enabledParameters)p[id]=1;rack.invalidate();}
      if(n==rate/2){p[index(Param::fx_drive_mode)]=3;p[index(Param::fx_reverb_mode)]=2;rack.invalidate();}
      if(n==rate*3/4)REQUIRE(rack.move(0,4));
      if(n==rate){p[index(Param::fx_bypass)]=1;rack.invalidate();}
      if(n==rate*5/4){p[index(Param::fx_bypass)]=0;rack.invalidate();}
      if(n==rate*3/2){p[index(Param::fx_delay_mode)]=2;p[index(Param::fx_delay_sync)]=1;p[index(Param::fx_phaser_sync)]=1;rack.invalidate();}
      if(n==rate*7/4){p[index(Param::fx_delay_enabled)]=0;p[index(Param::fx_reverb_enabled)]=0;rack.invalidate();}
      if(n==rate*9/4)rack.defaultOrder();
      const double x=.015*std::min(1.0,n/(rate*.02))*std::sin(2*dsp::pi*1000*n/rate);audio[n]=rack.frame({x,-x},p,p,n<rate*2?120:174).left;
    }
    worst=20*std::log10(measurement::highpassPeak(audio,8000,rate));std::cout<<"FX_SWITCH rate="<<rate<<" residualDb="<<worst<<"\n";CHECK(worst<-50);
  }
}
TEST_CASE("Delay above unity remains bounded during sustained self oscillation", "[effects][feedback]"){
  for(const unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned mode=0;mode<3;mode++){
    fx::Rack rack;REQUIRE(rack.prepare(rate));auto p=defaults();p[index(Param::fx_delay_enabled)]=1;p[index(Param::fx_delay_mix)]=100;p[index(Param::fx_delay_mode)]=mode;p[index(Param::fx_delay_time)]=5;p[index(Param::fx_delay_feedback)]=115;p[index(Param::fx_delay_highpass)]=10;p[index(Param::fx_delay_lowpass)]=20000;p[index(Param::fx_delay_duck)]=0;rack.invalidate();double peak=0,late=0;
    for(unsigned n=0;n<rate*10;n++){const auto y=rack.frame({n<rate/10?.5:0,n<rate/10?.3:0},p,p,120);REQUIRE(std::isfinite(y.left));REQUIRE(std::isfinite(y.right));peak=std::max({peak,std::abs(y.left),std::abs(y.right)});if(n>rate*9)late+=y.left*y.left+y.right*y.right;}
    std::cout<<"FX_OSC rate="<<rate<<" mode="<<mode<<" peak="<<peak<<" lateEnergy="<<late<<"\n";CHECK(peak<2.01);CHECK(late>1e-8);
  }
}
TEST_CASE("EQ and linked compression meet their static transfer settings", "[effects][response]"){
  auto p=defaults();
  for(const auto [frequency,parameter,gain]:std::array<std::tuple<double,Param,double>,3>{{{50,Param::fx_eq_low,6},{1000,Param::fx_eq_mid,-9},{14000,Param::fx_eq_high,6}}}){
    fx::Eq dry,shaped;dry.configure(p,48000);auto changed=p;changed[index(parameter)]=gain;shaped.configure(changed,48000);double a=0,b=0;
    for(unsigned n=0;n<48000;n++){const double x=.1*std::sin(2*dsp::pi*frequency*n/48000),y=dry.tick({x,x}).left,z=shaped.tick({x,x}).left;if(n>24000){a+=y*y;b+=z*z;}}
    const double measured=10*std::log10(b/a);std::cout<<"FX_EQ frequency="<<frequency<<" gainDb="<<measured<<"\n";CHECK(measured==Catch::Approx(gain).margin(.3));
  }
  p[index(Param::fx_comp_threshold)]=-20;p[index(Param::fx_comp_ratio)]=4;p[index(Param::fx_comp_makeup)]=0;fx::Comp compressor;compressor.configure(p,48000);fx::Stereo out{};
  for(unsigned n=0;n<96000;n++)out=compressor.tick({.5,.1});
  const double expected=fx::dbGain(-20+(fx::decibels(.5)+20)/4);std::cout<<"FX_COMP output="<<out.left<<" expected="<<expected<<"\n";CHECK(out.left==Catch::Approx(expected).margin(.00002));CHECK(out.right/out.left==Catch::Approx(.2).margin(1e-12));
}
TEST_CASE("Drive autogain matches sustained input energy across characters", "[effects][response]"){
  auto p=defaults();p[index(Param::fx_drive_amount)]=18;
  for(unsigned mode=0;mode<4;mode++){
    fx::Drive drive;drive.configure(p,48000);double input=0,output=0;
    for(unsigned n=0;n<96000;n++){const double x=.2*std::sin(2*dsp::pi*220*n/48000),y=drive.tick({x,x},mode,48000).left;if(n>48000){input+=x*x;output+=y*y;}}
    const double gain=10*std::log10(output/input);std::cout<<"FX_DRIVE mode="<<mode<<" gainDb="<<gain<<"\n";CHECK(std::abs(gain)<.5);
  }
}
TEST_CASE("Spring, Plate and Hall release stable decaying stereo energy", "[effects][decay]"){
  for(unsigned mode=0;mode<3;mode++){
    fx::Rack rack;REQUIRE(rack.prepare(48000));auto p=defaults();p[index(Param::fx_reverb_enabled)]=1;p[index(Param::fx_reverb_mix)]=100;p[index(Param::fx_reverb_mode)]=mode;p[index(Param::fx_reverb_decay)]=2.5;p[index(Param::fx_reverb_damping)]=0;rack.invalidate();double early=0,late=0,side=0;
    for(unsigned n=0;n<240000;n++){const auto y=rack.frame({n==4800?.05:0,0},p,p,120);if(n>24000&&n<48000)early+=y.left*y.left+y.right*y.right;if(n>168000&&n<192000)late+=y.left*y.left+y.right*y.right;side+=(y.left-y.right)*(y.left-y.right);}
    const double decay=10*std::log10(late/early);std::cout<<"FX_DECAY mode="<<mode<<" threeSecondDropDb="<<decay<<" stereoEnergy="<<side<<"\n";CHECK(early>1e-10);CHECK(decay<-45);CHECK(decay>-120);CHECK(side>1e-8);
  }
}
TEST_CASE("FX fixtures remain deterministic across render block boundaries", "[effects][determinism]"){
  const auto render=[](unsigned fixture,unsigned block){Engine engine;CHECK(engine.prepare(48000));CHECK(engine.loadEffectFixture(fixture));engine.setSeed(123);engine.setPower(true);CHECK(engine.transport(Engine::Transport::Restart));std::vector<float> audio(96000);for(unsigned n=0;n<48000;){const auto count=std::min(block,48000-n);CHECK(engine.render(count));std::copy_n(engine.left(),count,audio.data()+n);std::copy_n(engine.right(),count,audio.data()+48000+n);n+=count;}CHECK(engine.eventErrors()==0);return audio;};
  for(unsigned fixture=0;fixture<10;fixture++){const auto a=render(fixture,128);for(const unsigned block:{1u,17u,64u,512u,4096u})CHECK(render(fixture,block)==a);}
}
TEST_CASE("Engine FX switching, panic and POWER meet the sine click limit", "[effects][engine-clicks]"){
  for(const bool constantSource:{false,true})for(const unsigned rate:{44100u,48000u,96000u,192000u}){
    Engine engine;REQUIRE(engine.prepare(rate));engine.setParameter(index(Param::test_enabled),1);engine.setParameter(index(Param::test_frequency),1000);engine.setParameter(index(Param::master_volume),.02);engine.setPower(true);std::vector<double> audio(rate*3);
    for(unsigned n=0;n<audio.size();n++){
      if(n==rate/4)for(const auto p:fx::enabledParameters)engine.setParameter(p,1);
      if(n==rate/2)engine.moveEffect(0,4);
      if(n==rate*3/4)engine.setParameter(index(Param::fx_bypass),1);
      if(n==rate)engine.setParameter(index(Param::fx_bypass),0);
      if(n==rate*5/4)engine.setParameter(index(Param::fx_reverb_mode),2);
      // Keep the diagnostic sine and its level constant: this isolates FX patch
      // replacement from the unrelated factory patch master-volume change.
      if(n==rate*3/2){engine.loadBasicPatch(0);if(constantSource){engine.setParameter(index(Param::master_volume),.02);engine.setParameter(index(Param::test_enabled),1);engine.setParameter(index(Param::test_frequency),1000);}}
      if(n==rate*7/4)engine.allNotesOff();
      if(n==rate*2)engine.setPower(false);
      if(n==rate*5/2)engine.setPower(true);
      REQUIRE(engine.render(1));audio[n]=engine.left()[0];
    }
    std::size_t at=0;const double residual=20*std::log10(measurement::highpassPeak(audio,8000,rate,&at));std::cout<<"FX_ENGINE_SWITCH constantSource="<<constantSource<<" rate="<<rate<<" peakSeconds="<<double(at)/rate<<" residualDb="<<residual<<"\n";CHECK(residual<-50);
  }
}
TEST_CASE("Full FX extremes survive sixty seconds at every sample rate", "[effects][stability]"){
  for(const unsigned rate:{44100u,48000u,96000u,192000u}){
    Engine engine;REQUIRE(engine.prepare(rate));REQUIRE(engine.loadEffectFixture(9));engine.setSeed(123);engine.setPower(true);engine.transport(Engine::Transport::Restart);std::uint32_t seed=123;double peak=0,pre=0,sumL=0,sumR=0;unsigned count=0;
    for(unsigned n=0,block=0;n<rate*60;block++){
      if(block%97==0&&n<rate*58){for(unsigned i=fx::firstParameter+1;i<parameters.size();i++){bool enabled=false;for(const auto p:fx::enabledParameters)enabled|=p==i;if(enabled)continue;seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;const auto& p=parameters[i];engine.setParameter(i,static_cast<float>(seed%3==0?p.minimum:seed%3==1?p.maximum:p.initial));}if(block%194==0)engine.moveEffect((block/97)%5,(block/194+2)%5);}
      const unsigned frames=std::min(128u,rate*60-n);REQUIRE(engine.render(frames));for(unsigned j=0;j<frames;j++){const double l=engine.left()[j],r=engine.right()[j];REQUIRE(std::isfinite(l));REQUIRE(std::isfinite(r));peak=std::max({peak,std::abs(l),std::abs(r)});if(n+j>=rate*59){sumL+=l;sumR+=r;count++;}}pre=std::max(pre,engine.preLimiterPeak());n+=frames;
    }
    const double dc=std::max(std::abs(sumL),std::abs(sumR))/count;std::cout<<"FX_STABILITY rate="<<rate<<" peak="<<peak<<" preLimiter="<<pre<<" dc="<<dc<<" errors="<<engine.eventErrors()<<"\n";CHECK(peak<=.966051);CHECK(pre<4);CHECK(dc<.01);CHECK(engine.eventErrors()==0);
  }
}
TEST_CASE("Safety headroom includes oversampled interpolation peaks", "[effects][headroom]"){
  fx::Output output;output.prepare(48000);double peak=0;
  for(unsigned n=0;n<48000;n++){const double x=std::sin(n*.63)>0?3.4:-3.4;const auto y=output.tick({x,-x},1,1);REQUIRE(std::isfinite(y.left));REQUIRE(std::isfinite(y.right));peak=std::max({peak,std::abs(y.left),std::abs(y.right)});}
  std::cout<<"FX_INTERSAMPLE sourcePeak=3.4 measuredLimiterInput="<<output.peak()<<" outputPeak="<<peak<<"\n";CHECK(output.peak()>3.6);CHECK(output.peak()<=3.95);
}

TEST_CASE("Effects studies restore canonical order and reject invalid loads atomically", "[effects][fixtures]"){
  Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.moveEffect(0,4));const auto changed=engine.effects().order();REQUIRE_FALSE(engine.loadEffectFixture(10));CHECK(engine.effects().order()==changed);REQUIRE(engine.loadEffectFixture(9));CHECK(engine.effects().order()==std::array<unsigned,7>{0,1,2,3,4,5,6});for(const auto p:fx::enabledParameters)CHECK(engine.target(p)==1);
}
TEST_CASE("Entering Spring from Hall does not invent a hard transient", "[effects][spring]"){
  auto memory=std::make_unique<fx::Storage>();auto p=defaults();fx::Reverb reverb;reverb.configure(p,48000,2,3);
  for(unsigned n=0;n<48000;n++){const double x=std::sin(2*dsp::pi*1000*n/48000);reverb.tick({x,x},2,48000,*memory,{n,0,0,false});}
  reverb.configure(p,48000,0,3);double invented=0;
  for(unsigned n=48000;n<62400;n++){const double x=std::sin(2*dsp::pi*1000*n/48000);reverb.tick({x,x},0,48000,*memory,{n,0,0,false});invented=std::max(invented,reverb.kick);}
  CHECK(invented==0);
  fx::Reverb impulse;impulse.configure(p,48000,0,3);p[index(Param::fx_reverb_predelay)]=0;impulse.configure(p,48000,0,3);impulse.tick({.9,.9},0,48000,*memory,{100000,100000,0,false});CHECK(impulse.kick>.8);
}
TEST_CASE("Bypassed tails finish in their existing algorithm when a new mode is selected", "[effects][tails]"){
  for(unsigned module:{3u,4u})for(bool global:{false,true}){
    fx::Rack reference,changed;REQUIRE(reference.prepare(48000));REQUIRE(changed.prepare(48000));auto a=defaults(),b=a;const auto mode=module==3?Param::fx_delay_mode:Param::fx_reverb_mode;a[index(mode)]=b[index(mode)]=2;a[fx::enabledParameters[module]]=b[fx::enabledParameters[module]]=1;a[fx::mixParameters[module]]=b[fx::mixParameters[module]]=100;reference.invalidate();changed.invalidate();double difference=0;
    for(unsigned n=0;n<96000;n++){if(n==7200){b[global?index(Param::fx_bypass):fx::enabledParameters[module]]=global?1:0;b[index(mode)]=0;changed.invalidate();}const double x=n<4800?.2*std::sin(2*dsp::pi*220*n/48000):0;const auto y=reference.frame({x,x},a,a,120),z=changed.frame({x,x},b,b,120);if(n>=7200)difference=std::max({difference,std::abs(y.left-z.left),std::abs(y.right-z.right)});}
    std::cout<<"FX_TAIL_MODE module="<<module<<" global="<<global<<" maxDifference="<<difference<<"\n";CHECK(difference==0);
  }
}

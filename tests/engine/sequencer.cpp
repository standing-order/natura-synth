#include "seq/Arpeggiator.h"
#include "voice/MonoVoice.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
using namespace natura::seq;
namespace {
struct Hit {std::uint64_t frame;Event event;};
void active(Pattern& p,unsigned length=16){p.set(static_cast<unsigned>(PatternField::length),length);for(unsigned s=0;s<length;s++)p.steps[s].set(static_cast<unsigned>(StepField::on),1);}
std::vector<Hit> run(Sequencer& seq,Clock& clock,unsigned frames,double swing=50){std::vector<Hit> out;for(unsigned i=0;i<frames;i++){seq.tick(clock,swing,false,[&](Event e){out.push_back({i,e});});clock.tick();}return out;}
}
TEST_CASE("Integer sequencer clock has zero onset drift for ten minutes", "[sequencer][timing]"){
  for(unsigned rate:{44100u,48000u,96000u,192000u})for(double bpm:{60.,120.,174.}){
    Clock clock;clock.prepare(rate);clock.tempo(bpm);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0]);
    std::uint64_t onset=0,worst=0;for(std::uint64_t frame=0;frame<rate*600ull;frame++){
      seq.tick(clock,50,false,[&](Event e){if(e.kind!=Kind::On)return;const auto ideal=static_cast<std::uint64_t>(std::llround(onset*.25*rate*60/bpm));worst=std::max(worst,frame>ideal?frame-ideal:ideal-frame);++onset;});clock.tick();
    }
    INFO(rate<<" Hz "<<bpm<<" BPM; "<<onset<<" onsets; max error "<<worst);CHECK(worst==0);CHECK(onset==static_cast<unsigned>(bpm*10*4));CHECK(seq.errors()==0);
  }
}
TEST_CASE("Swing micro timing ratchets gates and ties land on their samples", "[sequencer][timing]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0],4);
  auto& p=seq.patterns[0];p.steps[1].set(static_cast<unsigned>(StepField::micro),-20);p.steps[2].set(static_cast<unsigned>(StepField::ratchet),4);p.steps[2].set(static_cast<unsigned>(StepField::gate),50);
  const auto events=run(seq,clock,24000,57);std::vector<unsigned> on,off;for(auto hit:events){if(hit.event.kind==Kind::On)on.push_back(hit.frame);if(hit.event.kind==Kind::Off)off.push_back(hit.frame);}
  REQUIRE(on==std::vector<unsigned>{0,5640,12000,13710,15420,17130,18840});CHECK(off[2]==12855);CHECK(seq.errors()==0);
  clock.play(true);seq.reset(0);for(auto& s:p.steps)s=Step{};active(p,2);p.steps[0].set(static_cast<unsigned>(StepField::tie),1);
  auto tied=run(seq,clock,12000);on.clear();off.clear();for(auto hit:tied){if(hit.event.kind==Kind::On)on.push_back(hit.frame);if(hit.event.kind==Kind::Off)off.push_back(hit.frame);}CHECK(on==std::vector<unsigned>{0});CHECK(off==std::vector<unsigned>{9900});
}
TEST_CASE("Probability and ratchets are seeded over ten thousand steps", "[sequencer]"){
  std::array<unsigned,2> counts{};std::array<std::uint64_t,2> hashes{};
  for(unsigned trial=0;trial<2;trial++){Clock clock;clock.prepare(44100);clock.tempo(300);clock.play(true);Sequencer seq;seq.prepare();seq.seed(42);active(seq.patterns[0],1);seq.patterns[0].set(static_cast<unsigned>(PatternField::division),0);seq.patterns[0].steps[0].set(static_cast<unsigned>(StepField::probability),50);seq.patterns[0].steps[0].set(static_cast<unsigned>(StepField::ratchet),4);
    for(unsigned frame=0;frame<11025000;frame++){seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::On){++counts[trial];hashes[trial]=hashes[trial]*1099511628211ull+frame;}});clock.tick();}CHECK(seq.errors()==0);
  }
  CHECK(counts[0]>=19200);CHECK(counts[0]<=20800);CHECK(counts[0]%4==0);CHECK(counts[0]==counts[1]);CHECK(hashes[0]==hashes[1]);
}
TEST_CASE("Tempo jumps and ramps preserve continuous musical position", "[sequencer][timing]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0]);std::uint64_t numerator=0,onsets=0;double previous=-1;
  for(unsigned frame=0;frame<480000;frame++){double bpm=frame<48000?120:frame<96000?174:60+std::floor((frame-96000)*.0005)*.1;clock.tempo(bpm);const auto increment=static_cast<unsigned>(std::llround(bpm*10));seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::On){CHECK(static_cast<double>(numerator)+increment*.5>=onsets*.25*28800000);CHECK(static_cast<double>(numerator)-increment*.5<=onsets*.25*28800000+2);++onsets;}});CHECK(clock.beat()>=previous);previous=clock.beat();clock.tick();numerator+=increment;}
  CHECK(onsets>50);CHECK(seq.errors()==0);
}
TEST_CASE("Queued patterns switch exactly on pattern bar beat and immediate boundaries", "[sequencer][timing]"){
  for(unsigned mode=0;mode<4;mode++){Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0]);active(seq.patterns[1]);
    for(unsigned i=0;i<7000;i++){seq.tick(clock,50,false,[](Event){});clock.tick();}REQUIRE(seq.select(1,mode,clock,4));unsigned switched=~0u;
    for(unsigned i=7000;i<100000;i++){seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::Pattern)switched=i;});clock.tick();}
    CHECK(switched==(mode<2?96000u:mode==2?24000u:7000u));CHECK(seq.selected()==1);CHECK(seq.errors()==0);
  }
}
TEST_CASE("Scales directions conditions locks and polymeter remain musical", "[sequencer]"){
  CHECK(snap(61,1,0)==60);CHECK(snap(61,1,2)==61);for(unsigned s=0;s<scaleCount;s++)for(int n=0;n<128;n++)CHECK(scaleMasks[s]&(1u<<(snap(n,s,0)%12)));
  CHECK(condition(1,0,false));CHECK_FALSE(condition(1,1,false));CHECK(condition(7,0,true));CHECK_FALSE(condition(7,0,false));CHECK(condition(8,0,false));
  Clock clock;clock.prepare(44100);clock.tempo(300);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0]);seq.settings(0,static_cast<unsigned>(PatternField::lane1Length),15);seq.settings(0,static_cast<unsigned>(PatternField::lane2Length),7);
  for(unsigned i=0;i<16;i++)REQUIRE(seq.lock(0,i,0,natura::index(natura::Param::filter_cutoff),100+i*50,true));
  unsigned locks=0,steps=0,alignments=0;for(unsigned frame=0;frame<44100*85u;frame++){seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::Lock){CHECK(e.value==100+(locks%16)*50);++locks;}if(e.kind==Kind::Step){CHECK(e.a==steps%16);if(steps&&e.a==0&&seq.lanePosition(0)==0&&seq.lanePosition(1)==0){CHECK(steps==1680);++alignments;}++steps;}});clock.tick();}
  CHECK(locks==steps);CHECK(alignments==1);CHECK(seq.errors()==0);
}
TEST_CASE("Arpeggiator modes chord memory latch and gate are deterministic", "[sequencer][arp]"){
  const std::array<std::vector<unsigned>,6> expected{{{60,64,67,60,64,67},{67,64,60,67,64,60},{60,64,67,64,60,64},{67,60,64,67,60,64},{},{60,64,67,60,64,67}}};
  for(unsigned mode=0;mode<6;mode++){
    Clock clock;clock.prepare(48000);clock.play(true);Arpeggiator arp;arp.prepare();natura::Values values;for(unsigned i=0;i<values.size();i++)values[i]=natura::parameters[i].initial;values[natura::index(natura::Param::arp_mode)]=mode;
    arp.note(67,91,0,false);arp.note(60,81,0,false);arp.note(64,71,0,false);std::vector<unsigned> notes;unsigned offs=0;
    for(unsigned i=0;i<36000;i++){arp.tick(clock,values,[&](Event e){if(e.kind==Kind::On)notes.push_back(e.a);else if(e.kind==Kind::Off)++offs;});clock.tick();}
    if(mode!=4){REQUIRE(notes.size()>=expected[mode].size());CHECK(std::equal(expected[mode].begin(),expected[mode].end(),notes.begin()));}else for(auto n:notes)CHECK((n==60||n==64||n==67));CHECK(offs>0);
    REQUIRE(arp.capture());CHECK(arp.chordCount()==3);CHECK(arp.chord(0)==0);CHECK(arp.chord(1)==4);CHECK(arp.chord(2)==7);
    arp.clear();arp.note(48,100,0,true);arp.note(48,0,0,true);values[natura::index(natura::Param::arp_latch)]=1;values[natura::index(natura::Param::arp_chordmemory)]=1;values[natura::index(natura::Param::arp_mode)]=5;arp.reset();clock.play(true);notes.clear();
    for(unsigned i=0;i<6000;i++){arp.tick(clock,values,[&](Event e){if(e.kind==Kind::On)notes.push_back(e.a);});clock.tick();}CHECK(notes==std::vector<unsigned>{48,52,55});
  }
}
TEST_CASE("Incoming MIDI clock acquires within two bars despite timestamp jitter", "[sequencer][midi-clock]"){
  for(double bpm:{20.,60.,92.,120.,174.,300.}){
    Clock clock;clock.prepare(48000);clock.play(true);unsigned pulse=0;double worst=0;const unsigned frames=static_cast<unsigned>(48000*60/bpm*12);
    for(unsigned frame=0;frame<frames;frame++){
      const auto pulseFrame=static_cast<unsigned>(std::llround(pulse*48000*60/(bpm*24)+(pulse%2?24:0)));
      if(frame==pulseFrame){clock.pulse(frame);++pulse;}
      if(clock.beat()>=8)worst=std::max(worst,std::abs(clock.tempo()-bpm)/bpm*100);
      clock.tick();
    }
    INFO(bpm<<" BPM maximum error after two bars "<<worst<<" percent");CHECK(worst<=.5);CHECK(clock.lockedTempo()==Catch::Approx(bpm).epsilon(.005));
    clock.seek(32);CHECK(clock.beat()==8);clock.stop();auto beat=clock.beat();clock.tick();CHECK(clock.beat()==beat);clock.play();clock.tick();CHECK(clock.beat()>beat);
  }
}

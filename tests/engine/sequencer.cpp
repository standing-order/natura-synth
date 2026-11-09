#include "seq/Arpeggiator.h"
#include "Engine.h"
#include "seq/MidiFile.h"
#include "seq/ClockMapper.h"
#include "patch/BasicPatches.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <vector>
#include <iostream>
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
    std::cout<<"CLOCK rate="<<rate<<" bpm="<<bpm<<" seconds=600 onsets="<<onset<<" maxSampleError="<<worst<<"\n";INFO(rate<<" Hz "<<bpm<<" BPM; "<<onset<<" onsets; max error "<<worst);CHECK(worst==0);CHECK(onset==static_cast<unsigned>(bpm*10*4));CHECK(seq.errors()==0);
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
  std::cout<<"PROBABILITY steps=10000 played="<<counts[0]/4<<" percent="<<counts[0]/400.0<<" hash="<<hashes[0]<<"\n";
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
    std::cout<<"MIDI_IN bpm="<<bpm<<" jitterMs=0.5 maxErrorAfterTwoBarsPercent="<<worst<<"\n";INFO(bpm<<" BPM maximum error after two bars "<<worst<<" percent");CHECK(worst<=.5);CHECK(clock.lockedTempo()==Catch::Approx(bpm).epsilon(.005));
    clock.seek(32);CHECK(clock.beat()==8);clock.stop();auto beat=clock.beat();clock.tick();CHECK(clock.beat()==beat);clock.play();clock.tick();CHECK(clock.beat()>beat);
  }
}
TEST_CASE("MIDI song primitives round trip notes velocities and gates exactly", "[sequencer][midi-file]"){
  MidiFile file;file.count=1024;file.bpm=174;file.numerator=7;file.denominator=8;
  for(unsigned i=0;i<file.count;i++)file.notes[i]={i*6000,(i%5)*1200,48+i%36,32+i%96,i%16};
  REQUIRE(file.write());MidiFile imported;REQUIRE(imported.read({file.bytes.data(),file.size}));REQUIRE(imported.count==file.count);for(unsigned i=0;i<file.count;i++)CHECK(imported.notes[i]==file.notes[i]);CHECK(imported.bpm==Catch::Approx(174).epsilon(.00001));CHECK(imported.numerator==7);CHECK(imported.denominator==8);
  Pattern p;p.set(static_cast<unsigned>(PatternField::length),64);REQUIRE(imported.toPattern(p));for(unsigned i=0;i<64;i++){CHECK(p.steps[i].notes[0]==file.notes[i].note);CHECK(p.steps[i].get(StepField::velocity)==file.notes[i].velocity);CHECK(p.steps[i].get(StepField::gate)==Catch::Approx((i%5)*20));}
  for(unsigned size:{0u,3u,13u,21u,file.size-1})CHECK_FALSE(imported.read({file.bytes.data(),size}));
  auto original=file.bytes[12];file.bytes[12]=0x80;CHECK_FALSE(imported.read({file.bytes.data(),file.size}));file.bytes[12]=original;file.bytes[12]=0;file.bytes[13]=1;CHECK_FALSE(imported.read({file.bytes.data(),file.size}));
}
TEST_CASE("Transport drives the voice engine and preserves timestamped MIDI messages", "[sequencer][integration]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));engine.setParameter(natura::index(natura::Param::seq_enabled),1);engine.setParameter(natura::index(natura::Param::clock_send),1);engine.setPower(true);active(engine.sequencer().patterns[0]);
  REQUIRE(engine.transport(natura::Engine::Transport::Restart));std::vector<natura::Engine::MidiOut> messages;for(unsigned i=0;i<48000/128+1;i++){REQUIRE(engine.render(128));natura::Engine::MidiOut event;while(engine.popMidiOut(event))if(event.status)messages.push_back(event);}
  REQUIRE(messages.size()>40);CHECK(messages[0].status==0xfa);for(unsigned i=1;i<messages.size();i++){CHECK(messages[i].status==0xf8);CHECK(messages[i].frame==5760+(i-1)*1000);}CHECK(engine.activeVoices()>0);CHECK(engine.eventErrors()==0);
  engine.setParameter(natura::index(natura::Param::clock_send),0);REQUIRE(engine.transport(natura::Engine::Transport::Stop));REQUIRE(engine.render(128));auto beat=engine.transportClock().beat();REQUIRE(engine.render(128));CHECK(engine.transportClock().beat()==beat);
  engine.setParameter(natura::index(natura::Param::clock_source),1);REQUIRE(engine.midi(0xf2,32,0));REQUIRE(engine.midi(0xfb,0,0));REQUIRE(engine.render(1));CHECK(engine.transportClock().beat()>8);REQUIRE(engine.midi(0xfc,0,0));REQUIRE(engine.render(1));CHECK_FALSE(engine.transportClock().running());
  REQUIRE(engine.setStepEntry(5,true));REQUIRE(engine.noteOn(67,91));REQUIRE(engine.render(1));CHECK(engine.sequencer().patterns[0].steps[5].notes[0]==67);CHECK(engine.sequencer().patterns[0].steps[5].get(StepField::velocity)==91);
}
TEST_CASE("Per-step slide glides without changing the base glide parameter", "[sequencer][integration]"){
  natura::Values values;for(unsigned i=0;i<values.size();i++)values[i]=natura::parameters[i].initial;values[natura::index(natura::Param::voice_glide)]=0;
  natura::MonoVoice voice;voice.prepare(48000,4);voice.noteOn(48,100,false,values);for(unsigned i=0;i<500;i++)voice.beginFrame(values);CHECK(voice.pitch()==48);
  voice.noteOn(60,100,true,values,.08);for(unsigned i=0;i<1000;i++)voice.beginFrame(values);CHECK(voice.pitch()>48);CHECK(voice.pitch()<60);for(unsigned i=0;i<3000;i++)voice.beginFrame(values);CHECK(voice.pitch()==60);CHECK(values[natura::index(natura::Param::voice_glide)]==0);
}
TEST_CASE("Forecast MIDI timestamps follow real tempo edits without cancellation", "[sequencer][midi-clock]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.setParameter(natura::index(natura::Param::clock_send),1));REQUIRE(engine.transport(natura::Engine::Transport::Restart));
  std::vector<natura::Engine::MidiOut> events;std::vector<double> beats(60000),tempos(60000);std::vector<bool> running(60000);
  for(unsigned frame=0;frame<60000;frame++){
    if(frame==10000)REQUIRE(engine.setParameter(natura::index(natura::Param::clock_tempo),174));
    if(frame==16000)REQUIRE(engine.setParameter(natura::index(natura::Param::clock_tempo),60));
    if(frame==45000)REQUIRE(engine.transport(natura::Engine::Transport::Stop));
    REQUIRE(engine.render(1));const auto& clock=engine.transportClock();running[frame]=clock.running();beats[frame]=clock.beat()-(clock.running()?clock.tempo()/(60*48000):0);tempos[frame]=clock.tempo();natura::Engine::MidiOut event;while(engine.popMidiOut(event))if(event.status)events.push_back(event);
  }
  unsigned pulses=0,starts=0,stops=0;std::uint64_t last=0;double worst=0;
  for(const auto& event:events){if(event.status==0xfa){CHECK(event.frame==5760);++starts;}if(event.status==0xfc){CHECK(event.frame==50760);++stops;}if(event.status==0xf8){REQUIRE(event.frame<beats.size());CHECK(running[event.frame]);CHECK(event.frame>last);last=event.frame;const double beat=beats[event.frame];worst=std::max(worst,std::abs(beat-std::round(beat*24)/24)*48000*60/tempos[event.frame]);++pulses;}}
  std::cout<<"MIDI_OUT pulses="<<pulses<<" maxSampleError="<<worst<<" tempoEdits=2\n";INFO("Maximum clock pulse error in samples: "<<worst);CHECK(worst<=.500001);CHECK(pulses>30);CHECK(starts==1);CHECK(stops==1);CHECK(engine.eventErrors()==0);
}
TEST_CASE("Count in lasts exactly one metrical bar", "[sequencer][integration]"){
  for(auto meter:std::array<std::array<unsigned,2>,5>{{{4,4},{3,4},{5,4},{6,8},{7,8}}}){
    natura::Engine engine;REQUIRE(engine.prepare(48000));active(engine.sequencer().patterns[0]);engine.setParameter(natura::index(natura::Param::seq_enabled),1);engine.setParameter(natura::index(natura::Param::clock_tempo),300);engine.setParameter(natura::index(natura::Param::clock_numerator),meter[0]);engine.setParameter(natura::index(natura::Param::clock_denominator),meter[1]==8?2:1);engine.setParameter(natura::index(natura::Param::clock_countin),1);engine.setPower(true);REQUIRE(engine.transport(natura::Engine::Transport::Play));
    const unsigned start=static_cast<unsigned>(48000*60/300.*meter[0]*4/meter[1]);for(unsigned i=0;i<start;i++){REQUIRE(engine.render(1));CHECK(engine.activeVoices()==0);}REQUIRE(engine.render(1));CHECK(engine.activeVoices()>0);CHECK_FALSE(engine.countingIn());CHECK(engine.eventErrors()==0);
  }
}
TEST_CASE("Switching live routing cannot strand a held keyboard note", "[sequencer][integration]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));engine.setParameter(natura::index(natura::Param::ampenv_release),.005f);engine.setPower(true);REQUIRE(engine.noteOn(48,100));REQUIRE(engine.render(1024));engine.setParameter(natura::index(natura::Param::arp_enabled),1);REQUIRE(engine.render(128));REQUIRE(engine.noteOff(48));REQUIRE(engine.render(128));engine.setParameter(natura::index(natura::Param::arp_enabled),0);for(unsigned i=0;i<30;i++)REQUIRE(engine.render(4096));CHECK(engine.activeVoices()==0);CHECK(engine.eventErrors()==0);
  REQUIRE(engine.learn(natura::index(natura::Param::clock_tempo),false,true));REQUIRE(engine.midi(0xb0,22,64));REQUIRE(engine.render(128));CHECK(engine.midiLearn().mappings[0].parameter==natura::index(natura::Param::clock_tempo));CHECK_FALSE(engine.sequencer().lock(0,0,0,natura::index(natura::Param::clock_tempo),120,true));
}
TEST_CASE("Live division edits and song position do not catch up stale steps", "[sequencer][timing]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0]);for(unsigned i=0;i<25000;i++){seq.tick(clock,50,false,[](Event){});clock.tick();}seq.settings(0,static_cast<unsigned>(PatternField::division),0);unsigned on=0;seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::On)++on;});CHECK(on==1);CHECK(seq.errors()==0);
  seq.release([](Event){});clock.seek(9);seq.seek(clock.beat());unsigned first=~0u;seq.tick(clock,50,false,[&](Event e){if(e.kind==Kind::Step)first=e.a;});CHECK(first==2);CHECK(seq.errors()==0);
}
TEST_CASE("Arpeggiator sustain retains released keys until the pedal rises", "[sequencer][arp]"){
  Arpeggiator arp;arp.prepare();arp.note(60,100,0,false);arp.sustain(0,true,false);arp.note(60,0,0,false);CHECK(arp.hasNotes());arp.sustain(0,false,false);CHECK_FALSE(arp.hasNotes());arp.note(64,100,1,false);arp.sustain(1,true,false);arp.note(64,0,1,false);CHECK(arp.hasNotes());arp.clearChannel(1);CHECK_FALSE(arp.hasNotes());
}
TEST_CASE("Accent adds a measured contour octave even with zero base contour", "[sequencer][integration]"){
  natura::Values p;for(unsigned i=0;i<p.size();i++)p[i]=natura::parameters[i].initial;p[natura::index(natura::Param::filter_contour)]=0;p[natura::index(natura::Param::filter_cutoff)]=500;p[natura::index(natura::Param::filter_keytrack)]=0;p[natura::index(natura::Param::filterenv_sustain)]=1;p[natura::index(natura::Param::filterenv_attack)]=.001;
  natura::MonoVoice plain,accent;plain.prepare(48000,4);accent.prepare(48000,4);plain.noteOn(48,100,false,p);accent.noteOn(48,100,false,p,0,1);for(unsigned i=0;i<480;i++){plain.beginFrame(p);accent.beginFrame(p);}const double ratio=accent.cutoff()/plain.cutoff();std::cout<<"ACCENT fullAmountCutoffRatio="<<ratio<<"\n";CHECK(ratio==Catch::Approx(2).margin(.00001));
}
TEST_CASE("Tempo entry uses the generated tenth BPM quantum", "[sequencer][timing]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.setParameter(natura::index(natura::Param::clock_tempo),121.24f));REQUIRE(engine.render(1));CHECK(engine.target(natura::index(natura::Param::clock_tempo))==Catch::Approx(121.2).margin(.00001));CHECK(engine.transportClock().tempo()==Catch::Approx(121.2));
}
TEST_CASE("Slide belongs to the outgoing step and Tie preserves mono envelopes", "[sequencer][integration]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0],2);seq.edit(0,0,static_cast<unsigned>(StepField::note),48);seq.edit(0,1,static_cast<unsigned>(StepField::note),55);seq.edit(0,0,static_cast<unsigned>(StepField::slide),1);auto events=run(seq,clock,6001);std::vector<Hit> on,off;for(auto hit:events){if(hit.event.kind==Kind::On)on.push_back(hit);if(hit.event.kind==Kind::Off)off.push_back(hit);}REQUIRE(on.size()==2);CHECK_FALSE(on[0].event.slide);CHECK(on[1].event.slide);CHECK(on[1].event.legato);REQUIRE(off.size()==1);CHECK(off[0].frame==6000);CHECK(off[0].event.a==48);
  natura::Values p;for(unsigned i=0;i<p.size();i++)p[i]=natura::parameters[i].initial;natura::MonoVoice voice;voice.prepare(48000,4);voice.noteOn(48,100,false,p);for(unsigned i=0;i<48000;i++)voice.beginFrame(p);const auto level=voice.level();voice.noteOn(55,100,true,p,0,0,true);voice.beginFrame(p);CHECK(voice.pitch()==55);CHECK(voice.level()==Catch::Approx(level).margin(1e-10));
}
TEST_CASE("Eighth swing in seven eight keeps the downbeat fixed", "[sequencer][timing]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();active(seq.patterns[0],7);seq.settings(0,static_cast<unsigned>(PatternField::division),4);std::vector<unsigned> on;
  for(unsigned frame=0;frame<84001;frame++){seq.tick(clock,75,true,[&](Event e){if(e.kind==Kind::On)on.push_back(frame);},3.5);clock.tick();}CHECK(on==std::vector<unsigned>{0,18000,24000,42000,48000,66000,72000,84000});CHECK(seq.errors()==0);
}
TEST_CASE("MIDI import preserves long ties and rejects incompatible chords atomically", "[sequencer][midi-file]"){
  MidiFile file;file.count=1;file.notes[0]={0,15000,60,91,0};Pattern p;REQUIRE(file.toPattern(p));CHECK(p.length()==3);CHECK(p.steps[0].get(StepField::tie)==1);CHECK(p.steps[1].get(StepField::tie)==1);CHECK(p.steps[2].get(StepField::gate)==50);CHECK(p.steps[2].get(StepField::tie)==0);
  file.count=2;file.notes[1]={0,3000,64,100,0};CHECK_FALSE(file.toPattern(p));CHECK(p.length()==3);CHECK(p.steps[0].notes[0]==60);CHECK(p.steps[0].noteCount==1);
}
TEST_CASE("Step entry releases live keys and the polymeter project has real lane routes", "[sequencer][integration]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));engine.setParameter(natura::index(natura::Param::ampenv_release),.005f);engine.setPower(true);REQUIRE(engine.noteOn(48,100));REQUIRE(engine.render(1024));REQUIRE(engine.setStepEntry(3,true));REQUIRE(engine.noteOff(48));for(unsigned i=0;i<30;i++)REQUIRE(engine.render(4096));CHECK(engine.activeVoices()==0);
  REQUIRE(engine.loadSequence(3));unsigned lanes=0;for(const auto& route:engine.modulation().routes)if(route.source==static_cast<unsigned>(natura::mod::Source::SeqLane1)||route.source==static_cast<unsigned>(natura::mod::Source::SeqLane2))++lanes;CHECK(lanes==2);REQUIRE(engine.transport(natura::Engine::Transport::Restart));REQUIRE(engine.render(4096));CHECK(engine.modulationSource(static_cast<unsigned>(natura::mod::Source::SeqLane2))==1);CHECK(engine.eventErrors()==0);
}
TEST_CASE("Block quantized host anchors do not jitter MIDI pulse timestamps", "[sequencer][midi-clock]"){
  natura::seq::ClockMapper mapper;REQUIRE(mapper.prepare(48000));for(unsigned i=0;i<100;i++)mapper.observe(i*20.+(i%2?8:-8),i*.02);
  double last=0,worst=0;for(unsigned i=0;i<10000;i++){const double truth=i*.001;mapper.observe(i*(1000./48)+truth+(i%2?8:-8),i/48.);const double stamp=mapper.timestamp(i*1000.);if(i)worst=std::max(worst,std::abs(stamp-last-1000./48));last=stamp;}std::cout<<"HOST_MAP maxIntervalJitterMs="<<worst<<" offsetErrorMs="<<last-(9999*(1000./48)+9.999)<<"\n";CHECK(worst<=.050001);CHECK(std::abs(last-(9999*(1000./48)+9.999))<1);
  mapper.reset();mapper.observe(100000,1);CHECK(mapper.timestamp(48000)==100000);
}
TEST_CASE("Pending clock tempo stays visible and external clock owns its reference", "[sequencer][midi-clock]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.setParameter(natura::index(natura::Param::clock_send),1));REQUIRE(engine.setParameter(natura::index(natura::Param::clock_tempo),174));CHECK(engine.target(natura::index(natura::Param::clock_tempo))==174);REQUIRE(engine.render(128));CHECK(engine.transportClock().tempo()==120);CHECK(engine.target(natura::index(natura::Param::clock_tempo))==174);
  REQUIRE(engine.setParameter(natura::index(natura::Param::clock_source),1));CHECK(engine.target(natura::index(natura::Param::clock_tempo))==120);REQUIRE(engine.setParameter(natura::index(natura::Param::clock_tempo),200));CHECK(engine.target(natura::index(natura::Param::clock_tempo))==120);for(unsigned i=0;i<50;i++)REQUIRE(engine.render(128));CHECK(engine.target(natura::index(natura::Param::clock_tempo))==120);CHECK(engine.eventErrors()==0);
}
TEST_CASE("Locks keep manual and patch base edits and smooth at the step boundary", "[sequencer][integration]"){
  natura::Engine engine;REQUIRE(engine.prepare(48000));const auto cutoff=natura::index(natura::Param::filter_cutoff);
  active(engine.sequencer().patterns[0],2);REQUIRE(engine.sequencer().lock(0,0,0,cutoff,1000,true));
  REQUIRE(engine.setParameter(cutoff,6000));REQUIRE(engine.setParameter(natura::index(natura::Param::seq_enabled),1));engine.setPower(true);
  REQUIRE(engine.transport(natura::Engine::Transport::Restart));REQUIRE(engine.render(1));CHECK(engine.target(cutoff)==1000);CHECK(engine.baseTarget(cutoff)==6000);
  CHECK(engine.parameter(cutoff)>1000);REQUIRE(engine.render(1000));CHECK(engine.parameter(cutoff)==1000);
  REQUIRE(engine.setParameter(cutoff,2000));CHECK(engine.baseTarget(cutoff)==2000);CHECK(engine.target(cutoff)==1000);
  for(unsigned i=1001;i<6001;){const auto n=std::min(128u,6001-i);REQUIRE(engine.render(n));i+=n;}
  CHECK(engine.target(cutoff)==2000);CHECK(engine.parameter(cutoff)<2000);
  REQUIRE(engine.render(1000));CHECK(engine.parameter(cutoff)==2000);
  REQUIRE(engine.transport(natura::Engine::Transport::Restart));REQUIRE(engine.render(1));CHECK(engine.target(cutoff)==1000);
  REQUIRE(engine.loadBasicPatch(1));CHECK(engine.target(cutoff)==1000);CHECK(engine.baseTarget(cutoff)==natura::basicValue(1,cutoff));
  for(unsigned i=1;i<6001;){const auto n=std::min(128u,6001-i);REQUIRE(engine.render(n));i+=n;}
  CHECK(engine.target(cutoff)==natura::basicValue(1,cutoff));CHECK(engine.eventErrors()==0);
}
TEST_CASE("Clearing one lock leaves other steps and the slot assignment intact", "[sequencer]"){
  Sequencer seq;seq.prepare();const auto cutoff=natura::index(natura::Param::filter_cutoff),pan=natura::index(natura::Param::voice_pan);
  REQUIRE(seq.lock(0,0,0,cutoff,1000,true));REQUIRE(seq.lock(0,1,0,cutoff,2000,true));REQUIRE(seq.lock(0,0,0,pan,0,false));
  CHECK_FALSE(seq.patterns[0].steps[0].locked[0]);CHECK(seq.patterns[0].steps[1].locked[0]);CHECK(seq.patterns[0].steps[1].locks[0]==2000);CHECK(seq.patterns[0].lockParameters[0]==cutoff);
  CHECK_FALSE(seq.lock(0,0,0,natura::index(natura::Param::midi_mpe),1,true));
}

TEST_CASE("Late MIDI delivery keeps the device timestamp tempo", "[sequencer][midi-clock]"){
  for(const double bpm:{60.,120.,174.,300.}){
    natura::Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.setParameter(natura::index(natura::Param::clock_source),1));REQUIRE(engine.midi(0xfa,0,0));
    unsigned pulse=0;double worst=0,worstRate=0;const unsigned end=static_cast<unsigned>(48000*60/bpm*12);
    for(unsigned frame=0;frame<end;frame+=128){
      while(pulse*48000*60/(bpm*24)+(pulse%7)*64<=frame){const double stamp=pulse*60000/(bpm*24);REQUIRE(engine.midiTimestamp(0xf8,0,0,10000+stamp,10000+frame/48.,frame/48000.));++pulse;}
      REQUIRE(engine.render(128));if(engine.transportClock().beat()>=8){worst=std::max(worst,std::abs(engine.transportClock().lockedTempo()/bpm-1)*100);worstRate=std::max(worstRate,std::abs(engine.transportClock().tempo()/bpm-1)*100);}
    }
    std::cout<<"MIDI_LATE bpm="<<bpm<<" maxReferenceErrorPercent="<<worst<<" maxRunningRateErrorPercent="<<worstRate<<"\n";CHECK(worst<.000001);CHECK(worstRate<=.5);CHECK(engine.eventErrors()==0);
  }
}
TEST_CASE("Device anchor screening rejects positive but stale clock epochs", "[sequencer][midi-clock]"){
  using Mapper=natura::seq::ClockMapper;
  CHECK(Mapper::anchorValid(103000,3,103050,3.05,.01,.04));
  CHECK(Mapper::anchorValid(103050,3,103050,3.05,.01,.04));
  CHECK_FALSE(Mapper::anchorValid(105050,3.05,103050,3.05,.003,0));
  CHECK_FALSE(Mapper::anchorValid(103050,.85,103050,3.05,.003,0));
  CHECK_FALSE(Mapper::anchorValid(103050,0,103050,3.05,.003,0));
  CHECK_FALSE(Mapper::anchorValid(NAN,3,103050,3.05,.003,0));
}
TEST_CASE("Spurious device epoch jumps cannot move announced MIDI timestamps", "[sequencer][midi-clock]"){
  natura::seq::ClockMapper mapper;REQUIRE(mapper.prepare(48000));mapper.observe(100000,0);double previous=mapper.timestamp(0),worst=0;
  for(unsigned i=1;i<1000;i++){const double seconds=i/48.;mapper.observe(100000+seconds*1000+(i%17==0?338.783832934:0),seconds);const double stamp=mapper.timestamp(i*1000.);worst=std::max(worst,std::abs(stamp-previous-1000./48));previous=stamp;}
  std::cout<<"HOST_MAP_OUTLIER maxIntervalJitterMs="<<worst<<"\n";CHECK(worst<1e-8);mapper.reset();mapper.observe(200000,0);CHECK(mapper.timestamp(0)==200000);
}

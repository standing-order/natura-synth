#include "Engine.h"
#include "seq/Editor.h"
#include "seq/Recorder.h"
#include "seq/MidiSong.h"
#include "SessionCodec.h"
#include "selection/PatternGenome.h"
#include "io/Wav.h"
#include "io/Export.h"
#include "OfflineHost.h"
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <iostream>
using namespace natura;
using namespace natura::seq;
namespace {
unsigned field(StepField f){return static_cast<unsigned>(f);}
void advance(Engine& engine,unsigned frames){while(frames){const auto n=std::min(frames,4096u);REQUIRE(engine.render(n));frames-=n;}}
}
TEST_CASE("Loading a song while stopped keeps the chain editable until Play", "[m10][song]"){
  Engine engine;
  REQUIRE(engine.prepare(48000));
  REQUIRE(engine.loadSongFixture());
  advance(engine,512);
  REQUIRE(engine.songMode());
  CHECK_FALSE(engine.transportClock().running());
  CHECK_FALSE(engine.songPlayer().running());
  REQUIRE(engine.sequenceCommand(18,0,2,1,0,0,0));
  REQUIRE(engine.transport(Engine::Transport::Restart));
  advance(engine,128);
  CHECK(engine.transportClock().running());
  CHECK(engine.songPlayer().running());
  REQUIRE(engine.transport(Engine::Transport::Stop));
  advance(engine,128);
  CHECK_FALSE(engine.songPlayer().running());
}
TEST_CASE("Range edits preserve step data and remap lock slots atomically", "[m7][editor]"){
  Pattern source,destination;source.steps[2].set(field(StepField::on),1);source.steps[2].notes[0]=60;source.steps[2].lanes[0]=.8;
  source.lockParameters[0]=index(Param::filter_cutoff);source.steps[2].locked[0]=true;source.steps[2].locks[0]=1000;
  destination.lockParameters[0]=index(Param::master_volume);Editor editor;
  REQUIRE(editor.copy(source,2,2));REQUIRE(editor.paste(destination,4));CHECK(destination.steps[4].notes[0]==60);CHECK(destination.steps[4].lanes[0]==.8);CHECK(destination.lockParameters[1]==index(Param::filter_cutoff));CHECK(destination.steps[4].locked[1]);CHECK(destination.steps[4].locks[1]==1000);
  const auto before=destination;CHECK_FALSE(editor.paste(destination,15));CHECK(destination==before);
  REQUIRE(editor.transform(destination,3,4,2,100,1));CHECK(destination.steps[5].notes[0]==60);
  REQUIRE(editor.transform(destination,4,0,16,100,1));CHECK(destination.length()==32);CHECK(destination.steps[21]==destination.steps[5]);
  destination.set(static_cast<unsigned>(PatternField::scale),1);auto repeat=destination;
  REQUIRE(editor.transform(destination,5,0,32,100,42));REQUIRE(editor.transform(repeat,5,0,32,100,42));CHECK(destination==repeat);
  for(unsigned s=0;s<32;s++)CHECK(scaleMasks[1]&(1u<<(destination.steps[s].notes[0]%12)));
}
TEST_CASE("Song chains change on exact samples and stop after repeats", "[m7][timing]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();Song song;
  for(unsigned p=0;p<4;p++){seq.patterns[p].set(static_cast<unsigned>(PatternField::length),4);for(unsigned s=0;s<4;s++){seq.patterns[p].steps[s].set(field(StepField::on),1);seq.patterns[p].steps[s].set(field(StepField::note),48+p*2);}REQUIRE(song.set(p,p,p==1?2:1,static_cast<int>(p)));}
  CHECK(song.beats(seq.patterns)==5);SongPlayer player;unsigned transitions=0,onsets=0,maxError=0;unsigned frame=0;
  const auto sink=[&](Event e){if(e.kind==Kind::Pattern){const unsigned expected=e.a==0?0:e.a==1?24000:e.a==2?72000:96000;maxError=std::max(maxError,frame>expected?frame-expected:expected-frame);++transitions;}if(e.kind==Kind::On){CHECK(e.a==48+seq.selected()*3);++onsets;}};
  REQUIRE(player.start(song,seq,0,sink));
  for(frame=0;frame<=120000;frame++){if(player.tick(song,seq,clock,sink))break;seq.tick(clock,50,false,sink);clock.tick();}
  CHECK(frame==120000);CHECK(transitions==4);CHECK(onsets==20);CHECK(maxError==0);CHECK_FALSE(player.running());CHECK(seq.errors()==0);
  std::cout<<"M7_SONG entries=4 repeats=5 onsets="<<onsets<<" maxSampleError="<<maxError<<"\n";
}
TEST_CASE("Live recording quantizes onset captures gates and writes locks", "[m7][recording]"){
  Clock clock;clock.prepare(48000);clock.play(true);Sequencer seq;seq.prepare();Recorder recorder;recorder.armed=true;
  const auto tick=[&](unsigned n){for(unsigned i=0;i<n;i++){seq.tick(clock,50,false,[](Event){});clock.tick();}};
  tick(6200);recorder.note(seq,clock,61,93,0);tick(3000);recorder.note(seq,clock,61,0,0);
  const auto& step=seq.patterns[0].steps[1];CHECK(step.notes[0]==61);CHECK(step.get(StepField::velocity)==93);CHECK(step.get(StepField::micro)==0);CHECK(step.get(StepField::gate)==Catch::Approx(100.*3200/6000).margin(.00001));
  recorder.parameter(seq,clock,index(Param::filter_cutoff),1234);CHECK(seq.patterns[0].steps[2].locked[0]);CHECK(seq.patterns[0].lockParameters[0]==index(Param::filter_cutoff));
  recorder.quantize=0;tick(3000);recorder.note(seq,clock,64,100,0);CHECK(seq.patterns[0].steps[2].get(StepField::micro)==Catch::Approx(100./30).margin(.00001));recorder.finish(seq,clock.beat());CHECK(recorder.errors==0);
  for(unsigned direction:{1u,3u}){Clock start;start.prepare(48000);start.play(true);Sequencer first;first.prepare();first.settings(0,static_cast<unsigned>(PatternField::direction),direction);Recorder take;take.armed=true;take.note(first,start,60,90,0);unsigned actual=~0u;first.tick(start,50,false,[&](Event event){if(event.kind==Kind::Step)actual=event.a;});REQUIRE(actual<stepCount);CHECK(first.patterns[0].steps[actual].get(StepField::on)==1);CHECK(first.patterns[0].steps[actual].notes[0]==60);}
}
TEST_CASE("History groups gestures limits memory and discards the redo branch", "[m7][history]"){
  Engine engine;REQUIRE(engine.prepare(48000));const auto cutoff=index(Param::filter_cutoff);const auto initial=engine.baseTarget(cutoff);
  engine.beginEdit();for(unsigned i=0;i<100;i++)REQUIRE(engine.setParameter(cutoff,1000+i));engine.endEdit();CHECK(engine.undoCount()==1);REQUIRE(engine.undo());CHECK(engine.baseTarget(cutoff)==initial);REQUIRE(engine.redo());CHECK(engine.baseTarget(cutoff)==1099);
  for(unsigned i=0;i<60;i++)REQUIRE(engine.sequenceCommand(3,0,0,field(StepField::velocity),i+1,0,0));CHECK(engine.undoCount()==historyDepth);
  REQUIRE(engine.undo());REQUIRE(engine.sequenceCommand(3,0,1,field(StepField::on),1,0,0));CHECK(engine.redoCount()==0);CHECK_FALSE(engine.redo());
  engine.setPower(true);REQUIRE(engine.transport(Engine::Transport::Restart));advance(engine,1000);CHECK(engine.eventErrors()==0);
  std::cout<<"M7_HISTORY depth="<<historyDepth<<" sessionBytes="<<sizeof(Session)<<" storageBytes="<<sizeof(Session)*(historyDepth+2)<<"\n";
}
TEST_CASE("Worker handoff rejects invalid data without compiler layout assumptions", "[m7][session]"){
  Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.loadSequence(3));Session original,decoded;engine.captureSession(original);std::array<double,SessionCodec::capacity> data{};
  const auto count=SessionCodec::write(original,data.data(),data.size());REQUIRE(count>0);REQUIRE(SessionCodec::read(decoded,data.data(),count));CHECK(decoded==original);
  CHECK_FALSE(SessionCodec::read(decoded,data.data(),count-1));data[1]=std::numeric_limits<double>::quiet_NaN();CHECK_FALSE(SessionCodec::read(decoded,data.data(),count));
}
TEST_CASE("Song MIDI exports real repeated transposed notes and round trips gates", "[m7][midi-file]"){
  Sequencer seq,scratch;seq.prepare();Song song;for(unsigned p=0;p<4;p++){seq.patterns[p].set(static_cast<unsigned>(PatternField::length),4);for(unsigned s=0;s<4;s++){seq.patterns[p].steps[s].set(field(StepField::on),1);seq.patterns[p].steps[s].set(field(StepField::note),48+p*2);seq.patterns[p].steps[s].set(field(StepField::velocity),80+p);seq.patterns[p].steps[s].set(field(StepField::gate),50);}REQUIRE(song.set(p,p,p==1?2:1,static_cast<int>(p)));}
  MidiSong file;REQUIRE(file.write(song,seq.patterns,scratch,174,50,false,.5,42,4,4));MidiFile imported;REQUIRE(imported.read(file.bytes));CHECK(imported.count==20);
  unsigned at=0;for(unsigned p=0;p<4;p++)for(unsigned r=0;r<(p==1?2u:1u);r++)for(unsigned s=0;s<4;s++){const auto& note=imported.notes[at];CHECK(note.tick==at*6000);CHECK(note.duration==3000);CHECK(note.note==48+p*3);CHECK(note.velocity==80+p);++at;}
  REQUIRE(imported.write());MidiFile second;REQUIRE(second.read({imported.bytes.data(),imported.size}));REQUIRE(second.count==imported.count);for(unsigned n=0;n<second.count;n++)CHECK(second.notes[n]==imported.notes[n]);
  std::cout<<"M7_MIDI songNotes="<<imported.count<<" roundTripDifferentNotes=0 ppq="<<MidiFile::ppq<<"\n";
}
TEST_CASE("Pattern breeding and mutation obey all five gene locks", "[m7][selection]"){
  Pattern a,b;for(auto& step:a.steps){step.set(field(StepField::on),1);step.set(field(StepField::note),60);}for(auto& step:b.steps){step.set(field(StepField::note),72);step.set(field(StepField::slide),1);step.set(field(StepField::accent),1);}
  std::uint32_t seed=12;CHECK(selection::mutatePattern(a,100,31,seed)==a);CHECK(selection::breedPattern(a,b,31,seed)==a);
  seed=42;const auto first=selection::mutatePattern(a,100,1,seed);seed=42;CHECK(first==selection::mutatePattern(a,100,1,seed));CHECK_FALSE(first==a);for(unsigned s=0;s<stepCount;s++){CHECK(first.steps[s].notes==a.steps[s].notes);CHECK(first.steps[s].noteCount==a.steps[s].noteCount);}
}
TEST_CASE("WAV encoder writes stereo PCM24 with correct signed sample bytes", "[m7][wav]"){
  std::array<std::uint8_t,44> header{};REQUIRE(io::wavHeader(header.data(),48000,3));CHECK(header[34]==24);CHECK(header[32]==6);CHECK(header[40]==18);CHECK_FALSE(io::wavHeader(header.data(),48000,0x100000000ull));
  std::array<float,3> left{0,1,-1},right{.5f,-.5f,0};std::array<std::uint8_t,18> data{};CHECK(io::wavBlock(data.data(),left.data(),right.data(),3)==18);CHECK(data[6]==0xff);CHECK(data[7]==0xff);CHECK(data[8]==0x7f);CHECK(data[12]==1);CHECK(data[13]==0);CHECK(data[14]==0x80);
}
TEST_CASE("Offline song rendering nulls against seeded realtime with effect tails", "[m7][offline]"){
  Engine offline,realtime;REQUIRE(offline.prepare(48000,8));REQUIRE(offline.loadSongFixture());offline.setSeed(123);Session snapshot;offline.captureSession(snapshot);
  REQUIRE(offline.prepare(48000,8));REQUIRE(offline.restoreSession(snapshot));
  REQUIRE(realtime.prepare(48000,8));REQUIRE(realtime.restoreSession(snapshot));io::Export exporter;REQUIRE(exporter.begin(offline,true,1,48000));
  realtime.setParameter(index(Param::quality_mode),2);realtime.setParameter(index(Param::clock_source),0);realtime.setParameter(index(Param::clock_send),0);realtime.setParameter(index(Param::clock_metronome),0);realtime.setParameter(index(Param::clock_countin),0);realtime.sequenceCommand(21,1,0,0,0,0,0);realtime.setPower(true);REQUIRE(realtime.transport(Engine::Transport::Restart));
  std::vector<float> left,right;unsigned count=0;while((count=exporter.render(offline,4096))){left.insert(left.end(),offline.left(),offline.left()+count);right.insert(right.end(),offline.right(),offline.right()+count);}
  REQUIRE_FALSE(exporter.truncated());REQUIRE(exporter.frames()>exporter.contentFrames());double sum=0,worst=0;std::uint64_t frame=0;
  while(frame<exporter.frames()){if(frame==exporter.contentFrames())REQUIRE(realtime.transport(Engine::Transport::Stop));unsigned n=static_cast<unsigned>(std::min<std::uint64_t>(128,exporter.frames()-frame));if(frame<exporter.contentFrames())n=static_cast<unsigned>(std::min<std::uint64_t>(n,exporter.contentFrames()-frame));REQUIRE(realtime.render(n));for(unsigned i=0;i<n;i++){const double dl=left[frame+i]-realtime.left()[i],dr=right[frame+i]-realtime.right()[i];sum+=dl*dl+dr*dr;worst=std::max({worst,std::abs(dl),std::abs(dr)});}frame+=n;}
  const double rms=std::sqrt(sum/(exporter.frames()*2.));CHECK(rms<.0000316227766017);CHECK(worst<.0000316227766017);CHECK(offline.eventErrors()==0);CHECK(realtime.eventErrors()==0);
  std::cout<<"M7_OFFLINE frames="<<exporter.frames()<<" contentFrames="<<exporter.contentFrames()<<" nullRms="<<rms<<" worst="<<worst<<" tailSeconds="<<(exporter.frames()-exporter.contentFrames())/48000.<<"\n";
}
TEST_CASE("Recorded sustained notes follow reverse step visits and panel locks keep base values", "[m7][recording]"){
  Engine engine;REQUIRE(engine.prepare(48000));auto& p=engine.sequencer().patterns[0];p.set(static_cast<unsigned>(PatternField::length),4);p.set(static_cast<unsigned>(PatternField::direction),1);REQUIRE(engine.setStepEntry(3,true));engine.sequenceCommand(14,1,0,0,100,0,0);CHECK_FALSE(engine.stepEntry());CHECK(engine.target(index(Param::seq_enabled))==1);engine.transport(Engine::Transport::Restart);advance(engine,100);engine.noteOn(64,91);advance(engine,9000);engine.noteOff(64);advance(engine,1);
  CHECK(p.steps[3].get(StepField::tie)==1);CHECK(p.steps[2].get(StepField::on)==1);CHECK(p.steps[2].get(StepField::tie)==0);CHECK(p.steps[2].get(StepField::gate)==Catch::Approx(100.*3100/6000).margin(.02));
  engine.sequenceCommand(14,0,0,0,100,0,0);engine.transport(Engine::Transport::Stop);advance(engine,1);const auto cutoff=index(Param::filter_cutoff);const auto base=engine.baseTarget(cutoff);engine.sequenceCommand(27,0,1,1,0,0,0);engine.beginEdit();REQUIRE(engine.setParameter(cutoff,2000));engine.endEdit();CHECK(engine.baseTarget(cutoff)==base);CHECK(p.steps[1].locked[0]);CHECK(p.steps[1].locks[0]==2000);engine.sequenceCommand(28,0,0,0,0,0,0);REQUIRE(engine.undo());CHECK_FALSE(p.steps[1].locked[0]);
}
TEST_CASE("Shared history restores queued patch identity and modulation edits", "[m7][history]"){
  Engine engine;REQUIRE(engine.prepare(48000));REQUIRE(engine.loadBasicPatch(1));advance(engine,1024);REQUIRE(engine.loadBasicPatch(2));REQUIRE(engine.loadBasicPatch(3));advance(engine,2048);REQUIRE(engine.patch()==3);
  REQUIRE(engine.undo());CHECK(engine.patch()==2);REQUIRE(engine.redo());CHECK(engine.patch()==3);
  const auto plan=engine.modulation();REQUIRE(engine.setRoute(0,static_cast<unsigned>(mod::Source::Constant),index(Param::filter_cutoff),0,0));REQUIRE(engine.undo());CHECK(engine.modulation()==plan);
  REQUIRE(engine.setMacroLabel(0,"Rain",4));REQUIRE(engine.undo());CHECK(engine.modulation().labels==plan.labels);
  REQUIRE(engine.loadBasicPatch(4));REQUIRE(engine.loadBasicPatch(5));Session pending,applied;engine.captureSession(pending);advance(engine,2048);engine.captureSession(applied);CHECK(pending.patch==5);CHECK(pending.values==applied.values);CHECK(pending.plan==applied.plan);
  Engine clock;REQUIRE(clock.prepare(48000));REQUIRE(clock.setParameter(index(Param::clock_send),1));clock.beginEdit();REQUIRE(clock.setParameter(index(Param::clock_tempo),174.3f));clock.endEdit();REQUIRE(clock.undo());REQUIRE(clock.redo());advance(clock,5761);CHECK(clock.baseTarget(index(Param::clock_tempo))==Catch::Approx(174.3).margin(.0001));CHECK(clock.transportClock().tempo()==Catch::Approx(174.3));CHECK(clock.eventErrors()==0);
}
TEST_CASE("The maximum silent song and long MIDI gaps remain valid SMF", "[m7][midi-file]"){
  Sequencer seq,scratch;seq.prepare();seq.patterns[0].set(static_cast<unsigned>(PatternField::length),stepCount);seq.patterns[0].set(static_cast<unsigned>(PatternField::division),divisions.size()-1);seq.patterns[0].set(static_cast<unsigned>(PatternField::direction),2);Song song;for(unsigned i=0;i<songEntries;i++)REQUIRE(song.set(i,0,songRepeatMaximum,0));
  MidiSong file;REQUIRE(file.write(song,seq.patterns,scratch,120,50,false,0,1,4,4));MidiFile decoded;REQUIRE(decoded.read(file.bytes));CHECK(decoded.count==0);
  decoded.count=1;decoded.notes[0]={3000000000u,24000,60,100,0};REQUIRE(decoded.write());MidiFile second;REQUIRE(second.read({decoded.bytes.data(),decoded.size}));REQUIRE(second.count==1);CHECK(second.notes[0]==decoded.notes[0]);
}
TEST_CASE("Offline export rejects oversized RIFF files before rendering", "[m7][wav]"){
  Engine engine;REQUIRE(engine.prepare(192000,8));engine.setParameter(index(Param::clock_tempo),20);io::Export exporter;CHECK_FALSE(exporter.begin(engine,false,seq::exportBarsMaximum,192000));CHECK(exporter.frames()==0);CHECK_FALSE(exporter.begin(engine,true,1,192000));
}
TEST_CASE("Automatic song completion and recording errors notify host observers", "[m7][state]"){
  Engine engine;REQUIRE(engine.prepare(48000));engine.setParameter(index(Param::clock_tempo),300);engine.sequencer().settings(0,static_cast<unsigned>(PatternField::length),1);REQUIRE(engine.sequenceCommand(18,0,0,1,0,0,0));REQUIRE(engine.sequenceCommand(21,1,0,0,0,0,0));REQUIRE(engine.transport(Engine::Transport::Restart));advance(engine,1);REQUIRE(engine.songPlayer().running());const auto playing=engine.sequenceRevision();advance(engine,2400);CHECK_FALSE(engine.songPlayer().running());CHECK_FALSE(engine.transportClock().running());CHECK(engine.sequenceRevision()>playing);
  const auto beforePanic=engine.sequenceRevision();engine.allNotesOff();CHECK(engine.sequenceRevision()>beforePanic);
  REQUIRE(engine.sequenceCommand(14,1,0,0,100,0,0));REQUIRE(engine.transport(Engine::Transport::Restart));advance(engine,1);unsigned count=0;for(unsigned p=0;p<parameters.size()&&count<lockCount;p++)if(parameters[p].automatable){REQUIRE(engine.setParameter(p,parameters[p].initial));++count;}const auto beforeError=engine.sequenceRevision();for(unsigned p=0;p<parameters.size();p++)if(parameters[p].automatable&&engine.sequencer().patterns[0].lockParameters.back()!=p){bool used=false;for(auto assigned:engine.sequencer().patterns[0].lockParameters)used|=assigned==p;if(!used){REQUIRE(engine.setParameter(p,parameters[p].initial));break;}}
  CHECK(engine.recorder().errors==1);CHECK(engine.sequenceRevision()>beforeError);
}
TEST_CASE("The portable worker host owns the audition and loudness verdict", "[m7][selection]"){
  Engine engine;REQUIRE(engine.prepare(48000,8));REQUIRE(engine.loadSequence(0));OfflineHost host;REQUIRE(host.snapshot(engine)>0);REQUIRE(host.fitnessBegin(engine,48000));while(host.fitnessRender(engine)){}REQUIRE(host.fitness(5)==1);const double rms=host.fitness(1);CHECK(host.matched(rms));CHECK_FALSE(host.matched(rms*2));CHECK_FALSE(host.matched(0));CHECK_FALSE(host.matched(std::numeric_limits<double>::quiet_NaN()));
}

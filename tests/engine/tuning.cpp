#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "Engine.h"
#include "tuning/Files.h"
#include "patch/Document.h"
#include "selection/SoundHost.h"
#include "Spectrum.h"
#include <iostream>
using namespace natura;
namespace {
constexpr auto five="! original test scale\nFive equal divisions\n5\n240.0\n480.0\n720.0\n960.0\n2/1\n";
void advance(Engine& e,unsigned n){while(n){const auto k=std::min(n,128u);REQUIRE(e.render(k));n-=k;}}
}
TEST_CASE("Scala accepts cents ratios negative degrees and empty scales atomically","[tuning]"){
  tuning::State s;std::string error;REQUIRE(tuning::readScale(five,s,error));CHECK(s.scale.count==5);CHECK(s.table.pitch[69]==69);CHECK(s.table.pitch[70]==Catch::Approx(71.4));CHECK(s.table.pitch[64]==57);
  REQUIRE(tuning::readScale("\n3\n-100.0\n3/2 label\n2\n",s,error));CHECK(s.scale.degree(-1)==Catch::Approx(1200*std::log2(1.5)-1200).margin(.000001));
  REQUIRE(tuning::readScale("unison\n0\n",s,error));for(double p:s.table.pitch)CHECK(p==69);
  REQUIRE(tuning::readScale("suffixes\n3\n100.0cents\n5/4E\n2octave\n",s,error));CHECK(s.scale.cents[1]==100);CHECK(s.scale.cents[2]==Catch::Approx(1200*std::log2(1.25)).margin(.000001));CHECK(s.scale.cents[3]==1200);
  const auto before=s;
  for(auto bad:{"bad\n2\n100.0\n","bad\n1\n-2/1\n","bad\n1\n1/0\n","bad\n1\nNaN\n","bad\n1025\n","bad\n1\n2\n3\n"}){CHECK_FALSE(tuning::readScale(bad,s,error));CHECK(s==before);CHECK_FALSE(error.empty());}
  REQUIRE(tuning::readScale("large ratio\n1\n2147483647/2147483646\n",s,error));CHECK(s.valid());
  CHECK_FALSE(tuning::readScale(std::string(65537,' '),s,error));
}
TEST_CASE("KBM repeats negative degrees anchors references and silences gaps","[tuning]"){
  tuning::State s;std::string error;REQUIRE(tuning::readScale(five,s,error));
  REQUIRE(tuning::readMapping("3\n48\n84\n60\n60\n432.0\n5\n0\nx\n2\n",s,error));
  CHECK_FALSE(s.table.mapped[47]);CHECK_FALSE(s.table.mapped[61]);CHECK(s.table.mapped[62]);CHECK_FALSE(s.table.mapped[85]);
  CHECK(s.table.pitch[60]==Catch::Approx(69+12*std::log2(432./440.)).margin(.000001));CHECK(s.table.pitch[57]==Catch::Approx(s.table.pitch[60]-12));
  REQUIRE(tuning::readMapping("3\n48\n84\n60\n60\n440\n-2\n0\n1\n",s,error));CHECK_FALSE(s.table.mapped[62]);CHECK(s.table.pitch[63]==Catch::Approx(64.2));
  const auto before=s;for(auto bad:{"3\n0\n127\n60\n61\n440\n5\n0\nx\n2\n","0\n80\n20\n60\n69\n440\n0\n","0\n0\n127\n60\n69\n0\n0\n"}){CHECK_FALSE(tuning::readMapping(bad,s,error));CHECK(s==before);}
  REQUIRE(tuning::readMapping("0\n60\n72\n60\n69\n440\n0\n",s,error));CHECK(s.table.pitch[69]==69);
  REQUIRE(tuning::readScale(five,s,error));CHECK_FALSE(s.mappingLoaded);CHECK(s.table.mapped[0]);
}
TEST_CASE("Custom tuning survives portable files snapshots presets and protected genetics","[tuning][documents]"){
  auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();patch::Documents::initialize(*a);std::string error;
  const auto legacy=patch::Documents::write(*a);REQUIRE(patch::Documents::read(legacy,*b,error));CHECK(a->session==b->session);CHECK(legacy==patch::Documents::write(*b));
  REQUIRE(tuning::readScale(five,a->session.tuning,error));REQUIRE(tuning::readMapping("3\n0\n127\n60\n60\n432\n5\n0\nx\n2\n",a->session.tuning,error));
  for(bool project:{false,true}){a->project=project;const auto text=patch::Documents::write(*a);REQUIRE(patch::Documents::read(text,*b,error));CHECK(a->session==b->session);CHECK(text==patch::Documents::write(*b));json::Value root;json::Parser parser;REQUIRE(parser.read(text,root));CHECK(root.get("schemaVersion")->number==2);root.set("schemaVersion",json::Value(1.));CHECK_FALSE(patch::Documents::read(json::write(root),*b,error));}
  auto bytes=std::make_unique<std::array<double,SessionCodec::capacity>>();const auto count=SessionCodec::write(a->session,bytes->data(),bytes->size());REQUIRE(count>0);REQUIRE(count<=bytes->size());REQUIRE(SessionCodec::read(b->session,bytes->data(),count));CHECK(a->session==b->session);
  std::cout<<"M10_TUNING snapshotDoubles="<<count<<" capacity="<<bytes->size()<<" sessionBytes="<<sizeof(Session)<<'\n';
  // Version 5 ends before tuning. Old handoffs always reconstruct 12-TET.
  constexpr unsigned tuningFields=2+1+1025+7+128+1;(*bytes)[0]=5;REQUIRE(SessionCodec::read(b->session,bytes->data(),count-tuningFields));CHECK(b->session.tuning.standard());
  patch::mergeSound(b->session,a->session,false);CHECK(a->session.tuning==b->session.tuning);
  std::uint32_t seed=123;selection::mutateSound(a->session,b->session,100,0,seed);CHECK(a->session.tuning==b->session.tuning);
  auto c=std::make_unique<Session>();selection::breedSound(a->session,b->session,*c,0,false,seed);CHECK(c->tuning==a->session.tuning);
}
TEST_CASE("Tuning applies without restarting transport and reset is one undo gesture","[tuning]"){
  auto e=std::make_unique<Engine>();REQUIRE(e->prepare(48000));e->setPower(true);REQUIRE(e->loadSequence(1));e->transport(Engine::Transport::Play);advance(*e,5000);
  tuning::State s;std::string error;REQUIRE(tuning::readScale(five,s,error));const auto beat=e->transportClock().beat();const auto step=e->sequencer().step();REQUIRE(e->applyTuning(s));CHECK(e->transportClock().beat()==beat);CHECK(e->sequencer().step()==step);advance(*e,1000);
  e->setParameter(index(Param::master_reference),432);e->setParameter(index(Param::master_tune),2);const auto undo=e->undoCount();REQUIRE(e->applyTuning({},true));CHECK(e->undoCount()==undo+1);CHECK(e->target(index(Param::master_reference))==440);CHECK(e->target(index(Param::master_tune))==0);
  const auto beforeUndo=e->transportClock().beat();REQUIRE(e->undo());CHECK(e->tuningState()==s);CHECK(e->target(index(Param::master_reference))==432);CHECK(e->transportClock().beat()==beforeUndo);REQUIRE(e->redo());CHECK(e->tuningState().standard());
}
TEST_CASE("Every note channel uses custom pitches and unmapped keys stay silent","[tuning]"){
  tuning::State s;std::string error;REQUIRE(tuning::readScale(five,s,error));REQUIRE(tuning::readMapping("3\n0\n127\n60\n60\n440\n5\n0\nx\n2\n",s,error));
  Values values;for(unsigned i=0;i<parameters.size();i++)values[i]=parameters[i].initial;
  for(unsigned c=0;c<VoiceBank::channels;c++){
    auto bank=std::make_unique<VoiceBank>();bank->prepare(48000,4);bank->setTuning(s.table);bank->noteOn(61,100,c,values);for(unsigned mask=0;mask<4;mask++)CHECK(bank->heldMask(mask)==0);bank->noteOn(62,100,c,values);CHECK(bank->pitch()==Catch::Approx(73.8));
    auto next=std::make_unique<VoiceBank>();values[index(Param::voice_mode)]=2;next->remap(*bank,Topology::from(values),values);CHECK(next->pitch()==Catch::Approx(73.8));
  }
}
TEST_CASE("Live tuning and unmapped transitions meet the click residual gate","[tuning][clicks]"){
  auto e=std::make_unique<Engine>();REQUIRE(e->prepare(48000));e->loadBasicPatch(4);e->setPower(true);e->noteOn(48,100);tuning::State s;std::string error;REQUIRE(tuning::readScale(five,s,error));std::vector<double> audio(48000);
  for(unsigned i=0;i<audio.size();i++){if(i==12000)REQUIRE(e->applyTuning(s));if(i==24000){REQUIRE(tuning::readMapping("0\n60\n127\n60\n69\n440\n0\n",s,error));REQUIRE(e->applyTuning(s));}REQUIRE(e->render(1));audio[i]=e->left()[0];}
  const double residual=20*std::log10(measurement::highpassPeak(audio));std::cout<<"M10_TUNING clickResidualDb="<<residual<<'\n';CHECK(residual<-50);CHECK(e->activeVoices()==0);
}

TEST_CASE("Ladder key tracking keeps all four positions through preset and project recall","[tuning][documents]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));
  auto source=std::make_unique<patch::Document>(),restored=std::make_unique<patch::Document>();
  const auto track=index(Param::filter_keytrack);
  REQUIRE(engine->setParameter(index(Param::voice_dna),0));
  REQUIRE(engine->setParameter(index(Param::filter_contour),0));
  REQUIRE(engine->setParameter(index(Param::filter_cutoff),440));
  for(double amount:{0.,1./3,2./3,1.}){
    CAPTURE(amount);
    REQUIRE(engine->setParameter(track,static_cast<float>(amount)));
    CHECK(engine->target(track)==Catch::Approx(amount).margin(1e-7));
    engine->captureSession(source->session);
    for(bool project:{false,true}){
      CAPTURE(project);
      source->project=project;
      std::string error;
      REQUIRE(patch::Documents::read(patch::Documents::write(*source),*restored,error));
      REQUIRE(engine->setParameter(track,amount<.5?1:0));
      REQUIRE(engine->restoreSession(restored->session));
      CHECK(engine->target(track)==Catch::Approx(amount).margin(1e-7));
    }
    engine->captureSession(restored->session);
    const auto& values=restored->session.values;
    MonoVoice voice;voice.prepare(48000,4);
    voice.noteOn(81,100,false,values,0,0,false);voice.beginFrame(values);
    CHECK(voice.cutoff()==Catch::Approx(440*std::exp2(amount)).margin(.001));
  }
}

TEST_CASE("Tuned oscillator frequencies glide and keytracking agree at all rates and qualities","[tuning]"){
  tuning::State tuning;std::string error;REQUIRE(tuning::readScale(five,tuning,error));double worst=0;
  Values v;for(unsigned i=0;i<parameters.size();i++)v[i]=parameters[i].initial;
  v[index(Param::voice_dna)]=0;v[index(Param::filter_keytrack)]=1;
  for(unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned factor:{2u,4u,8u}){
    MonoVoice voice;voice.prepare(rate,factor);voice.noteOn(64,100,false,v,0,0,false,tuning.table.pitch[64]-64);voice.beginFrame(v);
    const double expected=440*std::exp2((tuning.table.pitch[64]-69)/12);const double cents=std::abs(1200*std::log2(voice.frequency()/expected));worst=std::max(worst,cents);CHECK(cents<.01);
    const auto cutoff=voice.cutoff();voice.noteOn(69,100,false,v,0,0,false,tuning.table.pitch[69]-69);voice.beginFrame(v);CHECK(voice.cutoff()>cutoff);
    v[index(Param::voice_glide)]=.1;voice.noteOn(70,100,true,v,0,0,false,tuning.table.pitch[70]-70);for(unsigned n=0;n<rate/5;n++)voice.beginFrame(v);CHECK(voice.pitch()==Catch::Approx(tuning.table.pitch[70]));v[index(Param::voice_glide)]=0;
  }
  std::cout<<"M10_TUNING worstPitchErrorCents="<<worst<<" configurations=12\n";
}

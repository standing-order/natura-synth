#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "Engine.h"
#include "patch/Document.h"
#include "tuning/Files.h"
#include "Spectrum.h"
#include <iostream>
using namespace natura;
namespace {
auto packet(){std::array<double,tuning::externalValues> a{};for(unsigned c=0;c<17;c++)for(unsigned n=0;n<128;n++){const auto i=(c*128+n)*2;a[i]=(c?444+c-1:432)*std::exp2((double(n)-69)/12);a[i+1]=1;}a[(2*128+61)*2+1]=0;return a;}
void advance(Engine& e,unsigned n){while(n){const auto k=std::min(n,128u);REQUIRE(e.render(k));n-=k;}}
}
TEST_CASE("MTS packets validate atomically and preserve all channel tables in files and snapshots","[tuning][mts][documents]"){
 auto values=packet();tuning::State state;REQUIRE(tuning::externalState(values.data(),values.size(),state));CHECK(state.valid());CHECK_FALSE(state.standard());CHECK(state.table.notePitch(69,16)==Catch::Approx(69+12*std::log2(432./440.)));
 for(unsigned c=0;c<16;c++)CHECK(state.table.notePitch(69,c)==Catch::Approx(69+12*std::log2((444.+c)/440.)));
 const auto before=state;for(double invalid:{-1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN(),0.,1000001.}){values[0]=invalid;CHECK_FALSE(tuning::externalState(values.data(),values.size(),state));CHECK(state==before);}values=packet();values[1]=.5;CHECK_FALSE(tuning::externalState(values.data(),values.size(),state));CHECK_FALSE(tuning::externalState(values.data(),values.size()-1,state));
 auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();patch::Documents::initialize(*a);a->session.tuning=before;std::string error;
 for(bool project:{false,true}){a->project=project;const auto text=patch::Documents::write(*a);REQUIRE(patch::Documents::read(text,*b,error));CHECK(a->session==b->session);CHECK(text==patch::Documents::write(*b));json::Value root;json::Parser parser;REQUIRE(parser.read(text,root));CHECK(root.get("schemaVersion")->number==3);root.set("schemaVersion",json::Value(2.));CHECK_FALSE(patch::Documents::read(json::write(root),*b,error));}
 auto bytes=std::make_unique<std::array<double,SessionCodec::capacity>>();const auto size=SessionCodec::write(a->session,bytes->data(),bytes->size());REQUIRE(size>0);REQUIRE(SessionCodec::read(b->session,bytes->data(),size));CHECK(a->session==b->session);std::cout<<"M10_MTS snapshotDoubles="<<size<<" capacity="<<bytes->size()<<" sessionBytes="<<sizeof(Session)<<'\n';
 REQUIRE(tuning::readScale("five\n5\n240.0\n480.0\n720.0\n960.0\n2/1\n",state,error));CHECK_FALSE(state.table.external);CHECK(state.valid());
 a->session.tuning=state;const auto legacySize=SessionCodec::write(a->session,bytes->data(),bytes->size());(*bytes)[0]=6;
 REQUIRE(SessionCodec::read(b->session,bytes->data(),legacySize-1));CHECK(b->session.tuning==state);
}
TEST_CASE("MTS channel pitches filtering and topology changes work at every rate and quality","[tuning][mts]"){
 const auto values=packet();tuning::State state;REQUIRE(tuning::externalState(values.data(),values.size(),state));double worst=0;
 Values p;for(unsigned i=0;i<parameters.size();i++)p[i]=parameters[i].initial;p[index(Param::voice_dna)]=0;
 for(unsigned rate:{44100u,48000u,96000u,192000u})for(unsigned factor:{2u,4u,8u})for(unsigned c=0;c<20;c++){
  auto bank=std::make_unique<VoiceBank>();bank->prepare(rate,factor);bank->setTuning(state.table);bank->noteOn(61,100,c,p);CHECK((bank->heldMask(1)&(1u<<29))==(c==1?0:(1u<<29)));bank->allNotesOff(true);bank->noteOn(69,100,c,p);
  bank->frame(p,std::array<Performance,VoiceBank::channels>{},0);
  const double expected=c<16?444+c:432;const double cents=std::abs(1200*std::log2(bank->voiceFrequency(0)/expected));worst=std::max(worst,cents);CHECK(cents<.01);
  auto copy=std::make_unique<VoiceBank>();copy->remap(*bank,Topology::from(p),p);CHECK(copy->pitch()==Catch::Approx(bank->pitch()));
 }
 std::cout<<"M10_MTS worstPitchErrorCents="<<worst<<" configurations=240\n";
}
TEST_CASE("Live MTS changes retain transport and avoid undo flooding with a quiet crossfade","[tuning][mts][clicks]"){
 auto e=std::make_unique<Engine>();REQUIRE(e->prepare(48000));e->loadBasicPatch(4);e->setPower(true);e->noteOn(48,100);auto data=packet();tuning::State state;REQUIRE(tuning::externalState(data.data(),data.size(),state));const auto undo=e->undoCount();std::vector<double> audio(48000);
 for(unsigned i=0;i<audio.size();i++){if(i==12000||i==24000){const auto beat=e->transportClock().beat();REQUIRE(e->applyTuning(state,false,true));CHECK(e->transportClock().beat()==beat);CHECK(e->undoCount()==undo);}REQUIRE(e->render(1));audio[i]=e->left()[0];}
 const double residual=20*std::log10(measurement::highpassPeak(audio));std::cout<<"M10_MTS clickResidualDb="<<residual<<'\n';CHECK(residual< -50);
 REQUIRE(e->applyTuning({},true));advance(*e,1000);REQUIRE(e->undo());CHECK(e->tuningState().table.external);
}

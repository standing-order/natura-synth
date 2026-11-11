#include <catch2/catch_test_macros.hpp>
#include "Engine.h"
#include "patch/Document.h"
#include "patch/Factory.h"
#include "selection/SoundHost.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <catch2/catch_approx.hpp>
#include "Spectrum.h"
using namespace natura;
TEST_CASE("Public project JSON retains every portable session field","[documents]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));REQUIRE(engine->loadSongFixture());engine->render(512);
  auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();engine->captureSession(a->session);a->session.mappings[0]={index(Param::filter_cutoff),24,16,0,.1,.9};a->project=true;a->metadata.name="Earth 🌱 \"air\"";a->metadata.tags={"Warm","Poly"};a->metadata.parentIds={"a","b"};a->metadata.rating=4;a->metadata.favorite=true;
  const auto text=patch::Documents::write(*a);REQUIRE_FALSE(text.empty());std::string error;REQUIRE(patch::Documents::read(text,*b,error));CHECK(error.empty());CHECK(a->metadata==b->metadata);CHECK(a->session==b->session);CHECK(text==patch::Documents::write(*b));
  REQUIRE(engine->prepare(48000));REQUIRE(engine->restoreSession(b->session));auto c=std::make_unique<Session>();engine->captureSession(*c);for(unsigned i=0;i<parameters.size();i++){INFO(parameters[i].id);CHECK(c->values[i]==b->session.values[i]);}CHECK(c->plan==b->session.plan);CHECK(c->patterns==b->session.patterns);CHECK(c->mappings==b->session.mappings);CHECK(c->songMode==b->session.songMode);CHECK(*c==b->session);
}
TEST_CASE("Preset loading preserves project clock and patterns unless requested","[documents]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));auto live=std::make_unique<Session>();engine->captureSession(*live);auto preset=std::make_unique<patch::Document>();engine->captureSession(preset->session);preset->session.values[index(Param::filter_cutoff)]=400;preset->session.values[index(Param::clock_tempo)]=90;preset->session.patterns[0].steps[0].notes[0]=77;const auto before=*live;
  patch::mergePreset(*live,*preset,false);CHECK(live->values[index(Param::filter_cutoff)]==400);CHECK(live->values[index(Param::clock_tempo)]==before.values[index(Param::clock_tempo)]);CHECK(live->patterns==before.patterns);patch::mergePreset(*live,*preset,true);CHECK(live->patterns[0].steps[0].notes[0]==77);
}
TEST_CASE("JSON boundary rejects ambiguity and malformed data","[documents]"){
  for(auto bad:{"{\"a\":1,\"a\":2}","[01]","[1,]","1e999","NaN","\"\\ud800\"","\"\\udc00\"","true false","[.5]","[+1]"}){json::Parser parser;json::Value value;CHECK_FALSE(parser.read(bad,value));}
  json::Parser parser;json::Value value;REQUIRE(parser.read("{\"name\":\"\\ud83c\\udf31\",\"n\":-0.125e2}",value));CHECK(value.get("name")->text=="🌱");CHECK(value.get("n")->number==-12.5);
  std::string deep(60,'[');deep+="0";deep+=std::string(60,']');CHECK_FALSE(parser.read(deep,value));CHECK_FALSE(parser.read(std::string(json::Parser::maximumBytes+1,' '),value));CHECK_FALSE(parser.read(std::string("\"\xc0\x80\""),value));
}
TEST_CASE("All legacy parameter versions migrate by stable ID","[documents]"){
  auto source=std::make_unique<patch::Document>(),result=std::make_unique<patch::Document>();patch::Documents::initialize(*source);source->session.values[index(Param::filter_cutoff)]=1234.5;std::string error;json::Parser parser;json::Value root;REQUIRE(parser.read(patch::Documents::write(*source),root));
  for(unsigned v=1;v<=parameterSchemaVersion;v++){auto fixture=root;fixture.set("parameterSchemaVersion",json::Value(double(v)));if(v<parameterSchemaVersion){json::Value params=json::Value::map();params.set("filter.cutoff",*root.get("parameters")->get("filter.cutoff"));fixture.set("parameters",std::move(params));}REQUIRE(patch::Documents::read(json::write(fixture),*result,error));CHECK(result->session.values[index(Param::filter_cutoff)]==1234.5);CHECK(result->session.values[index(Param::fx_reverb_mix)]==parameters[index(Param::fx_reverb_mix)].initial);}
  root.set("schemaVersion",json::Value(0.));auto old=json::Value::map();old.set("filter.cutoff",json::Value(432.));root.set("values",std::move(old));REQUIRE(patch::Documents::read(json::write(root),*result,error));CHECK(result->session.values[index(Param::filter_cutoff)]==432);
  root.set("schemaVersion",json::Value(999.));CHECK_FALSE(patch::Documents::read(json::write(root),*result,error));
}
TEST_CASE("Public file values and identities are validated before applying","[documents]"){
  auto d=std::make_unique<patch::Document>();patch::Documents::initialize(*d);json::Parser parser;json::Value root;REQUIRE(parser.read(patch::Documents::write(*d),root));std::string error;
  auto bad=root;auto params=*bad.get("parameters");auto value=*params.get("filter.cutoff");value.set("unit",json::Value(std::string_view("wrong")));params.set("filter.cutoff",value);bad.set("parameters",params);CHECK_FALSE(patch::Documents::read(json::write(bad),*d,error));
  value.set("unit",json::Value(std::string_view("Hz")));value.set("value",json::Value(999999.));params.set("filter.cutoff",value);bad.set("parameters",params);CHECK_FALSE(patch::Documents::read(json::write(bad),*d,error));
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));auto session=std::make_unique<Session>();engine->captureSession(*session);auto bytes=std::make_unique<std::array<double,SessionCodec::capacity>>();const auto count=SessionCodec::write(*session,bytes->data(),bytes->size());REQUIRE(count);REQUIRE(SessionCodec::read(*session,bytes->data(),count));
}
TEST_CASE("Sound genetics are seeded preserve locks and protect performance settings","[m8][selection]"){
  auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();REQUIRE(patch::factoryRecipe(0,*a));REQUIRE(patch::factoryRecipe(8,*b));auto first=std::make_unique<Session>(),repeat=std::make_unique<Session>();
  for(unsigned lock=0;lock<6;lock++)for(unsigned trial=1;trial<=20;trial++){std::uint32_t one=trial,two=trial;selection::mutateSound(a->session,*first,100,1u<<lock,one);selection::mutateSound(a->session,*repeat,100,1u<<lock,two);CHECK(*first==*repeat);CHECK(SessionCodec::validate(*first));for(unsigned i=0;i<parameters.size();i++){if(selection::mutations[i].group==lock||!selection::mutations[i].enabled||!selection::soundParameter(i))CHECK(first->values[i]==a->session.values[i]);if(selection::mutations[i].maxSteps)CHECK(std::abs(first->values[i]-a->session.values[i])<=1);}}
  std::uint32_t seed=123;selection::breedSound(a->session,b->session,*first,63,false,seed);CHECK(*first==a->session);
}
TEST_CASE("Evolve interpolates continuous values switches discrete genes and fades unequal routes","[m8][evolve]"){
  auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();patch::Documents::initialize(*a);patch::Documents::initialize(*b);a->session.values[index(Param::filter_cutoff)]=100;b->session.values[index(Param::filter_cutoff)]=1000;a->session.values[index(Param::osc1_range)]=1;b->session.values[index(Param::osc1_range)]=3;
  auto& morph=a->session.morph;morph.active=true;morph.a=selection::sound(a->session);morph.b=selection::sound(b->session);std::array<double,parameters.size()> out{};selection::morphValues(morph,.25,a->session.values,out);CHECK(out[index(Param::filter_cutoff)]==325);CHECK(out[index(Param::osc1_range)]==1);selection::morphValues(morph,.5,a->session.values,out);CHECK(out[index(Param::osc1_range)]==3);
  morph.a.plan.setRoute(0,static_cast<unsigned>(mod::Source::Constant),index(Param::filter_cutoff),0,0);morph.b.plan.setRoute(0,static_cast<unsigned>(mod::Source::Constant),index(Param::filter_drive),0,0);morph.a.values[index(Param::matrix1_amount)]=.2;morph.b.values[index(Param::matrix1_amount)]=.4;
  auto plan=selection::morphPlan(morph);plan.blendT=.25;mod::VoiceMod voice;voice.prepare(48000,0);std::array<mod::Lfo,2> lfos{};selection::morphValues(morph,.25,a->session.values,out);for(unsigned i=0;i<128;i++)voice.frame(out,plan,lfos);CHECK(voice.effective[index(Param::filter_cutoff)]==Catch::Approx(mod::physical(index(Param::filter_cutoff),mod::normalized(index(Param::filter_cutoff),325)+.15)).epsilon(.000001));CHECK(voice.effective[index(Param::filter_drive)]==Catch::Approx(1.));
  a->project=true;std::string error;const auto text=patch::Documents::write(*a);REQUIRE(patch::Documents::read(text,*b,error));CHECK(a->session==b->session);
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));REQUIRE(engine->restoreSession(a->session));engine->setPower(true);engine->noteOn(48,100);for(unsigned i=0;i<100;i++){REQUIRE(engine->setParameter(index(Param::selection_evolve),i/99.f));REQUIRE(engine->render(128));CHECK(std::isfinite(engine->peak()));}auto state=std::make_unique<Session>();engine->captureSession(*state);CHECK(state->morph.active);REQUIRE(engine->setParameter(index(Param::filter_cutoff),1200));engine->captureSession(*state);CHECK_FALSE(state->morph.active);
}
TEST_CASE("Factory files retain 64 original recipes and pass both audible fitness checks","[m8][factory]"){
  const auto root=std::filesystem::path(__FILE__).parent_path().parent_path().parent_path();auto d=std::make_unique<patch::Document>();auto engine=std::make_unique<Engine>();selection::SoundFitness meter;double minimum=1,maximum=0,dc=0;unsigned count=0;
  for(unsigned i=0;i<64;i++){const std::string id="factory-"+(i<10?std::string("0"):std::string{})+std::to_string(i);std::ifstream input(root/"web/public/presets"/(id+".natura"));REQUIRE(input.good());std::string text((std::istreambuf_iterator<char>(input)),{}),error;REQUIRE(patch::Documents::read(text,*d,error));CHECK(d->metadata.name==patch::factoryNames[i]);CHECK(d->metadata.needsListeningReview);for(const auto& label:d->session.plan.labels)CHECK(label[0]!=0);
    for(bool demo:{false,true}){REQUIRE(meter.begin(*engine,d->session,48000,demo));while(meter.render(*engine)){}CHECK(meter.value(5)==1);CHECK(meter.value(0)>=std::pow(10.,selection::factoryPeakMinimumDb/20));for(unsigned c=0;c<selection::categoryNames.size();c++)if(d->metadata.category==selection::categoryNames[c])CHECK(std::abs(meter.value(7)-selection::categoryLufsTargets[c])<=3);minimum=std::min(minimum,meter.value(0));maximum=std::max(maximum,meter.value(2));dc=std::max(dc,meter.value(3));++count;}}
  std::cout<<"M8_FACTORY presets=64 auditions="<<count<<" minPeak="<<minimum<<" maxPreLimiter="<<maximum<<" maxDc="<<dc<<'\n';
}
TEST_CASE("The loudness meter implements stereo K weighting and both gates","[m8][loudness]"){
  selection::Loudness48 meter;meter.reset();for(unsigned i=0;i<48000;i++){const double sample=.1*std::sin(2*3.141592653589793*1000*i/48000);meter.sample(sample,sample);}CHECK(meter.integrated()==Catch::Approx(-20).margin(.05));meter.reset();for(unsigned i=0;i<48000;i++)meter.sample(0,0);CHECK(meter.integrated()==-200);
}
TEST_CASE("Evolve's discrete filter changes crossfade below the click residual gate","[m8][evolve][clicks]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));engine->loadBasicPatch(4);auto a=std::make_unique<Session>(),b=std::make_unique<Session>();engine->captureSession(*a);*b=*a;b->values[index(Param::filter_mode)]=3;b->values[index(Param::filter_cutoff)]=900;REQUIRE(engine->enableEvolve(*a,*b,true));engine->setPower(true);engine->noteOn(48,100,4800);engine->noteOff(48,40000);std::vector<double> audio(48000);
  for(unsigned i=0;i<audio.size();i++){if(i==16000)REQUIRE(engine->setParameter(index(Param::selection_evolve),1));if(i==28000)REQUIRE(engine->setParameter(index(Param::selection_evolve),0));REQUIRE(engine->render(1));audio[i]=engine->left()[0];}const double residual=20*std::log10(measurement::highpassPeak(audio));std::cout<<"M8_EVOLVE clickResidualDb="<<residual<<'\n';CHECK(residual<-50);
}
TEST_CASE("Preset MIDI maps follow stable sound identities and preserve global mappings","[m8][documents]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();REQUIRE(patch::factoryRecipe(0,*a));REQUIRE(patch::factoryRecipe(8,*b));CHECK(a->session.mappingScope!=b->session.mappingScope);a->session.mappings[0]={index(Param::filter_cutoff),20,16,a->session.mappingScope,.1,.3};REQUIRE(engine->applyPrepared(a->session,false,false));engine->midi(0xb0,20,127);engine->render(128);CHECK(engine->target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.3)).epsilon(.000001));
  REQUIRE(engine->applyPrepared(b->session,false,false));const double target=engine->target(index(Param::filter_cutoff));engine->midi(0xb0,20,127);engine->render(128);CHECK(engine->target(index(Param::filter_cutoff))==target);REQUIRE(engine->applyPrepared(a->session,false,false));engine->midi(0xb0,20,0);engine->render(128);CHECK(engine->target(index(Param::filter_cutoff))==Catch::Approx(mod::physical(index(Param::filter_cutoff),.1)).epsilon(.000001));
}
TEST_CASE("Every committed file migration fixture reads and canonicalizes without loss","[m8][documents]"){
  const auto directory=std::filesystem::path(__FILE__).parent_path().parent_path()/"fixtures/documents";auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>();unsigned count=0;for(const auto& entry:std::filesystem::directory_iterator(directory)){if(entry.path().extension()!=".natura")continue;std::ifstream file(entry.path());std::string text((std::istreambuf_iterator<char>(file)),{}),error;INFO(entry.path().filename().string());REQUIRE(patch::Documents::read(text,*a,error));const auto canonical=patch::Documents::write(*a);REQUIRE(patch::Documents::read(canonical,*b,error));CHECK(a->session==b->session);CHECK(a->metadata==b->metadata);++count;}CHECK(count==9);
}
TEST_CASE("Maximum selection trim preserves the pre-limiter numeric safety ceiling","[m8][stability]"){
  auto engine=std::make_unique<Engine>();REQUIRE(engine->prepare(48000));engine->loadBasicPatch(11);engine->setParameter(index(Param::master_volume),1);engine->setParameter(index(Param::selection_gain),parameters[index(Param::selection_gain)].maximum);engine->setParameter(index(Param::master_limiter),0);engine->setPower(true);engine->holdFixture();double peak=0;for(unsigned i=0;i<48000;i+=128){REQUIRE(engine->render(128));for(unsigned f=0;f<128;f++)CHECK(std::isfinite(engine->left()[f]));peak=std::max(peak,engine->preLimiterPeak());}CHECK(peak<=3.981071705535);for(double value:{-3.,-.3,0.,.3,3.})CHECK(dsp::limiterInput(value)==value);std::cout<<"M8_TRIM preLimiterPeak="<<peak<<'\n';
}

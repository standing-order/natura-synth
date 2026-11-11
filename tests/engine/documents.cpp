#include <catch2/catch_test_macros.hpp>
#include "Engine.h"
#include "patch/Document.h"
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

#include "patch/Factory.h"
#include "tuning/Files.h"
#include "selection/SoundGenome.h"
#include "selection/SoundHost.h"
#include "io/Wav.h"
#include "OfflineHost.h"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace natura;
bool output(const std::filesystem::path& path,std::string_view text){std::ofstream stream(path,std::ios::binary);stream.write(text.data(),text.size());return bool(stream);}
bool breed(const std::filesystem::path& directory){
  std::filesystem::create_directories(directory);auto a=std::make_unique<patch::Document>(),b=std::make_unique<patch::Document>(),child=std::make_unique<patch::Document>();auto engine=std::make_unique<Engine>();auto sounds=std::make_unique<selection::SoundHost>();selection::SoundFitness meter;
  if(!patch::factoryRecipe(0,*a)||!patch::factoryRecipe(8,*b)||!patch::factoryNormalize(*a,*engine,meter)||!patch::factoryNormalize(*b,*engine,meter))return false;
  if(!output(directory/"sound-parent-a.natura",patch::Documents::write(*a))||!output(directory/"sound-parent-b.natura",patch::Documents::write(*b)))return false;sounds->base=a->session;sounds->second=b->session;
  if(!meter.begin(*engine,a->session,48000))return false;while(meter.render(*engine)){}const double reference=meter.value(1);unsigned count=0;std::vector<Session> children;children.reserve(8);auto metrics=json::Value::list();
  for(unsigned attempt=0;attempt<selection::attempts&&count<8;attempt++){
    *child=*a;if(!sounds->candidate(child->session,1,0,35,0,false,123+attempt*7919))continue;
    const auto audition=[&](){if(!meter.begin(*engine,child->session,48000))return false;while(meter.render(*engine)){}return meter.value(5)!=0;};if(!audition())continue;for(unsigned pass=0;pass<selection::matchPasses&&!meter.matched(reference);pass++){if(!meter.match(child->session,reference)||!audition())break;}if(!meter.value(5)||!meter.matched(reference))continue;bool duplicate=false;for(const auto& previous:children)duplicate|=previous==child->session;if(duplicate)continue;children.push_back(child->session);
    ++count;child->metadata.id="m8-sound-child-"+std::to_string(count);child->metadata.name="Crown Crossing "+std::to_string(count);child->metadata.parentIds={a->metadata.id,b->metadata.id};child->metadata.description="Original offspring of Tar Pit and Apex Predator; seeded group crossover with small mutation, rendered for one second and loudness matched before acceptance.";child->session.mappingScope=patch::scopeId(child->metadata.id);if(!output(directory/("sound-child-"+std::to_string(count)+".natura"),patch::Documents::write(*child)))return false;auto m=json::Value::map();m.set("kind",json::Value(std::string_view("sound")));m.set("child",json::Value(double(count)));m.set("rmsRatio",json::Value(meter.value(1)/reference));m.set("peak",json::Value(meter.value(0)));m.set("preLimiterPeak",json::Value(meter.value(2)));m.set("dc",json::Value(meter.value(3)));metrics.array.push_back(std::move(m));
  }if(count!=8)return false;
  auto patterns=std::make_unique<OfflineHost>();if(!engine->prepare(48000)||!engine->loadSequence(1)||!patterns->snapshot(*engine))return false;patterns->base=patterns->staging;
  a->session=patterns->base;a->project=true;a->metadata.id="m8-pattern-parent-a";a->metadata.name="Pattern Parent A";a->metadata.category="Sequence";a->metadata.parentIds.clear();a->metadata.description="Original accented, swung pattern from the sequencer test library.";b->session=patterns->base;b->session.pattern=1;b->project=true;b->metadata=a->metadata;b->metadata.id="m8-pattern-parent-b";b->metadata.name="Pattern Parent B";b->metadata.description="The same rhythmic genes in an upper register.";
  if(!output(directory/"pattern-parent-a.naturaproj",patch::Documents::write(*a))||!output(directory/"pattern-parent-b.naturaproj",patch::Documents::write(*b)))return false;
  if(!patterns->fitnessBegin(*engine,48000))return false;while(patterns->fitnessRender(*engine)){}const auto patternRms=patterns->fitness(1);count=0;
  for(unsigned attempt=0;attempt<seq::fitnessAttempts&&count<8;attempt++){
    if(!patterns->candidate(1,0,1,35,0,123+attempt*7919)||!patterns->fitnessBegin(*engine,48000))return false;while(patterns->fitnessRender(*engine)){}if(!patterns->fitness(5))continue;for(unsigned pass=0;pass<seq::fitnessMatchPasses&&!patterns->matched(patternRms);pass++){if(!patterns->match(patternRms)||!patterns->fitnessBegin(*engine,48000))break;while(patterns->fitnessRender(*engine)){}}if(!patterns->fitness(5)||!patterns->matched(patternRms))continue;
    ++count;*child=*a;child->session=patterns->staging;child->metadata.id="m8-pattern-child-"+std::to_string(count);child->metadata.name="Rhythm Branch "+std::to_string(count);child->metadata.parentIds={a->metadata.id,b->metadata.id};if(!output(directory/("pattern-child-"+std::to_string(count)+".naturaproj"),patch::Documents::write(*child)))return false;auto m=json::Value::map();m.set("kind",json::Value(std::string_view("pattern")));m.set("child",json::Value(double(count)));m.set("rmsRatio",json::Value(patterns->fitness(1)/patternRms));m.set("peak",json::Value(patterns->fitness(0)));m.set("preLimiterPeak",json::Value(patterns->fitness(2)));m.set("dc",json::Value(patterns->fitness(3)));metrics.array.push_back(std::move(m));
  }
  *child=*a;child->session.morph.active=true;child->session.morph.a=selection::sound(sounds->base);child->session.morph.b=selection::sound(sounds->second);child->metadata.id="m8-evolve-habitat";child->metadata.name="Evolve Habitat";child->metadata.parentIds={"factory-00","factory-08"};child->metadata.description="Tar Pit morphs into Apex Predator through sixteen parameter locks. Continuous genes interpolate; discrete changes and unequal routes crossfade.";auto& pattern=child->session.patterns[0];pattern.lockParameters[0]=index(Param::selection_evolve);for(unsigned i=0;i<pattern.length();i++){pattern.steps[i].locked[0]=true;pattern.steps[i].locks[0]=mod::physical(index(Param::selection_evolve),double(i)/(pattern.length()-1));}if(!output(directory/"evolve-habitat.naturaproj",patch::Documents::write(*child)))return false;
  return count==8&&output(directory/"breed-fitness.json",json::write(metrics));
}
// Portable authoring/measurement path; output is canonical Natura JSON.
bool tune(const char* source,const char* scale,const char* mapping){
  const auto read=[](const char* path,unsigned maximum,std::string& text){std::ifstream stream(path,std::ios::binary);if(!stream)return false;text.assign(maximum+1,'\0');stream.read(text.data(),text.size());const auto count=stream.gcount();if(count>maximum)return false;text.resize(count);return true;};
  std::string text,error;auto d=std::make_unique<patch::Document>();
  if(!read(source,json::Parser::maximumBytes,text)||!patch::Documents::read(text,*d,error)){std::cerr<<error<<'\n';return false;}
  for(bool isScale:{true,false}){const auto* path=isScale?scale:mapping;if(std::string_view(path)=="-")continue;
    if(!read(path,tuning::maximumFileBytes,text)){std::cerr<<"Tuning file exceeds 64 KiB or cannot be read.\n";return false;}
    if(isScale?!tuning::readScale(text,d->session.tuning,error):!tuning::readMapping(text,d->session.tuning,error)){std::cerr<<error<<'\n';return false;}
  }
  std::cout<<patch::Documents::write(*d);return true;
}
int main(int argc,char** argv){
  if(argc==5&&std::string_view(argv[1])=="tune")return tune(argv[2],argv[3],argv[4])?0:1;
  if(argc==3&&std::string_view(argv[1])=="validate"){std::ifstream input(argv[2],std::ios::binary);if(!input)return 1;std::string text(json::Parser::maximumBytes+1,'\0');input.read(text.data(),text.size());if(input.gcount()>static_cast<std::streamsize>(json::Parser::maximumBytes))return 1;text.resize(input.gcount());auto d=std::make_unique<patch::Document>();std::string error;if(!patch::Documents::read(text,*d,error)){std::cerr<<error<<'\n';return 1;}std::cout<<patch::Documents::write(*d);return 0;}
  if(argc==3&&std::string_view(argv[1])=="breed")return breed(argv[2])?0:1;
  if(argc!=3||std::string_view(argv[1])!="factory"){std::cerr<<"Usage: natura-library factory|breed <directory>, validate <file>, or tune <Natura file> <scl or -> <kbm or ->\n";return 1;}
  const std::filesystem::path directory=argv[2];std::filesystem::create_directories(directory);auto document=std::make_unique<patch::Document>();auto engine=std::make_unique<Engine>();selection::SoundFitness meter;json::Value index=json::Value::list(),metrics=json::Value::list();
  for(unsigned i=0;i<patch::factoryNames.size();i++){
    if(!patch::factoryRecipe(i,*document)||!patch::factoryNormalize(*document,*engine,meter)){std::cerr<<"Factory fitness failed: "<<i<<" "<<patch::factoryNames[i]<<" gain="<<document->session.values[natura::index(Param::selection_gain)]<<" peak="<<meter.value(0)<<" pre="<<meter.value(2)<<" lufs="<<meter.value(7)<<'\n';return 1;}
    const auto text=patch::Documents::write(*document);if(text.empty()||!output(directory/(document->metadata.id+".natura"),text))return 1;
    auto entry=patch::Documents::metadata(document->metadata);entry.set("factory",json::Value(true));entry.set("project",json::Value(false));entry.set("lastUsed",json::Value(0.));entry.set("url",json::Value(std::string("/presets/")+document->metadata.id+".natura"));index.array.push_back(std::move(entry));
    for(bool demo:{false,true}){if(!meter.begin(*engine,document->session,48000,demo))return 1;while(meter.render(*engine)){}auto measurement=json::Value::map();measurement.set("id",json::Value(document->metadata.id));measurement.set("category",json::Value(document->metadata.category));measurement.set("demo",json::Value(demo));measurement.set("lufs",json::Value(meter.value(7)));for(unsigned kind=0;kind<6;kind++)measurement.set(std::array<std::string_view,6>{"peak","rms","preLimiterPeak","dc","frames","pass"}[kind],json::Value(meter.value(kind)));metrics.array.push_back(std::move(measurement));}
    std::cerr<<i+1<<"/64 "<<document->metadata.name<<'\n';
  }
  if(!output(directory/"index.json",json::write(index))||!output(directory/"fitness.json",json::write(metrics)))return 1;std::cout<<"64 presets, 128 fitness measurements\n";
}

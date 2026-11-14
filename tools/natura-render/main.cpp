#include "Engine.h"
#include "patch/BasicPatches.h"
#include "seq/Fixtures.h"
#include "fx/Fixtures.h"
#include "seq/MidiPattern.h"
#include "io/Export.h"
#include "io/Wav.h"
#include "patch/Document.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
namespace {
void u16(std::ofstream& s,std::uint16_t v){const char b[]{char(v),char(v>>8)};s.write(b,2);}
void u32(std::ofstream& s,std::uint32_t v){u16(s,v&65535);u16(s,v>>16);}
}
int main(int argc,char** argv){
  static_assert(std::endian::native==std::endian::little);
  unsigned rate=48000,block=128,patch=0,factor=8,seed=1,note=48,channel=16,sequence=~0u,effect=~0u;double seconds=6,warmup=0,stopAt=-1;
  std::string wav,raw,rawRight,midiIn,midiOut,documentFile;bool song=false,offline=false,benchmark=false,diagnostic=false,demo=false,qualitySet=false,fadeOut=false,seedSet=false;unsigned bars=4;
  std::vector<std::pair<unsigned,float>> overrides;
  for(int i=1;i<argc;i++){
    const std::string arg=argv[i];
    if(arg=="--song"){song=true;continue;}
    if(arg=="--init"){patch=0;continue;}
    if(arg=="--offline"){offline=true;continue;}
    if(arg=="--benchmark"){benchmark=true;continue;}
    if(arg=="--catalog"){
      std::cout<<"[";
      for(unsigned p=0;p<natura::basicPatches.size();p++){if(p)std::cout<<",";std::cout<<"{\"index\":"<<p<<",\"name\":"<<std::quoted(natura::basicPatches[p].name)<<",\"description\":"<<std::quoted(natura::basicPatches[p].description)<<"}";}
      std::cout<<"]\n";return 0;
    }
    if(arg=="--diagnostic"){diagnostic=true;continue;}
    if(arg=="--demo"){demo=true;continue;}
    if(arg=="--fade-out"){fadeOut=true;continue;}
    if(i+1>=argc){std::cerr<<"Missing argument\n";return 1;}
    const std::string value=argv[++i];
    try{
      if(arg=="--sr")rate=std::stoul(value);
      else if(arg=="--block")block=std::stoul(value);
      else if(arg=="--seconds")seconds=std::stod(value);
      else if(arg=="--warmup")warmup=std::stod(value);
      else if(arg=="--sequence")sequence=std::stoul(value);
      else if(arg=="--fx")effect=std::stoul(value);
      else if(arg=="--stop-at")stopAt=std::stod(value);
      else if(arg=="--patch")patch=std::stoul(value);
      else if(arg=="--seed"){seed=std::stoul(value);seedSet=true;}
      else if(arg=="--preset"||arg=="--project")documentFile=value;
      else if(arg=="--bars")bars=std::stoul(value);
      else if(arg=="--note")note=std::stoul(value);
      else if(arg=="--quality"){if(value!="eco" && value!="high" && value!="ultra")return 1;factor=value=="ultra"?8:value=="eco"?2:4;qualitySet=true;}
      else if(arg=="--midi-in"||arg=="--midi")midiIn=value;
      else if(arg=="--midi-out")midiOut=value;
      else if(arg=="--out")wav=value;
      else if(arg=="--raw")raw=value;
      else if(arg=="--channel")channel=std::stoul(value);
      else if(arg=="--raw-right")rawRight=value;
      else if(arg=="--param"){
        const auto equals=value.find('=');bool found=false;
        if(equals==std::string::npos)return 1;
        for(unsigned n=0;n<natura::parameters.size();n++)if(natura::parameters[n].id==value.substr(0,equals)){
          overrides.emplace_back(n,std::stof(value.substr(equals+1)));found=true;break;
        }
        if(!found){std::cerr<<"Unknown parameter\n";return 1;}
      }else{std::cerr<<"Unknown option: "<<arg<<'\n';return 1;}
    }catch(...){std::cerr<<"Invalid argument for "<<arg<<'\n';return 1;}
  }
  if(!block || block>natura::Engine::maxBlock || !std::isfinite(seconds) || seconds<=0 || seconds>600 || note>127 || channel>16 || !std::isfinite(warmup) || warmup<0 || warmup>60 || (warmup>0 && !benchmark))return 1;
  if(benchmark&&!qualitySet)factor=4;
  natura::Engine engine;if(!engine.prepare(rate,factor) || !(effect!=~0u?engine.loadEffectFixture(effect):sequence==~0u?engine.loadBasicPatch(patch):engine.loadSequence(sequence)))return 1;
  if(song&&!engine.loadSongFixture())return 1;
  if(!documentFile.empty()){std::ifstream input(documentFile,std::ios::binary);if(!input)return 1;std::string text(natura::json::Parser::maximumBytes+1,'\0');input.read(text.data(),text.size());const auto count=input.gcount();if(count>static_cast<std::streamsize>(natura::json::Parser::maximumBytes))return 1;text.resize(count);auto document=std::make_unique<natura::patch::Document>();std::string error;if(!natura::patch::Documents::read(text,*document,error)){std::cerr<<error<<'\n';return 1;}if(!engine.restoreSession(document->session))return 1;if(document->project||demo){sequence=document->session.pattern;song=document->session.songMode;}if(!seedSet)seed=document->session.seed;if(qualitySet)engine.setParameter(natura::index(natura::Param::quality_mode),factor==8?2:factor==2?0:1);}
  for(const auto& [id,value]:overrides)if(!engine.setParameter(id,value))return 1;
  if(diagnostic)engine.setParameter(natura::index(natura::Param::test_enabled),1);
  engine.setSeed(seed);
  if(!midiIn.empty()){static natura::seq::MidiFile file;std::ifstream input(midiIn,std::ios::binary);if(!input)return 1;input.read(reinterpret_cast<char*>(file.bytes.data()),file.bytes.size());const auto length=input.gcount();if(!input.eof()&&input.peek()!=EOF)return 1;if(!file.read({file.bytes.data(),static_cast<std::size_t>(length)})||!file.toPattern(engine.sequencer().patterns[0])){std::cerr<<"MIDI import could not fit the first 64 steps with four notes and a shared velocity/gate per step. Existing pattern preserved.\n";return 1;}engine.setParameter(natura::index(natura::Param::seq_enabled),1);sequence=0;}
  if(!midiOut.empty()){static natura::seq::MidiFile file;static natura::seq::Sequencer scratch;if(!natura::seq::exportPatternMidi(engine.sequencer().patterns[0],file,scratch,engine.target(natura::index(natura::Param::clock_tempo)),engine.target(natura::index(natura::Param::clock_swing)),engine.target(natura::index(natura::Param::clock_swingdivision))>.5,engine.target(natura::index(natura::Param::seq_accent)),seed,static_cast<unsigned>(engine.target(natura::index(natura::Param::clock_numerator))),2u<<static_cast<unsigned>(engine.target(natura::index(natura::Param::clock_denominator)))))return 1;std::ofstream output(midiOut,std::ios::binary);output.write(reinterpret_cast<const char*>(file.bytes.data()),file.size);if(!output)return 1;}
  if(offline){
    if(wav.empty())return 1;
    static natura::Session source;engine.captureSession(source);if(!engine.prepare(rate,8)||!engine.restoreSession(source))return 1;
    natura::io::Export exporter;if(!exporter.begin(engine,song,bars,rate))return 1;
    std::ofstream output(wav,std::ios::binary);std::array<std::uint8_t,natura::Engine::maxBlock*6> bytes{};output.write(reinterpret_cast<const char*>(bytes.data()),44);unsigned count=0;double peak=0;const auto started=std::chrono::steady_clock::now();
    while((count=exporter.render(engine,block))){peak=std::max<double>(peak,engine.peak());const auto size=natura::io::wavBlock(bytes.data(),engine.left(),engine.right(),count);output.write(reinterpret_cast<const char*>(bytes.data()),size);}
    if(exporter.truncated()||!natura::io::wavHeader(bytes.data(),rate,exporter.frames()))return 1;output.seekp(0);output.write(reinterpret_cast<const char*>(bytes.data()),44);if(!output)return 1;
    const double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();std::cout<<"{\"sampleRate\":"<<rate<<",\"bits\":24,\"channels\":2,\"frames\":"<<exporter.frames()<<",\"contentFrames\":"<<exporter.contentFrames()<<",\"peak\":"<<peak<<",\"wallSeconds\":"<<wall<<",\"eventErrors\":"<<engine.eventErrors()<<"}\n";return 0;
  }
  engine.setPower(true);
  if(song||sequence!=~0u||effect!=~0u){if(!engine.transport(natura::Engine::Transport::Restart))return 1;}
  else if(!diagnostic){
    if(demo){if(!engine.playDemo())return 1;}
    else{if(benchmark)engine.holdFixture();else engine.noteOn(note,100,0,channel);if(!benchmark)engine.noteOff(note,static_cast<unsigned>(rate*seconds*0.7),channel);}
  }
  if(!std::isfinite(stopAt)||stopAt>=seconds||stopAt< -1)return 1;
  const auto stopFrame=stopAt<0?~0u:static_cast<unsigned>(stopAt*rate);
  const auto frames=static_cast<std::uint32_t>(rate*seconds);
  const auto fadeFrames=static_cast<unsigned>(rate*.01);
  if(fadeOut&&(benchmark||frames<fadeFrames))return 1;
  const auto fadeStart=fadeOut?frames-fadeFrames:frames;
  std::vector<float> audio(frames),right(frames);
  for(auto remaining=static_cast<std::uint32_t>(rate*warmup);remaining;){const auto count=std::min(block,remaining);if(!engine.render(count))return 1;remaining-=count;}
  const auto start=std::chrono::steady_clock::now();
  const auto cpuStart=std::clock();
  for(std::uint32_t offset=0;offset<frames;){
    if(offset==stopFrame)engine.transport(natura::Engine::Transport::Stop);
    if(offset==fadeStart)engine.setPower(false);
    const auto count=std::min({block,frames-offset,offset<fadeStart?fadeStart-offset:frames-offset,offset<stopFrame?stopFrame-offset:frames-offset});if(!engine.render(count))return 1;
    std::copy_n(engine.left(),count,audio.data()+offset);std::copy_n(engine.right(),count,right.data()+offset);offset+=count;
  }
  const double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  const double cpuSeconds=static_cast<double>(std::clock()-cpuStart)/CLOCKS_PER_SEC;
  if(!raw.empty()){std::ofstream file(raw,std::ios::binary);file.write(reinterpret_cast<const char*>(audio.data()),frames*4);if(!file)return 1;}
  if(!rawRight.empty()){std::ofstream file(rawRight,std::ios::binary);file.write(reinterpret_cast<const char*>(right.data()),frames*4);if(!file)return 1;}
  if(!wav.empty()){
    std::ofstream file(wav,std::ios::binary);file.write("RIFF",4);u32(file,36+frames*8);file.write("WAVEfmt ",8);
    u32(file,16);u16(file,3);u16(file,2);u32(file,rate);u32(file,rate*8);u16(file,8);u16(file,32);file.write("data",4);u32(file,frames*8);
    for(unsigned i=0;i<frames;i++){const float pair[]{audio[i],right[i]};file.write(reinterpret_cast<const char*>(pair),8);}if(!file)return 1;
  }
  if(benchmark)std::cout<<"{\"audioSeconds\":"<<seconds<<",\"warmupSeconds\":"<<warmup<<",\"renderSeconds\":"<<elapsed<<",\"cpuSeconds\":"<<cpuSeconds<<",\"oneCorePercent\":"<<cpuSeconds/seconds*100<<",\"oversampling\":"<<factor<<"}\n";
  return 0;
}

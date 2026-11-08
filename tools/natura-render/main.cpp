#include "Engine.h"
#include "patch/BasicPatches.h"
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
  unsigned rate=48000,block=128,patch=0,factor=8,seed=1,note=48;double seconds=6,warmup=0;
  std::string wav,raw,rawRight;bool benchmark=false,diagnostic=false,demo=false,qualitySet=false;
  std::vector<std::pair<unsigned,float>> overrides;
  for(int i=1;i<argc;i++){
    const std::string arg=argv[i];
    if(arg=="--benchmark"){benchmark=true;continue;}
    if(arg=="--catalog"){
      std::cout<<"[";
      for(unsigned p=0;p<natura::basicPatches.size();p++){if(p)std::cout<<",";std::cout<<"{\"index\":"<<p<<",\"name\":"<<std::quoted(natura::basicPatches[p].name)<<",\"description\":"<<std::quoted(natura::basicPatches[p].description)<<"}";}
      std::cout<<"]\n";return 0;
    }
    if(arg=="--diagnostic"){diagnostic=true;continue;}
    if(arg=="--demo"){demo=true;continue;}
    if(i+1>=argc){std::cerr<<"Missing argument\n";return 1;}
    const std::string value=argv[++i];
    try{
      if(arg=="--sr")rate=std::stoul(value);
      else if(arg=="--block")block=std::stoul(value);
      else if(arg=="--seconds")seconds=std::stod(value);
      else if(arg=="--warmup")warmup=std::stod(value);
      else if(arg=="--patch")patch=std::stoul(value);
      else if(arg=="--seed")seed=std::stoul(value);
      else if(arg=="--note")note=std::stoul(value);
      else if(arg=="--quality"){if(value!="eco" && value!="high" && value!="ultra")return 1;factor=value=="ultra"?8:value=="eco"?2:4;qualitySet=true;}
      else if(arg=="--out")wav=value;
      else if(arg=="--raw")raw=value;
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
  if(!block || block>natura::Engine::maxBlock || !std::isfinite(seconds) || seconds<=0 || seconds>600 || note>127 || !std::isfinite(warmup) || warmup<0 || warmup>60 || (warmup>0 && !benchmark))return 1;
  if(benchmark&&!qualitySet)factor=4;
  natura::Engine engine;if(!engine.prepare(rate,factor) || !engine.loadBasicPatch(patch))return 1;
  for(const auto& [id,value]:overrides)if(!engine.setParameter(id,value))return 1;
  if(diagnostic)engine.setParameter(natura::index(natura::Param::test_enabled),1);
  engine.setSeed(seed);engine.setPower(true);
  if(!diagnostic){
    if(demo){if(!engine.playDemo())return 1;}
    else{if(benchmark)engine.holdFixture();else engine.noteOn(note,100);if(!benchmark)engine.noteOff(note,static_cast<unsigned>(rate*seconds*0.7));}
  }
  const auto frames=static_cast<std::uint32_t>(rate*seconds);
  std::vector<float> audio(frames),right(frames);
  for(auto remaining=static_cast<std::uint32_t>(rate*warmup);remaining;){const auto count=std::min(block,remaining);if(!engine.render(count))return 1;remaining-=count;}
  const auto start=std::chrono::steady_clock::now();
  const auto cpuStart=std::clock();
  for(std::uint32_t offset=0;offset<frames;){
    const auto count=std::min(block,frames-offset);if(!engine.render(count))return 1;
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

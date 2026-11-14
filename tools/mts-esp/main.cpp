#include "../../third_party/mts-esp/libMTSClient.h"
#include "../../engine/patch/Json.h"
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>
#include <string_view>
namespace {
using Packet=std::array<double,17*128*2>;
bool read(MTSClient* client,Packet& packet){
  if(!MTS_HasMaster(client))return false;
  for(unsigned c=0;c<17;c++)for(unsigned n=0;n<128;n++){
    const auto channel=static_cast<signed char>(c?static_cast<int>(c)-1:-1);const auto note=static_cast<char>(n);
    const bool mapped=!MTS_ShouldFilterNote(client,note,channel);
    const auto at=(c*128+n)*2;const auto f=MTS_NoteToFrequency(client,note,channel);
    if(!std::isfinite(f)||f<0||f>1000000)return false;
    packet[at]=f;packet[at+1]=mapped?1:0;
    if(packet[at+1]&&f==0)return false;
  }
  return MTS_HasMaster(client);
}
}
int main(int argc,char** argv){
  const bool once=argc==2&&std::string_view(argv[1])=="--once";
  if(argc>1&&!once){std::cerr<<"Usage: natura-mts-esp [--once]\n";return 2;}
  auto* client=MTS_RegisterClient();if(!client)return 1;
  do {
    Packet first{},second{};const bool master=read(client,first)&&read(client,second)&&first==second;
    auto root=natura::json::Value::map();root.set("schema",natura::json::Value(1.));root.set("master",natura::json::Value(master));root.set("libraryUpdate",natura::json::Value(MTS_Client_ShouldUpdateLibrary(client)));
    std::string name;if(master){const char* text=MTS_GetScaleName(client);if(text)for(unsigned n=0;n<255&&text[n];n++){const auto c=static_cast<unsigned char>(text[n]);name.push_back(c>=32&&c<127?static_cast<char>(c):' ');}}
    root.set("name",natura::json::Value(name));auto values=natura::json::Value::list();if(master)for(auto v:second)values.array.emplace_back(v);root.set("values",std::move(values));
    std::cout<<natura::json::write(root)<<'\n'<<std::flush;
    if(!once)std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }while(!once&&std::cout.good());
  MTS_DeregisterClient(client);return 0;
}

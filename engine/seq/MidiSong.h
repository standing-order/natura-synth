#pragma once
#include "Song.h"
#include "MidiFile.h"
#include <vector>
namespace natura::seq {
// Streaming SMF writer: memory depends on output bytes, not the number of
// notes in a 64-entry chain. It runs exclusively in an offline host/worker.
class MidiSong {
public:
  std::vector<std::uint8_t> bytes;
  bool write(const Song& song,const std::array<Pattern,patternCount>& patterns,Sequencer& scratch,double bpm,double swing,bool eighth,double accent,std::uint32_t seed,unsigned numerator,unsigned denominator) {
    if(!song.count||song.count>songEntries||!std::isfinite(bpm)||bpm<definition(Param::clock_tempo).minimum||bpm>definition(Param::clock_tempo).maximum)return false;
    bytes.clear();bytes.reserve(65536);
    for(const auto c:std::string_view{"MThd"})put(c);big(6,4);big(0,2);big(1,2);big(MidiFile::ppq,2);for(const auto c:std::string_view{"MTrk"})put(c);big(0,4);
    put(0);put(0xff);put(0x51);put(3);big(static_cast<unsigned>(std::llround(60000000/bpm)),3);put(0);put(0xff);put(0x58);put(4);put(numerator);put(denominator==2?1:denominator==4?2:3);put(24);put(8);
    scratch.prepare();scratch.patterns=patterns;scratch.seed(seed);Clock clock;clock.prepare(MidiFile::ppq);clock.tempo(60);clock.play(true);SongPlayer player;auto once=song;once.loop=false;
    std::uint64_t tick=0,last=0;bool ok=true;
    const auto sink=[&](Event e){if(e.kind!=Kind::On&&e.kind!=Kind::Off)return;if(tick<last){ok=false;return;}vlq(tick-last);last=tick;put(e.kind==Kind::On?0x90:0x80);put(e.a);put(e.kind==Kind::On?static_cast<unsigned>(std::clamp(e.b+(e.accent?accent*32:0),1.,127.)):0);};
    if(!player.start(once,scratch,0,sink))return false;
    while(player.running()){
      if(player.tick(once,scratch,clock,sink))break;
      scratch.tick(clock,swing,eighth,sink,clock.bar(numerator,denominator));if(scratch.errors()||!ok)return false;
      const double next=std::min(player.boundary(),scratch.nextBeat());const unsigned advance=std::max(1u,clock.framesUntil(next));clock.advance(advance);tick+=advance;
    }
    vlq(tick-last);put(0xff);put(0x2f);put(0);if(bytes.size()-22>0xffffffffu)return false;const auto length=static_cast<unsigned>(bytes.size()-22);for(unsigned i=0;i<4;i++)bytes[18+i]=static_cast<std::uint8_t>(length>>(24-i*8));return ok;
  }
private:
  void put(unsigned value){bytes.push_back(static_cast<std::uint8_t>(value));}
  void big(unsigned value,unsigned count){for(unsigned i=0;i<count;i++)put(value>>(8*(count-i-1)));}
  void vlq(std::uint64_t value){while(value>0x0fffffffu){vlq(0x0fffffffu);put(0xff);put(0x7f);put(0);value-=0x0fffffffu;}std::array<unsigned,4> data{};unsigned n=0;data[n++]=value&127;while((value>>=7))data[n++]=(value&127)|128;while(n)put(data[--n]);}
};
}

#pragma once
#include "Pattern.h"
#include <cstdint>
#include <span>
#include <string_view>
namespace natura::seq {
// Fixed scratch space. File work runs in the offline worker, never process().
class MidiFile {
public:
  static constexpr unsigned ppq=24000,maxNotes=patternCount*stepCount*polyphony;
  struct Note {std::uint32_t tick{},duration{};unsigned note{},velocity{},channel{};bool operator==(const Note&)const=default;};
  std::array<Note,maxNotes> notes{};unsigned count{};std::array<std::uint8_t,maxMidiBytes> bytes{};unsigned size{};double bpm{120};unsigned numerator{4},denominator{4};
  bool write()noexcept {
    size=0;if(count>maxNotes||!std::isfinite(bpm)||bpm<20||bpm>300||numerator<1||numerator>255||(denominator!=2&&denominator!=4&&denominator!=8))return false;
    eventCount_=0;for(unsigned i=0;i<count;i++){const auto& n=notes[i];if(n.note>127||n.velocity<1||n.velocity>127||n.channel>15||n.duration>0xffffffffu-n.tick)return false;events_[eventCount_++]={n.tick,0x90|n.channel,n.note,n.velocity,n.duration?3u:1u};events_[eventCount_++]={n.tick+n.duration,0x80|n.channel,n.note,0,n.duration?0u:2u};}
    // In-place introsort has bounded O(n log n) work and no heap allocation.
    std::sort(events_.begin(),events_.begin()+eventCount_,[](const E& a,const E& b){if(a.tick!=b.tick)return a.tick<b.tick;if(a.order!=b.order)return a.order<b.order;if(a.status!=b.status)return a.status<b.status;if(a.a!=b.a)return a.a<b.a;return a.b<b.b;});
    for(char c:std::string_view{"MThd"})put(c);big(6,4);big(0,2);big(1,2);big(ppq,2);for(char c:std::string_view{"MTrk"})put(c);big(0,4);
    put(0);put(0xff);put(0x51);put(3);big(static_cast<unsigned>(std::llround(60000000/bpm)),3);
    put(0);put(0xff);put(0x58);put(4);put(numerator);put(denominator==2?1:denominator==4?2:3);put(24);put(8);
    std::uint32_t last=0;for(unsigned i=0;i<eventCount_;i++){const auto& e=events_[i];if(!vlq(e.tick-last)||!put(e.status)||!put(e.a)||!put(e.b))return false;last=e.tick;}
    if(!put(0)||!put(0xff)||!put(0x2f)||!put(0))return false;const unsigned length=size-22;for(unsigned i=0;i<4;i++)bytes[18+i]=static_cast<std::uint8_t>(length>>(24-i*8));return true;
  }
  bool read(std::span<const std::uint8_t> input)noexcept {
    count=0;size=0;bpm=120;numerator=denominator=4;if(input.size()>maxMidiBytes||input.size()<14||!magic(input,0,"MThd"))return false;const unsigned header=be(input,4,4),format=be(input,8,2),tracks=be(input,10,2),division=be(input,12,2);if(header<6||header>input.size()-8||format>1||!tracks||!division||(division&0x8000))return false;
    unsigned at=8+header;
    for(unsigned track=0;track<tracks;track++){
      if(at>input.size()||input.size()-at<8||!magic(input,at,"MTrk"))return false;const auto length=be(input,at+4,4);at+=8;if(length>input.size()-at)return false;const unsigned end=at+length;unsigned status=0;std::uint64_t tick=0;bool noteTrack=false;open_.fill(~0u);
      while(at<end){std::uint32_t delta=0;if(!readVlq(input,at,end,delta)||at>=end||delta>~std::uint64_t{}-tick)return false;tick+=delta;unsigned s=input[at++];if(s<0x80){if(!status)return false;--at;s=status;}else if(s<0xf0)status=s;
        if(s==0xff){status=0;if(at==end)return false;const unsigned type=input[at++];std::uint32_t len=0;if(!readVlq(input,at,end,len)||len>end-at)return false;if(type==0x51&&len==3){const auto micros=be(input,at,3);if(micros)bpm=60000000.0/micros;}if(type==0x58&&len>=2&&input[at+1]<8){numerator=input[at];denominator=1u<<input[at+1];}at+=len;if(type==0x2f){at=end;break;}continue;}
        if(s==0xf0||s==0xf7){status=0;std::uint32_t len=0;if(!readVlq(input,at,end,len)||len>end-at)return false;at+=len;continue;}
        if(s>=0xf0||at==end)return false;const unsigned a=input[at++],type=s&0xf0,c=s&15;if(a>127)return false;unsigned b=0;if(type!=0xc0&&type!=0xd0){if(at==end||(b=input[at++])>127)return false;}
        if(type==0x90&&b){noteTrack=true;if(count==maxNotes||open_[c*128+a]!=~0u)return false;const double converted=std::round(static_cast<double>(tick)*ppq/division);if(converted>0xffffffffu)return false;notes[count]={static_cast<std::uint32_t>(converted),0,a,b,c};open_[c*128+a]=count++;}
        else if(type==0x80||type==0x90){const auto n=open_[c*128+a];if(n!=~0u){const double converted=std::round(static_cast<double>(tick)*ppq/division);if(converted>0xffffffffu)return false;const auto stop=static_cast<std::uint32_t>(converted);notes[n].duration=stop-notes[n].tick;open_[c*128+a]=~0u;}}
      }
      if(noteTrack){for(auto index:open_)if(index!=~0u)return false;return true;}
      count=0;at=end;
    }
    return true;
  }
  bool toPattern(Pattern& pattern)const noexcept {
    Pattern candidate=pattern;for(auto& step:candidate.steps)step=Step{};const double grid=candidate.division()*ppq;unsigned length=1;bool poly=false;
    for(unsigned i=0;i<count;i++){
      const auto& n=notes[i];if(n.note>127||n.velocity<1||n.velocity>127)return false;
      const auto at=static_cast<unsigned>(std::llround(n.tick/grid));if(at>=stepCount)continue;
      const unsigned segments=std::min(stepCount-at,std::max(1u,static_cast<unsigned>(std::ceil(n.duration/grid))));
      for(unsigned part=0;part<segments;part++){
        auto& step=candidate.steps[at+part];const bool first=step.get(StepField::on)<.5,tie=part+1<segments;
        const double gate=tie?100:std::clamp((n.duration/grid-part)*100,0.,100.);
        // The pattern has one velocity/gate per chord. Reject incompatible
        // simultaneous data instead of silently changing another note.
        if(!first&&(step.get(StepField::velocity)!=n.velocity||std::abs(step.get(StepField::gate)-gate)>1e-7||step.get(StepField::tie)!=(tie?1:0)))return false;
        unsigned slot=first?0:step.noteCount;for(unsigned j=0;!first&&j<step.noteCount;j++)if(step.notes[j]==n.note)slot=j;
        if(slot>=polyphony)return false;step.noteCount=std::max(step.noteCount,slot+1);poly|=step.noteCount>1;
        step.notes[slot]=snap(static_cast<int>(n.note),static_cast<unsigned>(candidate.get(PatternField::scale)),static_cast<unsigned>(candidate.get(PatternField::root)));
        step.set(static_cast<unsigned>(StepField::on),1);step.set(static_cast<unsigned>(StepField::velocity),n.velocity);if(!slot)step.set(static_cast<unsigned>(StepField::note),step.notes[slot]);step.set(static_cast<unsigned>(StepField::gate),gate);step.set(static_cast<unsigned>(StepField::tie),tie?1:0);length=std::max(length,at+part+1);
      }
    }
    candidate.set(static_cast<unsigned>(PatternField::length),length);candidate.set(static_cast<unsigned>(PatternField::poly),poly?1:0);pattern=candidate;return true;
  }
private:
  struct E {std::uint32_t tick;unsigned status,a,b,order;};std::array<E,maxNotes*2> events_{};unsigned eventCount_{};std::array<unsigned,16*128> open_{};
  bool put(unsigned value)noexcept {if(size==bytes.size())return false;bytes[size++]=static_cast<std::uint8_t>(value);return true;}
  void big(unsigned value,unsigned count)noexcept {for(unsigned i=0;i<count;i++)put(value>>(8*(count-i-1)));}
  bool vlq(std::uint32_t value)noexcept {while(value>0x0fffffffu){if(!vlq(0x0fffffffu)||!put(0xff)||!put(0x7f)||!put(0))return false;value-=0x0fffffffu;}std::array<unsigned,4> data{};unsigned n=0;data[n++]=value&127;while((value>>=7)){if(n==data.size())return false;data[n++]=(value&127)|128;}while(n)if(!put(data[--n]))return false;return true;}
  static bool readVlq(std::span<const std::uint8_t> in,unsigned& at,unsigned end,std::uint32_t& value)noexcept {value=0;for(unsigned i=0;i<4;i++){if(at>=end)return false;const unsigned b=in[at++];value=(value<<7)|(b&127);if(!(b&128))return true;}return false;}
  static unsigned be(std::span<const std::uint8_t> in,unsigned at,unsigned n)noexcept {unsigned value=0;for(unsigned i=0;i<n;i++)value=(value<<8)|in[at+i];return value;}
  static bool magic(std::span<const std::uint8_t> in,unsigned at,std::string_view value)noexcept {if(at>in.size()||in.size()-at<value.size())return false;for(unsigned i=0;i<value.size();i++)if(in[at+i]!=value[i])return false;return true;}
};
}

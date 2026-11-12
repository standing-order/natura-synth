#pragma once
#include "MonoVoice.h"
#include "../dsp/Halfband.h"
#include "../tuning/Tuning.h"
namespace natura {
struct Topology {
  unsigned mode{},capacity{1},stack{1},factor{4};
  bool operator==(const Topology&)const=default;
  static Topology from(const Values& values) noexcept;
};
struct Stereo { double left{},right{}; };
class VoiceBank {
public:
  static constexpr unsigned maxVoices=32,channels=20;
  static constexpr unsigned maxPolyphony=static_cast<unsigned>(definition(Param::voice_polyphony).maximum);
  void prepare(double rate,unsigned factor) noexcept;
  void setTuning(const tuning::Table& table)noexcept;
  void setSeed(std::uint32_t seed) noexcept;
  void remap(const VoiceBank& source,const Topology& topology,const Values& values) noexcept;
  void noteOn(unsigned note,unsigned velocity,unsigned channel,const Values& values,double slideSeconds=0,double accent=0,bool tied=false) noexcept;
  void noteOff(unsigned note,unsigned channel,const Values& values,unsigned releaseVelocity=64) noexcept;
  void pedal(unsigned channel,bool down,const Values& values) noexcept;
  void allNotesOff(bool panic=true) noexcept;
  void channelOff(unsigned channel,const Values& values) noexcept;
  void latchExpression(unsigned channel,unsigned note,const Performance& p) noexcept;
  void polyPressure(unsigned channel,unsigned note,double value) noexcept { if(channel<channels&&note<128)pressure_[channel][note]=value; }
  void priorityChanged(const Values& values,const Values& targets) noexcept;
  Stereo frame(const Values& values,const std::array<Performance,channels>& expressions,double external,std::uint64_t epoch=0,Stereo* preFx=nullptr) noexcept;
  const Values& masterValues(const Values& base)const noexcept {return plan_.active?voices_[referenceVoice_].effective(base):base;}
  const Topology& topology()const noexcept { return topology_; }
  unsigned note()const noexcept { return topology_.mode==2?latestNote_:groups_[0].note; }
  double level()const noexcept;
  double pitch()const noexcept { return voices_[0].pitch(); }
  unsigned activeVoices()const noexcept;
  double voiceFrequency(unsigned index)const noexcept { return index<maxVoices?voices_[index].frequency():0; }
  void channelPanic(unsigned channel) noexcept;
  double voiceLevel(unsigned index)const noexcept { return index<maxVoices?voices_[index].level():0; }
  std::uint32_t heldMask(unsigned bank)const noexcept {
    if(bank>=4)return 0;
    std::uint32_t mask=0;
    for(unsigned bit=0;bit<32;bit++)for(unsigned channel=0;channel<channels;channel++)
      if(held_[channel][bank*32+bit].velocity){mask|=std::uint32_t{1}<<bit;break;}
    return mask;
  }
  std::uint64_t steals()const noexcept { return steals_; }
  double preLimiterPeak()const noexcept { return preLimiterPeak_; }
  void setSequenceLane(unsigned lane,double value)noexcept {for(auto& voice:voices_)voice.setSequenceLane(lane,value);}
  void setSequenceGain(double gain)noexcept{if(gain==sequenceGainTarget_)return;sequenceGainTarget_=gain;sequenceGainFrames_=std::max(1u,static_cast<unsigned>(rate_*.01));sequenceGainStep_=(gain-sequenceGain_)/sequenceGainFrames_;}
  void setPlan(const mod::Plan& plan)noexcept {plan_=plan;for(auto& voice:voices_)voice.invalidateModulation();}
  const mod::Plan& plan()const noexcept{return plan_;}
  void setMorphAmount(double t)noexcept{plan_.blendT=t;}
  double modulationValue(unsigned i,const Values& base)const noexcept {return voices_[referenceVoice_].modulationValue(i,base);}
  double modulationSource(unsigned i)const noexcept{return i<mod::sourceCount?voices_[referenceVoice_].sources()[i]:0;}
private:
  struct Held { std::uint64_t order{};unsigned velocity{};bool down{};double random{};unsigned releaseVelocity{64};double slide{},accent{};bool tied{}; };
  struct Pending { unsigned note{},channel{},velocity{};bool valid{}; };
  struct Group {
    unsigned note{},channel{},fade{},rise{};bool active{},held{};
    std::uint64_t started{},released{};Pending pending{};Expression frozen{};double frozenBend{};
  };
  void monoSelect(const Values& values,bool retrigger,bool legato) noexcept;
  void start(unsigned group,unsigned note,unsigned velocity,unsigned channel,const Values& values,bool legato,bool fresh) noexcept;
  void release(unsigned note,unsigned channel,const Values& values) noexcept;
  double groupLoudness(unsigned group)const noexcept;
  double groupLevel(unsigned group)const noexcept;
  std::array<MonoVoice,maxVoices> voices_{};
  std::array<Group,maxPolyphony> groups_{};
  std::array<std::array<Held,128>,channels> held_{};
  std::array<bool,channels> pedals_{};
  std::array<std::array<double,128>,channels> pressure_{};
  std::array<double,maxVoices> leftGain_{},rightGain_{};
  std::array<bool,maxVoices> renderVoice_{};
  dsp::Interpolator input_{};bool inputRunning_{},previousMono_{true};double normalization_{1};
  dsp::Decimator leftDecimator_{},rightDecimator_{},rawLeft_{},rawRight_{};bool rawRunning_{};
  Topology topology_{};
  tuning::Table tuning_{};
  double rate_{48000},dcPole_{},previousLeft_{},previousRight_{},blockedLeft_{},blockedRight_{},preLimiterPeak_{};
  unsigned fadeLength_{144},latestNote_{69},priority_{};
  std::uint64_t serial_{},steals_{};std::uint32_t seed_{1};
  mod::Plan plan_{};std::array<mod::Lfo,2> globalLfo_{};
  double sequenceGain_{1},sequenceGainTarget_{1},sequenceGainStep_{};unsigned sequenceGainFrames_{};
  unsigned referenceVoice_{};std::uint32_t modRandom_{1};
};
}

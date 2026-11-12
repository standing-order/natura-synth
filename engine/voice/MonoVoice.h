#pragma once
#include "../generated/Parameters.h"
#include "../dsp/Oscillator.h"
#include "../dsp/Envelope.h"
#include "../dsp/Ladder.h"
#include "../dsp/StateVariable.h"
#include "Genes.h"
#include "../mod/VoiceMod.h"
#include <array>
#include <cstdint>
namespace natura {
using Values=std::array<double,parameters.size()>;
struct Expression { double bend{},pressure{},slide{},volume{1},pan{}; bool operator==(const Expression&)const=default; };
struct Performance { Expression global{},note{};bool mpe{};double bendUnit{},globalBendUnit{},wheel{}; };
class MonoVoice {
public:
  void prepare(double rate,unsigned factor=4,unsigned index=0) noexcept;
  void setQuality(unsigned factor) noexcept;
  void noteOn(unsigned note,unsigned velocity,bool legato,const Values& values,double slideSeconds=0,double accent=0,bool tied=false,double tuningOffset=0) noexcept;
  void retune(double offset)noexcept;
  void setReleaseVelocity(unsigned velocity)noexcept {mod_.sources[static_cast<unsigned>(mod::Source::ReleaseVelocity)]=velocity/127.0;}
  void noteOff(unsigned releaseVelocity=64) noexcept { amp_.noteOff();contour_.noteOff();mod_.noteOff();setReleaseVelocity(releaseVelocity); }
  void panic() noexcept { amp_.panic();contour_.panic();mod_.panic(); }
  void setSeed(std::uint32_t seed,unsigned index) noexcept;
  void setExpression(const Expression& expression) noexcept;
  void setSequenceLane(unsigned lane,double value)noexcept {if(lane<2)mod_.sources[static_cast<unsigned>(mod::Source::SeqLane1)+lane]=value;}
  void setDetune(double cents) noexcept { detune_=cents; }
  void randomizePhase() noexcept;
  void clearEnvelopes() noexcept { amp_.prepare(rate_);contour_.prepare(rate_); }
  void beginFrame(const Values& values) noexcept;
  void modulate(const Values& values,const mod::Plan& plan,const std::array<mod::Lfo,2>& global,const Performance& performance,double polyPressure,double randomNote,double spread,std::uint64_t epoch=0) noexcept;
  void invalidateModulation()noexcept {mod_.invalidate();}
  const Values& effective(const Values& base)const noexcept {return modulating_?mod_.effective:base;}
  const mod::Sources& sources()const noexcept{return mod_.sources;}
  double modulationValue(unsigned i,const Values& base)const noexcept{return i<parameters.size()?effective(base)[i]:0;}
  double tickOversampled(const Values& values,double external,const mod::Plan& plan=mod::emptyPlan) noexcept;
  void idleFrame(const Values& values) noexcept;
  void copyTone(const MonoVoice& source,std::uint32_t seed,unsigned index,unsigned factor) noexcept;
  double loudness() const noexcept { return std::abs(ampLevel_); }
  double level() const noexcept { return amp_.value(); }
  double cutoff()const noexcept{return cutoff_;}
  double pitch() const noexcept { return pitch_; }
  double frequency() const noexcept { return frequencies_[0]*driftMultiplier_; }
  double oscillatorFrequency(unsigned i)const noexcept{return i<frequencies_.size()?frequencies_[i]*driftMultiplier_:0;}
  unsigned note() const noexcept { return note_; }
  double pan() const noexcept { return expression_.pan; }
private:
  void configure(const Values& values) noexcept;
  double noise(double pink) noexcept;
  std::array<dsp::Oscillator,3> oscillators_{};
  dsp::Envelope amp_{},contour_{};
  dsp::Ladder ladder_{};
  dsp::StateVariable filter2_{};
  Genes genes_{};
  Expression expression_{},expressionTarget_{},expressionStep_{};
  unsigned expressionFrames_{};
  double rate_{48000};unsigned factor_{4},note_{69},velocity_{100};
  double pitch_{69},glideFrom_{69},glideTo_{69},detune_{};
  std::uint64_t glideFrame_{},glideFrames_{},clock_{};bool hasPitch_{};
  std::uint32_t random_{1},driftRandom_{1};
  std::uint32_t seed_{1};unsigned index_{};
  double drift_{},driftTarget_{},driftStep_{},driftMultiplier_{1};
  std::array<double,3> pinkState_{},pinkPole_{};
  std::array<double,16> frequencyInputs_{};
  std::array<double,8> shapeInputs_{};
  std::array<double,10> filterInputs_{};
  std::array<double,3> frequencies_{};
  std::array<dsp::Oscillator::Shape,3> shapes_{};
  std::array<double,5> levels_{};
  double accent_{};
  double cutoff_{},secondCutoff_{},ampLevel_{},feedback_{};
  mod::VoiceMod mod_{};bool modulating_{};double oscillatorSource_{},framePitch1_{},framePitch2_{},framePitch3_{},frameCutoff_{},frameSecondCutoff_{};
  double wheel_{},wheelTarget_{},wheelStep_{};unsigned wheelFrames_{};
};
}

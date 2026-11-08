#pragma once
#include "../generated/Parameters.h"
#include "../dsp/Oscillator.h"
#include "../dsp/Envelope.h"
#include "../dsp/Ladder.h"
#include "../dsp/StateVariable.h"
#include "Genes.h"
#include <array>
#include <cstdint>
namespace natura {
using Values=std::array<double,parameters.size()>;
struct Expression { double bend{},pressure{},slide{},volume{1},pan{}; bool operator==(const Expression&)const=default; };
struct Performance { Expression global{},note{};bool mpe{}; };
class MonoVoice {
public:
  void prepare(double rate,unsigned factor=4,unsigned index=0) noexcept;
  void setQuality(unsigned factor) noexcept;
  void noteOn(unsigned note,unsigned velocity,bool legato,const Values& values) noexcept;
  void noteOff() noexcept { amp_.noteOff();contour_.noteOff(); }
  void panic() noexcept { amp_.panic();contour_.panic(); }
  void setSeed(std::uint32_t seed,unsigned index) noexcept;
  void setExpression(const Expression& expression) noexcept;
  void setDetune(double cents) noexcept { detune_=cents; }
  void randomizePhase() noexcept;
  void clearEnvelopes() noexcept { amp_.prepare(rate_);contour_.prepare(rate_); }
  void beginFrame(const Values& values) noexcept;
  double tickOversampled(const Values& values,double external) noexcept;
  void idleFrame(const Values& values) noexcept;
  void copyTone(const MonoVoice& source,std::uint32_t seed,unsigned index,unsigned factor) noexcept;
  double loudness() const noexcept { return std::abs(ampLevel_); }
  double level() const noexcept { return amp_.value(); }
  double pitch() const noexcept { return pitch_; }
  double frequency() const noexcept { return frequencies_[0]*driftMultiplier_; }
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
  std::array<double,13> frequencyInputs_{};
  std::array<double,8> shapeInputs_{};
  std::array<double,10> filterInputs_{};
  std::array<double,3> frequencies_{};
  std::array<dsp::Oscillator::Shape,3> shapes_{};
  std::array<double,5> levels_{};
  double cutoff_{},secondCutoff_{},ampLevel_{},feedback_{};
};
}

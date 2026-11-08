#pragma once
#include "../generated/Parameters.h"
#include "../dsp/Oscillator.h"
#include "../dsp/Envelope.h"
#include "../dsp/Ladder.h"
#include "../dsp/Halfband.h"
#include <array>
#include <cstdint>
namespace natura {
using Values = std::array<double, parameters.size()>;
class MonoVoice {
public:
  void prepare(double rate, unsigned factor=4) noexcept;
  void noteOn(unsigned note, unsigned velocity, bool legato, const Values& p) noexcept;
  void noteOff() noexcept { amp_.noteOff(); contour_.noteOff(); }
  void panic() noexcept { amp_.panic(); contour_.panic(); }
  void setSeed(std::uint32_t seed) noexcept { random_ = seed ? seed : 1; }
  double tick(const Values& NATURA_RESTRICT p) noexcept;
  double level() const noexcept { return amp_.value(); }
  double pitch() const noexcept { return pitch_; }
  unsigned note() const noexcept { return note_; }
private:
  void configure(const Values& p) noexcept;
  double noise(bool pink) noexcept;
  std::array<dsp::Oscillator,3> oscillators_{};
  dsp::Envelope amp_{},contour_{};
  dsp::Ladder ladder_{};
  dsp::Decimator decimator_{};
  double rate_{48000};
  unsigned factor_{4},note_{69},velocity_{100};
  double pitch_{69},glideFrom_{69},glideTo_{69};
  std::uint64_t glideFrame_{},glideFrames_{},clock_{};
  bool hasPitch_{};
  std::uint32_t random_{1};
  std::array<double,3> pinkState_{},pinkPole_{};
  std::array<double,10> frequencyInputs_{};
  std::array<double,6> shapeInputs_{};
  std::array<double,7> filterInputs_{};
  std::array<double,3> frequencies_{};
  std::array<dsp::Oscillator::Shape,3> shapes_{};
  double cutoff_{};
  double lastInput_{},lastOutput_{},dcPole_{};
};
}

#pragma once
#include "voice/MonoVoice.h"
#include <array>
#include <cstddef>
#include <cstdint>
namespace natura {
class Engine {
public:
  static constexpr std::size_t maxBlock = 4096;
  bool prepare(double sampleRate,unsigned oversampling=4) noexcept;
  bool setParameter(unsigned index,float value) noexcept;
  double parameter(unsigned index) const noexcept { return index<parameters.size()?values_[index]:0; }
  void setPower(bool enabled) noexcept;
  void setSeed(std::uint32_t seed) noexcept;
  bool noteOn(unsigned note,unsigned velocity,unsigned offset=0) noexcept;
  bool noteOff(unsigned note,unsigned offset=0) noexcept;
  void allNotesOff() noexcept;
  bool loadBasicPatch(unsigned patch) noexcept;
  bool playDemo() noexcept;
  bool render(std::size_t frames) noexcept;
  const float* left() const noexcept { return output_[0].data(); }
  const float* right() const noexcept { return output_[1].data(); }
  float peak() const noexcept { return peak_; }
  float rms() const noexcept { return rms_; }
  unsigned note() const noexcept { return voice_.note(); }
  float voiceLevel() const noexcept { return static_cast<float>(voice_.level()); }
  double pitch() const noexcept { return voice_.pitch(); }
  unsigned patch() const noexcept { return patch_; }
  unsigned eventErrors() const noexcept { return eventErrors_; }
private:
  struct Event { std::uint64_t frame;unsigned note,velocity;bool on; };
  bool enqueue(unsigned note,unsigned velocity,unsigned offset,bool on) noexcept;
  void dispatch(const Event& event) noexcept;
  void selectNote(bool retrigger,bool legato) noexcept;
  void tickParameters() noexcept;
  Values values_{},targets_{},steps_{},oldValues_{};
  std::array<std::uint32_t,parameters.size()> remaining_{};
  std::array<unsigned,parameters.size()> changing_{};
  unsigned changingCount_{};
  MonoVoice voice_{},oldVoice_{};
  std::array<unsigned,128> velocity_{};
  std::array<std::uint64_t,128> order_{};
  std::array<Event,256> events_{};
  unsigned eventCount_{},eventErrors_{},held_{},lastPriority_{},patch_{};
  unsigned pendingPatch_{8};
  std::uint64_t serial_{},clock_{};
  std::array<std::array<float,maxBlock>,2> output_{};
  double sampleRate_{48000},phase_{},power_{},powerStep_{},powerTarget_{};
  unsigned powerFrames_{},crossfade_{},crossfadeLength_{480};
  float peak_{},rms_{};
};
}

#pragma once
#include "generated/Parameters.h"
#include <array>
#include <cstddef>
#include <cstdint>
namespace natura {
class Engine {
public:
  static constexpr std::size_t maxBlock = 4096;
  bool prepare(double sampleRate) noexcept;
  bool setParameter(unsigned index, float value) noexcept;
  void setPower(bool enabled) noexcept;
  bool render(std::size_t frames) noexcept;
  const float* left() const noexcept { return output_[0].data(); }
  const float* right() const noexcept { return output_[1].data(); }
  float peak() const noexcept { return peak_; }
  float rms() const noexcept { return rms_; }
private:
  struct Smooth {
    double current{}, target{}, step{};
    std::uint32_t remaining{};
    void reset(double value) noexcept;
    void set(double value, std::uint32_t frames) noexcept;
    double tick() noexcept;
  };
  std::array<Smooth, parameters.size()> values_{};
  Smooth power_{};
  std::array<std::array<float, maxBlock>, 2> output_{};
  double sampleRate_{48000}, phase_{};
  float peak_{}, rms_{};
};
}

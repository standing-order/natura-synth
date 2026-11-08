#include "Engine.h"
#include <algorithm>
#include <cmath>
namespace natura {
void Engine::Smooth::reset(double value) noexcept { current = target = value; step = 0; remaining = 0; }
void Engine::Smooth::set(double value, std::uint32_t frames) noexcept {
  target = value; remaining = frames;
  step = frames ? (target - current) / frames : 0;
  if (!frames) current = target;
}
double Engine::Smooth::tick() noexcept {
  if (remaining) { current += step; if (!--remaining) current = target; }
  return current;
}
bool Engine::prepare(double rate) noexcept {
  if (!std::isfinite(rate) || rate < 44100 || rate > 192000) return false;
  sampleRate_ = rate; phase_ = 0; peak_ = rms_ = 0;
  power_.reset(0);
  for (std::size_t i = 0; i < parameters.size(); ++i) values_[i].reset(parameters[i].initial);
  for (auto& channel : output_) channel.fill(0);
  return true;
}
bool Engine::setParameter(unsigned index, float value) noexcept {
  if (index >= parameters.size() || !std::isfinite(value)) return false;
  const auto& p = parameters[index];
  values_[index].set(std::clamp(value, p.minimum, p.maximum),
    static_cast<std::uint32_t>(sampleRate_ * p.smoothingMs * 0.001));
  return true;
}
void Engine::setPower(bool enabled) noexcept { power_.set(enabled ? 1 : 0, static_cast<std::uint32_t>(sampleRate_ * 0.01)); }
// A diagnostic sine with identical scalar operations on native and WASM.
// Range reduction keeps the Taylor polynomial within [-pi/2, pi/2].
static double sine(double phase) noexcept {
  double t = phase < 0.5 ? phase : phase - 1;
  if (t > 0.25) t = 0.5 - t;
  if (t < -0.25) t = -0.5 - t;
  const double x = t * 6.283185307179586476925286766559;
  const double x2 = x * x;
  return x * (1 + x2 * (-1.0/6 + x2 * (1.0/120 + x2 * (-1.0/5040 +
    x2 * (1.0/362880 + x2 * (-1.0/39916800 + x2 * (1.0/6227020800 + x2 * (-1.0/1307674368000))))))));
}
bool Engine::render(std::size_t frames) noexcept {
  if (frames > maxBlock) return false;
  peak_ = 0; double sum = 0;
  for (std::size_t i = 0; i < frames; ++i) {
    const double frequency = values_[static_cast<unsigned>(Param::test_frequency)].tick();
    const double volume = values_[static_cast<unsigned>(Param::master_volume)].tick();
    const float sample = static_cast<float>(sine(phase_) * volume * power_.tick());
    phase_ += frequency / sampleRate_;
    if (phase_ >= 1) phase_ -= 1;
    output_[0][i] = output_[1][i] = sample;
    peak_ = std::max(peak_, std::abs(sample)); sum += static_cast<double>(sample) * sample;
  }
  rms_ = frames ? static_cast<float>(std::sqrt(sum / frames)) : 0;
  return true;
}
}

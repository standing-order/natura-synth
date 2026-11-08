#pragma once
#include "Math.h"
namespace natura::dsp {
class Envelope {
public:
  enum class Stage { Idle, Attack, Decay, Sustain, Release };
  void prepare(double rate) noexcept { rate_ = rate; level_ = 0; stage_ = Stage::Idle; configured_=false; }
  void configure(double attack, double decay, double sustain, double release, unsigned curve=0) noexcept {
    const bool changed=!configured_ || curve!=curve_;
    target_=curve==2?1.01:1.3;overshoot_=curve==2?0.00001:0.001;
    if(changed || attack!=attack_)attackCoefficient_=exp(std::log((target_-1)/target_)/std::max(attack*rate_,1.0));
    if(changed || decay!=decay_ || sustain!=sustain_)decayCoefficient_=exp(std::log(overshoot_/(1-sustain+overshoot_))/std::max(decay*rate_,1.0));
    if(changed || release!=release_)releaseCoefficient_=exp(std::log(overshoot_/(1+overshoot_))/std::max((panic_?0.003:release)*rate_,1.0));
    attack_=attack;decay_=decay;sustain_=sustain;release_=release;curve_=curve;configured_=true;
  }
  void noteOn(bool retrigger) noexcept { panic_=false; releaseCoefficient_=exp(std::log(overshoot_/(1+overshoot_))/std::max(release_*rate_,1.0)); if (retrigger || stage_ == Stage::Idle || stage_ == Stage::Release) stage_ = Stage::Attack; }
  void noteOff() noexcept { if (stage_ != Stage::Idle) { releaseStart_=level_;releaseTarget_ = -overshoot_*level_; stage_ = Stage::Release; } }
  void panic() noexcept { panic_=true; releaseCoefficient_ = exp(std::log(overshoot_/(1+overshoot_))/(0.003*rate_)); noteOff(); }
  double tick() noexcept {
    switch (stage_) {
      case Stage::Idle: level_ = 0; break;
      case Stage::Attack:
        level_ = curve_==1?level_+1/std::max(attack_*rate_,1.0):target_+(level_-target_)*attackCoefficient_;
        if (level_ >= 1) { level_ = 1; stage_ = Stage::Decay; }
        break;
      case Stage::Decay:
        level_ = curve_==1?level_-(1-sustain_)/std::max(decay_*rate_,1.0):sustain_-overshoot_+(level_-sustain_+overshoot_)*decayCoefficient_;
        if (level_ <= sustain_) { level_ = sustain_; stage_ = Stage::Sustain; }
        break;
      case Stage::Sustain: level_ = sustain_; break;
      case Stage::Release:
        level_ = curve_==1?level_-releaseStart_/std::max((panic_?0.003:release_)*rate_,1.0):releaseTarget_+(level_-releaseTarget_)*releaseCoefficient_;
        if (level_ <= 0) { level_ = 0; stage_ = Stage::Idle; }
        break;
    }
    return level_;
  }
  double value() const noexcept { return level_; }
  Stage stage() const noexcept { return stage_; }
private:
  double rate_{48000}, level_{}, attack_{0.01}, decay_{0.2}, sustain_{0.7}, release_{0.2};
  double attackCoefficient_{}, decayCoefficient_{}, releaseCoefficient_{}, releaseTarget_{};
  double target_{1.3},overshoot_{0.001},releaseStart_{};
  unsigned curve_{};
  Stage stage_{Stage::Idle};
  bool panic_{};
  bool configured_{};
};
}

#pragma once
#include "Math.h"
#include <array>
namespace natura::dsp {
// Quartic BLEP = integral of the centred cubic cardinal B-spline.
// BLAMP is its next integral. These are original closed-form evaluations.
inline double blep(double x) noexcept {
  if (x <= -2 || x >= 2) return 0;
  const double q = x + 2;
  const auto fourth = [](double t) { return t > 0 ? t*t*t*t : 0.0; };
  return (fourth(q)-4*fourth(q-1)+6*fourth(q-2)-4*fourth(q-3))/24 - (x >= 0 ? 1 : 0);
}
inline double blamp(double x) noexcept {
  if (x <= -2 || x >= 2) return 0;
  const double q = x + 2;
  const auto fifth = [](double t) { return t > 0 ? t*t*t*t*t : 0.0; };
  return (fifth(q)-4*fifth(q-1)+6*fifth(q-2)-4*fifth(q-3))/120 - std::max(x, 0.0);
}
class Oscillator {
public:
  struct Shape {
    double triangle{}, saw{}, pulse{}, duty{0.5};
    double wrapStep{},wrapSlope{},cornerSlope{},pulseStep{},pulseSlope{};
    void analog(double asym,double curve) noexcept {
      asymmetry=asym;curvature=curve;altered_=asym!=0||curve!=0;
      wrapStep=value(0)-value(1);wrapSlope=slope(0)-slope(1);
      cornerSlope=-8*triangle*(1+2*asymmetry*raw(0.5,0.5<duty));
      const double left=raw(duty,true),right=raw(duty,false);
      pulseStep=(right+asymmetry*right*right)-(left+asymmetry*left*left);
      pulseSlope=2*asymmetry*(right-left)*derivative(duty);
    }
    static Shape from(double morph, double width, double minimum=0, double maximum=1) noexcept {
      Shape s;
      if (morph <= 2) { s.triangle = morph <= 1 ? 1-morph*0.5 : (2-morph)*0.5; s.saw = 1-s.triangle; }
      else if (morph < 3) { s.saw = 3-morph; s.pulse = morph-2; }
      else s.pulse = 1;
      const double nominal = morph <= 3 ? 0.5 : morph < 4 ? 0.5-(morph-3)*0.2 : 0.3-(morph-4)*0.2;
      const double normalized=(width-minimum)/(maximum-minimum);
      s.duty = normalized<=0.5 ? minimum+(nominal-minimum)*normalized*2 : nominal+(maximum-nominal)*(normalized-0.5)*2;
      return s;
    }
    bool altered() const noexcept { return altered_; }
    double raw(double p,bool high) const noexcept {
      return triangle*(1-4*std::abs(p-0.5))+saw*(2*p-1)+pulse*((high?1.0:-1.0)-(2*duty-1))+saw*curvature*(p*p-p);
    }
    double value(double p) const noexcept {
      if(!altered())return triangle*(1-4*std::abs(p-0.5))+saw*(2*p-1)+pulse*((p<duty?1.0:-1.0)-(2*duty-1));
      const double v=raw(p,p<duty);return v+asymmetry*v*v;
    }
    double derivative(double p) const noexcept { return triangle*(p<0.5?4:-4)+saw*(2+curvature*(2*p-1)); }
    double slope(double p) const noexcept { return altered()?derivative(p)*(1+2*asymmetry*raw(p,p<duty)):triangle*(p<0.5?4:-4)+2*saw; }
  private:
    double asymmetry{},curvature{};bool altered_{};
  };
  void reset(double phase = 0) noexcept { phase_ = wrap(phase); raw_.fill(0); correction_.fill(0); cursor_ = 0; dutyKnown_=false; }
  double phase() const noexcept { return phase_; }
  void skip(double increment) noexcept { phase_=wrap(phase_+increment); }
  void randomPhase(double phase) noexcept { reset(phase); }
  double wrapFraction(double increment) const noexcept {
    if (increment > 0 && phase_+increment >= 1) return (1-phase_)/increment;
    if (increment < 0 && phase_+increment < 0) return -phase_/increment;
    return -1;
  }
  NATURA_INLINE double tickMoving(double increment,const Shape& shape,double sync=-1)noexcept {
    // A moving duty boundary can cross a stationary phase between base frames.
    // Correct that edge as well as crossings caused by phase advance.
    if(dutyKnown_&&shape.pulse&&(phase_<previousDuty_)!=(phase_<shape.duty)){
      const double direction=phase_<shape.duty?-1:1;
      add(0,direction*(shape.altered()?shape.pulseStep:-2*shape.pulse),0);
    }
    previousDuty_=shape.duty;dutyKnown_=true;return tick(increment,shape,sync);
  }
  NATURA_INLINE double tick(double increment, const Shape& shape, double sync = -1) noexcept {
    increment = std::clamp(increment, -0.45, 0.45);
    raw_[cursor_] = shape.value(phase_);
    if (sync >= 0 && sync <= 1) {
      advance(increment*sync, shape, 0, sync, increment);
      const double before = phase_;
      add(sync, shape.value(0)-shape.value(before), (shape.slope(0)-shape.slope(before))*increment);
      phase_ = 0;
      advance(increment*(1-sync), shape, sync, 1-sync, increment);
    } else advance(increment, shape, 0, 1, increment);
    const unsigned read = (cursor_+6)&7;
    const double output = raw_[read]+correction_[read];
    correction_[read] = 0; cursor_ = (cursor_+1)&7;
    return output;
  }
private:
  void add(double fraction, double step, double slope) noexcept {
    for (int j = -1; j <= 2; ++j) {
      const auto index = (cursor_+j+8)&7;
      correction_[index] += step*blep(j-fraction) + slope*blamp(j-fraction);
    }
  }
  NATURA_INLINE void advance(double delta, const Shape& s, double start, double duration, double increment) noexcept {
    if (!delta) return;
    const double direction = delta > 0 ? 1 : -1;
    const auto crossing = [&](double threshold, double step, double slope) {
      double distance = direction > 0 ? wrap(threshold-phase_) : wrap(phase_-threshold);
      if (distance < 1e-14) distance = 1;
      if (distance <= std::abs(delta)+1e-14) add(start+duration*distance/std::abs(delta), step*direction, slope*std::abs(increment));
    };
    if(!s.altered()){
      crossing(0,-2*s.saw+2*s.pulse,8*s.triangle);
      if(s.triangle)crossing(0.5,0,-8*s.triangle);
      if(s.pulse)crossing(s.duty,-2*s.pulse,0);
    }else{
      crossing(0,s.wrapStep,s.wrapSlope);
      if(s.triangle)crossing(0.5,0,s.cornerSlope);
      if(s.pulse)crossing(s.duty,s.pulseStep,s.pulseSlope);
    }
    phase_ = wrap(phase_+delta);
  }
  double phase_{};
  double previousDuty_{.5};bool dutyKnown_{};
  std::array<double, 8> raw_{}, correction_{};
  unsigned cursor_{};
};
}

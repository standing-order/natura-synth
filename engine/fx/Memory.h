#pragma once
#include "../generated/Effects.h"
#include <array>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace natura::fx {
constexpr unsigned powerOfTwo(unsigned n){unsigned p=1;while(p<n)p*=2;return p;}
inline constexpr unsigned shadowCapacity=powerOfTwo(static_cast<unsigned>(maximumSampleRate*transitionMs*.001)+4);
inline constexpr unsigned delayCapacity=powerOfTwo(static_cast<unsigned>(maximumSampleRate*maximumDelaySeconds)+4);
struct Access {std::uint64_t frame{},origin{},snapshot{};bool old{};};
template<unsigned N> struct Line {
  std::array<float,N> samples{};std::array<float,shadowCapacity> shadow{};
  double sample(std::uint64_t at,const Access& a)const noexcept {
    if(at<a.origin||at>=a.frame)return 0;
    return a.old&&at>=a.snapshot?shadow[at&(shadowCapacity-1)]:samples[at&(N-1)];
  }
  double read(double delay,const Access& a)const noexcept {
    delay=std::clamp(delay,2.0,static_cast<double>(N-3));const auto whole=static_cast<std::uint64_t>(delay);const double t=delay-whole;
    const auto at=a.frame-whole;const double y0=sample(at+1,a),y1=sample(at,a),y2=sample(at-1,a),y3=sample(at-2,a);
    return y1+.5*t*(y2-y0+t*(2*y0-5*y1+4*y2-y3+t*(3*(y1-y2)+y3-y0)));
  }
  void write(double value,const Access& a)noexcept {const float clean=std::isfinite(value)?static_cast<float>(std::clamp(value,-16.0,16.0)):0;if(a.old)shadow[a.frame&(shadowCapacity-1)]=clean;else samples[a.frame&(N-1)]=clean;}
};
struct Storage {
  std::array<Line<delayCapacity>,2> delay;
  std::array<Line<65536>,2> predelay;
  std::array<Line<65536>,16> tank;
  std::array<Line<4096>,12> dispersion;
  std::array<Line<16384>,2> ensemble;
};
}

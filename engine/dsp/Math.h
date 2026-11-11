#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
namespace natura::dsp {
#if defined(_MSC_VER)
#define NATURA_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define NATURA_INLINE inline __attribute__((always_inline))
#else
#define NATURA_INLINE inline
#endif
#if defined(_MSC_VER) || defined(__GNUC__) || defined(__clang__)
#define NATURA_RESTRICT __restrict
#else
#define NATURA_RESTRICT
#endif
inline constexpr double pi = 3.1415926535897932384626433832795;
inline double exp2(double x) noexcept {
  x = std::clamp(x, -64.0, 64.0);
  const int integer = static_cast<int>(std::floor(x + 0.5));
  const double f = (x - integer) * 0.693147180559945309417232121458;
  const double p = 1 + f * (1 + f * (0.5 + f * (1.0/6 + f * (1.0/24 +
    f * (1.0/120 + f * (1.0/720 + f * (1.0/5040 + f * (1.0/40320 +
    f * (1.0/362880 + f / 3628800)))))))));
  return p * std::bit_cast<double>(static_cast<std::uint64_t>(integer + 1023) << 52);
}
inline double exp(double x) noexcept { return exp2(x * 1.44269504088896340736); }
// Positive, normal inputs only. Identical operation order on native and WASM.
inline double log2(double x) noexcept {
  const auto bits=std::bit_cast<std::uint64_t>(x);
  const int exponent=static_cast<int>((bits>>52)&2047)-1023;
  const double m=std::bit_cast<double>((bits&0xfffffffffffffull)|(std::uint64_t{1023}<<52));
  const double z=(m-1)/(m+1),z2=z*z;
  double sum=0;for(int k=25;k>=1;k-=2)sum=1.0/k+z2*sum;
  return exponent+2*z*sum*1.44269504088896340736;
}
inline double sine(double phase) noexcept {
  double t = phase < 0.5 ? phase : phase - 1;
  if (t > 0.25) t = 0.5 - t;
  if (t < -0.25) t = -0.5 - t;
  const double x = t * 2 * pi, x2 = x * x;
  return x * (1 + x2 * (-1.0/6 + x2 * (1.0/120 + x2 * (-1.0/5040 +
    x2 * (1.0/362880 + x2 * (-1.0/39916800 + x2 * (1.0/6227020800 + x2 * (-1.0/1307674368000))))))));
}
inline double tangent(double x) noexcept {
  const double x2 = x*x;
  return x * (1 + x2 * (1.0/3 + x2 * (2.0/15 + x2 * (17.0/315 +
    x2 * (62.0/2835 + x2 * (1382.0/155925 + x2 * (21844.0/6081075)))))));
}
inline double soft(double x) noexcept {
  if (x >= 3) return 1;
  if (x <= -3) return -1;
  const double x2 = x*x;
  return x * (27 + x2) / (27 + 9*x2);
}
// Transparent below +10.88 dBFS; asymptotically below the +12 dBFS safety
// ceiling. Shared by dry and effects paths before measuring their limiters.
inline double limiterInput(double value)noexcept {const double a=std::abs(value);return a>3.5?(value<0?-1:1)*(3.5+.45*soft((a-3.5)/.45)):value;}
inline double softDerivative(double x) noexcept {
  if (std::abs(x) >= 3) return 0;
  const double x2 = x*x, r = (9-x2)/(9+3*x2);
  return r*r;
}
struct SoftValue { double value,derivative; };
inline SoftValue softWithDerivative(double x) noexcept {
  if(x>=3)return {1,0};
  if(x<=-3)return {-1,0};
  const double x2=x*x,reciprocal=1/(27+9*x2);
  const double d=3*(9-x2)*reciprocal;
  return {x*(27+x2)*reciprocal,d*d};
}
inline double flush(double x) noexcept { return std::isfinite(x) && std::abs(x) > 1e-25 ? x : 0; }
inline double wrap(double phase) noexcept { return phase - std::floor(phase); }
}

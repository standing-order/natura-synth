#pragma once
#include "Math.h"
namespace natura::dsp {
inline double mixerSaturation(double sum) noexcept {
  // Offset and remove a small bias for asymmetric transistor-like drive.
  return (soft(sum*0.4+0.025)-soft(0.025))*2.5;
}
}

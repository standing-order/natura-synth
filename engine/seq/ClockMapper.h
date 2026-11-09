#pragma once
#include <algorithm>
#include <cmath>
namespace natura::seq {
// Correlates a host's audio-frame clock with its device-I/O monotonic clock.
// Some hosts expose block-quantized anchors. Filter the anchor, never the music.
class ClockMapper {
public:
  bool prepare(double rate)noexcept {if(!std::isfinite(rate)||rate<=0)return false;rate_=rate;reset();return true;}
  void reset()noexcept {ready_=emitted_=false;average_=offset_=0;}
  void observe(double milliseconds,double seconds)noexcept {
    if(!std::isfinite(milliseconds)||!std::isfinite(seconds))return;
    const double measured=milliseconds-seconds*1000;
    if(!ready_||std::abs(measured-average_)>250){average_=offset_=measured;ready_=true;return;}
    average_+=(measured-average_)/32;
    if(!emitted_)offset_=average_;else offset_+=std::clamp(average_-offset_,-.05,.05);
  }
  double timestamp(double frame)noexcept {emitted_=true;return frame*1000/rate_+offset_;}
private:
  double rate_{48000},average_{},offset_{};bool ready_{},emitted_{};
};
}

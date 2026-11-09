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
  static bool anchorValid(double milliseconds,double seconds,double nowMilliseconds,double currentSeconds,double baseLatency,double outputLatency)noexcept {
    if(!std::isfinite(milliseconds)||!std::isfinite(seconds)||!std::isfinite(nowMilliseconds)||!std::isfinite(currentSeconds)||!std::isfinite(baseLatency)||!std::isfinite(outputLatency)||milliseconds<=0||seconds<=0||baseLatency<0||outputLatency<0)return false;
    const double deviceOffset=milliseconds-seconds*1000,contextOffset=nowMilliseconds-currentSeconds*1000;
    return std::abs(deviceOffset-contextOffset)<=100+(baseLatency+outputLatency)*1000;
  }
  void observe(double milliseconds,double seconds)noexcept {
    if(!std::isfinite(milliseconds)||!std::isfinite(seconds))return;
    const double measured=milliseconds-seconds*1000;
    if(!ready_){average_=offset_=measured;ready_=true;return;}
    // Explicit setup/resume resets select an epoch. A bad host anchor during
    // playback must not move timestamps already announced to a MIDI port.
    if(std::abs(measured-average_)>250){if(!emitted_)average_=offset_=measured;return;}
    average_+=(measured-average_)/32;
    if(!emitted_)offset_=average_;else offset_+=std::clamp(average_-offset_,-.05,.05);
  }
  double timestamp(double frame)noexcept {emitted_=true;return frame*1000/rate_+offset_;}
private:
  double rate_{48000},average_{},offset_{};bool ready_{},emitted_{};
};
}

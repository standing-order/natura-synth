#pragma once
#include "Engine.h"
namespace natura::io {
class Export {
public:
  bool begin(Engine& engine,bool song,unsigned bars,unsigned rate)noexcept {
    if((!song&&(bars<seq::exportBarsMinimum||bars>seq::exportBarsMaximum))||(song&&!engine.song().count))return false;
    if(engine.baseTarget(index(Param::input_source))>.5&&engine.baseTarget(index(Param::mixer_fifth_enabled))>.5&&engine.baseTarget(index(Param::mixer_fifth))>0)return false;
    const double beats=song?engine.song().beats(engine.sequencer().patterns):bars*engine.transportClock().bar(static_cast<unsigned>(engine.baseTarget(index(Param::clock_numerator))),2u<<static_cast<unsigned>(engine.baseTarget(index(Param::clock_denominator))));
    const auto content=static_cast<std::uint64_t>(std::llround(beats*rate*60/engine.baseTarget(index(Param::clock_tempo))));
    if(content+static_cast<std::uint64_t>(rate)*seq::exportTailMaximumSeconds>(0xffffffffull-36)/6)return false;
    engine.sequenceCommand(14,0,0,0,seq::recordQuantizeInitial,0,0);engine.sequenceCommand(21,song?1:0,0,0,0,0,0);engine.setStepEntry(0,false);engine.setParameter(index(Param::seq_enabled),1);engine.setParameter(index(Param::clock_source),0);engine.setParameter(index(Param::clock_send),0);engine.setParameter(index(Param::clock_metronome),0);engine.setParameter(index(Param::clock_countin),0);engine.setParameter(index(Param::quality_mode),2);
    rate_=rate;content_=content;frame_=quiet_=0;done_=truncated_=stopped_=false;engine.setPower(true);engine.transport(Engine::Transport::Restart);return true;
  }
  unsigned render(Engine& engine,unsigned requested)noexcept {
    if(done_||!requested||requested>Engine::maxBlock)return 0;
    if(!stopped_&&frame_>=content_){engine.transport(Engine::Transport::Stop);stopped_=true;}
    unsigned count=requested;if(!stopped_)count=static_cast<unsigned>(std::min<std::uint64_t>(count,content_-frame_));
    if(!engine.render(count)){done_=true;return 0;}
    if(stopped_)for(unsigned i=0;i<count;i++){if(std::max(std::abs(engine.left()[i]),std::abs(engine.right()[i]))<.0001f)++quiet_;else quiet_=0;}
    frame_+=count;
    if(stopped_&&quiet_>=static_cast<std::uint64_t>(rate_)*seq::exportQuietMilliseconds/1000)done_=true;
    if(frame_>=content_+static_cast<std::uint64_t>(rate_)*seq::exportTailMaximumSeconds){done_=truncated_=true;}
    return count;
  }
  bool done()const noexcept{return done_;}bool truncated()const noexcept{return truncated_;}std::uint64_t frames()const noexcept{return frame_;}std::uint64_t contentFrames()const noexcept{return content_;}
private:
  std::uint64_t frame_{},content_{},quiet_{};unsigned rate_{};bool done_{},truncated_{},stopped_{};
};
}

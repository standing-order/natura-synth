#include "Engine.h"
#include "patch/BasicPatches.h"
#include <algorithm>
#include <cmath>
namespace natura {
bool Engine::prepare(double rate,unsigned oversampling) noexcept {
  if(!std::isfinite(rate) || rate<44100 || rate>192000 || (oversampling!=4 && oversampling!=8))return false;
  sampleRate_=rate;clock_=serial_=0;eventCount_=eventErrors_=held_=changingCount_=0;
  patch_=lastPriority_=0;pendingPatch_=8;crossfade_=0;phase_=power_=powerStep_=powerTarget_=0;powerFrames_=0;
  crossfadeLength_=static_cast<unsigned>(rate*0.01);peak_=rms_=0;
  for(unsigned i=0;i<parameters.size();i++){values_[i]=targets_[i]=parameters[i].initial;remaining_[i]=0;steps_[i]=0;}
  oldValues_=values_;velocity_.fill(0);order_.fill(0);
  voice_.prepare(rate,oversampling);oldVoice_.prepare(rate,oversampling);
  for(auto& channel:output_)channel.fill(0);
  return true;
}
bool Engine::setParameter(unsigned i,float value) noexcept {
  if(i>=parameters.size() || !std::isfinite(value))return false;
  const auto& p=parameters[i];targets_[i]=std::clamp(value,p.minimum,p.maximum);
  if(!clock_ && !powerFrames_ && power_==0){values_[i]=targets_[i];return true;}
  if(!remaining_[i])changing_[changingCount_++]=i;
  remaining_[i]=std::max(1u,static_cast<unsigned>(sampleRate_*p.smoothingMs*0.001));
  steps_[i]=(targets_[i]-values_[i])/remaining_[i];
  return true;
}
void Engine::tickParameters() noexcept {
  for(unsigned j=0;j<changingCount_;){
    const unsigned i=changing_[j];values_[i]+=steps_[i];
    if(!--remaining_[i]){values_[i]=targets_[i];changing_[j]=changing_[--changingCount_];}
    else ++j;
  }
}
void Engine::setPower(bool enabled) noexcept {
  powerTarget_=enabled?1:0;powerFrames_=crossfadeLength_;powerStep_=(powerTarget_-power_)/powerFrames_;
  if(!enabled)allNotesOff();
}
void Engine::setSeed(std::uint32_t seed) noexcept { voice_.setSeed(seed); }
bool Engine::enqueue(unsigned note,unsigned velocity,unsigned offset,bool on) noexcept {
  if(note>=velocity_.size() || velocity>127 || eventCount_==events_.size()){++eventErrors_;return false;}
  Event event{clock_+offset,note,velocity,on};unsigned at=eventCount_;
  while(at && events_[at-1].frame>event.frame){events_[at]=events_[at-1];--at;}
  events_[at]=event;++eventCount_;return true;
}
bool Engine::noteOn(unsigned note,unsigned velocity,unsigned offset) noexcept { return enqueue(note,velocity,offset,velocity!=0); }
bool Engine::noteOff(unsigned note,unsigned offset) noexcept { return enqueue(note,0,offset,false); }
void Engine::allNotesOff() noexcept { velocity_.fill(0);held_=eventCount_=0;voice_.panic();oldVoice_.panic(); }
void Engine::dispatch(const Event& event) noexcept {
  const bool legato=held_>0;
  if(event.on){if(!velocity_[event.note])++held_;velocity_[event.note]=event.velocity;order_[event.note]=++serial_;}
  else {if(velocity_[event.note])--held_;velocity_[event.note]=0;}
  selectNote(event.on && event.note==voice_.note(),legato);
}
void Engine::selectNote(bool retrigger,bool legato) noexcept {
  if(!held_){voice_.noteOff();return;}
  unsigned chosen=0;bool found=false;
  const unsigned priority=static_cast<unsigned>(std::round(values_[index(Param::voice_priority)]));
  for(unsigned note=0;note<velocity_.size();note++)if(velocity_[note]){
    if(!found || (priority==0 && order_[note]>order_[chosen]) || (priority==1 && note<chosen) || (priority==2 && note>chosen)){chosen=note;found=true;}
  }
  if(chosen!=voice_.note() || voice_.level()==0 || retrigger)
    voice_.noteOn(chosen,velocity_[chosen],legato,values_);
}
bool Engine::loadBasicPatch(unsigned patch) noexcept {
  if(patch>=basicPatches.size())return false;
  if(crossfade_){pendingPatch_=patch;return true;}
  oldVoice_=voice_;oldValues_=values_;crossfade_=crossfadeLength_;patch_=patch;
  for(unsigned i=0;i<parameters.size();i++){values_[i]=targets_[i]=basicValue(patch,i);remaining_[i]=0;steps_[i]=0;}
  changingCount_=0;return true;
}
bool Engine::playDemo() noexcept {
  allNotesOff();
  const auto demoPatch=pendingPatch_<basicPatches.size()?pendingPatch_:patch_;
  if(demoPatch==7)return noteOn(48,100,0) && noteOff(48,static_cast<unsigned>(sampleRate_*3));
  // A fixed test fixture, not the later editable transport or sequencer.
  constexpr std::array<unsigned,8> notes {48,48,55,51,48,60,55,48};
  constexpr std::array<unsigned,8> legatoNotes {48,55,51,48,60,55,48,43};
  for(unsigned i=0;i<notes.size();i++){
    const auto on=static_cast<unsigned>(sampleRate_*i*0.5);
    const auto off=on+static_cast<unsigned>(sampleRate_*(demoPatch==5?0.55:0.4));
    const auto note=demoPatch==5?legatoNotes[i]:notes[i];
    if(!noteOn(note,i%4==0?112:96,on) || !noteOff(note,off))return false;
  }
  return true;
}
bool Engine::render(std::size_t frames) noexcept {
  if(frames>maxBlock)return false;
  peak_=0;double sum=0;
  for(unsigned i=0;i<frames;i++){
    tickParameters();
    while(eventCount_ && events_[0].frame<=clock_){
      dispatch(events_[0]);for(unsigned j=1;j<eventCount_;j++)events_[j-1]=events_[j];--eventCount_;
    }
    const unsigned priority=static_cast<unsigned>(std::round(values_[index(Param::voice_priority)]));
    if(priority!=lastPriority_){lastPriority_=priority;selectNote(false,held_>0);}
    if(powerFrames_){power_+=powerStep_;if(!--powerFrames_)power_=powerTarget_;}
    const double blend=values_[index(Param::test_enabled)];
    const double oldBlend=oldValues_[index(Param::test_enabled)];
    const double tone=(blend>0 || (crossfade_ && oldBlend>0))?dsp::sine(phase_):0;
    double audio=(blend<1?voice_.tick(values_)*(1-blend):0)+tone*values_[index(Param::master_volume)]*blend;
    if(crossfade_){
      const double previous=(oldBlend<1?oldVoice_.tick(oldValues_)*(1-oldBlend):0)+tone*oldValues_[index(Param::master_volume)]*oldBlend;
      const double fade=static_cast<double>(crossfade_--)/crossfadeLength_;
      audio=audio*(1-fade)+previous*fade;
    }
    if(blend>0 || (crossfade_ && oldBlend>0)){
      phase_+=(blend>0?values_[index(Param::test_frequency)]:oldValues_[index(Param::test_frequency)])/sampleRate_;
      if(phase_>=1)phase_-=1;
    }
    audio*=power_;
    const double limiter=values_[index(Param::master_limiter)];
    if(limiter>0){const double limited=std::clamp(audio,-0.9660508789898133,0.9660508789898133);audio=limiter==1?limited:audio+(limited-audio)*limiter;}
    const float sample=std::isfinite(audio)?static_cast<float>(audio):0;
    output_[0][i]=output_[1][i]=sample;peak_=std::max(peak_,std::abs(sample));sum+=static_cast<double>(sample)*sample;
    ++clock_;
    if(!crossfade_ && pendingPatch_<basicPatches.size()){const auto next=pendingPatch_;pendingPatch_=8;loadBasicPatch(next);}
  }
  rms_=frames?static_cast<float>(std::sqrt(sum/frames)):0;return true;
}
}

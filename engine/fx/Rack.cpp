#include "Rack.h"
#include <new>
namespace natura::fx {
bool Rack::prepare(double rate)noexcept {
  if(!std::isfinite(rate)||rate<44100||rate>maximumSampleRate)return false;
  if(!storage_)storage_.reset(new(std::nothrow) Storage{});
  if(!storage_)return false;
  auto* pages=reinterpret_cast<volatile unsigned char*>(storage_.get());for(std::size_t i=0;i<sizeof(Storage);i+=4096)pages[i]=0;pages[sizeof(Storage)-1]=0;
  rate_=rate;fadeFrames_=std::max(1u,static_cast<unsigned>(rate*transitionMs*.001));frame_=snapshot_=0;revision_=0;desiredOrder_={0,1,2,3,4,5,6};reset();return true;
}
void Rack::setSeed(std::uint32_t seed)noexcept {seed_=seed?seed:1;state_.ensemble.random=seed_^0x816d403bu;state_.reverb.random=seed_^0x6a09e667u;}
void Rack::reset()noexcept {state_=State{};old_=State{};state_.order=desiredOrder_;state_.origin.fill(frame_);for(unsigned i=0;i<parameters.size();i++)state_.lastControls[i]=state_.lastTargets[i]=parameters[i].initial;state_.modes=modes(state_.lastTargets);transition_=panic_=0;requested_=false;dirty_=true;setSeed(seed_);}
bool Rack::move(unsigned from,unsigned to)noexcept {
  if(from>=movableCount||to>=movableCount)return false;
  const unsigned id=desiredOrder_[from];if(from<to)for(unsigned i=from;i<to;i++)desiredOrder_[i]=desiredOrder_[i+1];else for(unsigned i=from;i>to;i--)desiredOrder_[i]=desiredOrder_[i-1];desiredOrder_[to]=id;dirty_=true;++revision_;return true;
}
std::array<unsigned,6> Rack::modes(const Controls& p)const noexcept {return {static_cast<unsigned>(std::round(get(p,Param::fx_drive_mode))),static_cast<unsigned>(std::round(get(p,Param::fx_ensemble_mode))),static_cast<unsigned>(std::round(get(p,Param::fx_phaser_stages))),static_cast<unsigned>(std::round(get(p,Param::fx_delay_mode))),static_cast<unsigned>(std::round(get(p,Param::fx_reverb_mode))),static_cast<unsigned>(std::round(get(p,Param::fx_reverb_springs)))};}
bool Rack::requiresAudio(const Controls& targets)noexcept {
  if(dirty_){const bool before=requested_;requested_=false;for(unsigned i=0;i<moduleCount;i++)requested_|=targets[enabledParameters[i]]>.5&&get(targets,Param::fx_bypass)<.5;
    if(!before&&requested_&&!state_.live)state_.processing.fill(false);
    if(!requested_&&!state_.live&&!transition_){state_.order=desiredOrder_;state_.modes=modes(targets);}
    dirty_=false;
  }
  return requested_||state_.live||transition_||panic_;
}
double Rack::desiredWeight(const Controls& targets)const noexcept {
  if(panic_)return 0;
  for(unsigned i=0;i<moduleCount;i++)if(targets[mixParameters[i]]>0&&((targets[enabledParameters[i]]>.5&&get(targets,Param::fx_bypass)<.5)||state_.tail[i]))return 1;
  return 0;
}
void Rack::configure(State& s,const Controls& p,double bpm)noexcept {
  std::array<bool,moduleCount> changed{};for(unsigned m=0;m<moduleCount;m++){const auto end=m+1<moduleCount?enabledParameters[m+1]:parameters.size();for(unsigned i=enabledParameters[m];i<end;i++)changed[m]|=s.cached[i]!=p[i];}
  const bool fresh=!s.initialized,tempo=bpm!=s.bpm;
  if(fresh||changed[0])s.drive.configure(p,rate_);
  if(fresh||changed[1])s.ensemble.configure(p,rate_);
  s.phaser.configure(p,rate_,bpm);
  if(fresh||changed[3]||tempo)s.delay.configure(p,rate_,bpm,s.modes[3]);
  if(fresh||changed[4])s.reverb.configure(p,rate_,s.modes[4],s.modes[5]);
  if(fresh||changed[5])s.eq.configure(p,rate_);
  if(fresh||changed[6])s.comp.configure(p,rate_);
  for(unsigned i=firstParameter;i<parameters.size();i++)s.cached[i]=p[i];
  s.bpm=bpm;s.initialized=true;
}
Stereo Rack::process(State& s,Stereo input,const Controls& p,const Controls& targets,double bpm,bool old)noexcept {
  if(!s.initialized||(s.counter++&15)==0)configure(s,p,bpm);
  const auto original=input;const double global=fadeShape(s.global.tick(get(targets,Param::fx_bypass)<.5&&!panic_?1:0,fadeFrames_));input={input.left*global,input.right*global};
  s.live=false;
  for(unsigned position=0;position<moduleCount;position++){
    const unsigned module=s.order[position];const double goal=targets[enabledParameters[module]]>.5&&!panic_?1:0,active=fadeShape(s.active[module].tick(goal,fadeFrames_)),mix=std::clamp(p[mixParameters[module]]*.01,0.0,1.0);
    const bool tailModule=module==3||module==4,run=active>0||(tailModule&&s.tail[module]);
    if(!run){s.processing[module]=false;continue;}
    if(!s.processing[module]){s.origin[module]=frame_;s.processing[module]=true;}
    const Access access{frame_,s.origin[module],snapshot_,old};Stereo wet{},feed=tailModule?Stereo{input.left*active,input.right*active}:input;
    switch(module){case 0:wet=s.drive.tick(feed,s.modes[0],rate_);break;case 1:wet=s.ensemble.tick(feed,s.modes[1],rate_,*storage_,access);break;case 2:wet=s.phaser.tick(feed,s.modes[2],rate_);break;case 3:wet=s.delay.tick(feed,s.modes[3],rate_,*storage_,access);break;case 4:wet=s.reverb.tick(feed,s.modes[4],rate_,*storage_,access);break;case 5:wet=s.eq.tick(feed);break;case 6:wet=s.comp.tick(feed);break;default:break;}
    if(tailModule){const double energy=std::max({std::abs(feed.left),std::abs(feed.right),std::abs(wet.left),std::abs(wet.right)});if(energy>1e-9){s.tail[module]=true;s.quiet[module]=0;}else if(s.tail[module]&&++s.quiet[module]>rate_*(module==3?maximumDelaySeconds+.1:1.0))s.tail[module]=false;input={input.left*(1-active*mix)+wet.left*mix,input.right*(1-active*mix)+wet.right*mix};}
    else input={input.left+(wet.left-input.left)*active*mix,input.right+(wet.right-input.right)*active*mix};
    if(!std::isfinite(input.left))input.left=0;
    if(!std::isfinite(input.right))input.right=0;
    s.live|=(active>0&&global>0)||s.tail[module];
  }
  s.lastControls=p;s.lastTargets=targets;
  return {input.left+original.left*(1-global),input.right+original.right*(1-global)};
}
Stereo Rack::frame(Stereo input,const Controls& p,const Controls& targets,double bpm)noexcept {
  if(!requiresAudio(targets)){++frame_;return input;}
  auto desiredModes=modes(targets);
  const bool bypass=get(targets,Param::fx_bypass)>.5;
  if(state_.tail[3]&&(bypass||targets[enabledParameters[3]]<.5))desiredModes[3]=state_.modes[3];
  if(state_.tail[4]&&(bypass||targets[enabledParameters[4]]<.5)){desiredModes[4]=state_.modes[4];desiredModes[5]=state_.modes[5];}
  if(!transition_&&(desiredOrder_!=state_.order||desiredModes!=state_.modes)){
    old_=state_;snapshot_=frame_;transition_=fadeFrames_;state_.order=desiredOrder_;state_.modes=desiredModes;state_.initialized=false;++revision_;
  }
  Stereo previous{};if(transition_)previous=process(old_,input,old_.lastControls,old_.lastTargets,old_.bpm,true);
  auto output=process(state_,input,p,targets,bpm,false);
  if(transition_){const double old=1-fadeShape(1-static_cast<double>(transition_--)/fadeFrames_);output={previous.left*old+output.left*(1-old),previous.right*old+output.right*(1-old)};}
  if(panic_){const double gain=static_cast<double>(panic_)/fadeFrames_;output={input.left+(output.left-input.left)*gain,input.right+(output.right-input.right)*gain};if(!--panic_)reset();}
  ++frame_;return output;
}
}

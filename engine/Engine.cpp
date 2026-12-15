#include "fx/Fixtures.h"
#include "Engine.h"
#include "patch/BasicPatches.h"
#include "seq/Fixtures.h"
#include "patch/State.h"
#include <algorithm>
#include <cmath>
#include <limits>
namespace natura {
namespace {constexpr unsigned internal=16;struct ScopedEdit {Engine& engine;explicit ScopedEdit(Engine& e)noexcept:engine(e){engine.beginEdit();}~ScopedEdit(){engine.endEdit();}};}
bool Engine::prepare(double rate,unsigned factor) noexcept {
  tuning_={};morph_.active=false;morphAmount_=-1;morphEpoch_=0;morphSide_=false;mappingScope_=1;soundStamp_=0;
  if(!std::isfinite(rate)||rate<44100||rate>192000||(factor!=2&&factor!=4&&factor!=8))return false;
  if(!history_.prepare()||!effects_.prepare(rate))return false;
  fxOutput_.prepare(rate);fxBlend_={};
  sampleRate_=rate;clock_=0;forecastEventCount_=0;forecastFrame_=forecastPulse_=lastScheduledStart_=0;forecasting_=applyingTempo_=false;forecastClock_.prepare(rate);valueEpoch_=oldValueEpoch_=1;eventCount_=eventErrors_=changingCount_=0;patch_=lastPriority_=0;pendingPatch_=~0u;
  crossfade_=0;phase_=power_=powerStep_=powerTarget_=0;powerFrames_=0;crossfadeLength_=static_cast<unsigned>(rate*0.01);peak_=rms_=0;
  for(unsigned i=0;i<parameters.size();i++){values_[i]=targets_[i]=parameters[i].initial;remaining_[i]=0;steps_[i]=0;}
  values_[index(Param::quality_mode)]=targets_[index(Param::quality_mode)]=factor==2?0:factor==8?2:1;
  baseTargets_=values_;oldValues_=values_;channels_.fill({});expressions_.fill({});oldExpressions_=expressions_;keys_.fill(-1);
  lowerMembers_=upperMembers_=0;keyboardOctave_=3;keyboardVelocity_=100;expressionDirty_=topologyDirty_=zoneDirty_=priorityDirty_=true;hostFrameSet_=looping_=panelHold_=false;hostFrame_=0;
  bank_.prepare(rate,factor);oldBank_.prepare(rate,factor);pendingPlan_=mod::Plan{};planDirty_=false;stateRevision_=0;learn_=mod::MidiLearn{};queuedOverrides_.fill(false);
  lockEditSteps_=0;lockEditPattern_=0;recorder_={};song_={};songPlayer_={};songMode_=restoring_=recordTake_=pendingPatchEdit_=false;seed_=1;
  transportClock_.prepare(rate);sequencer_.prepare();arp_.prepare();midiOutputRead_=midiOutputWrite_=0;
  transposeHeld_={};laneValues_.fill(0);transportTempo_=-1;sequenceStartBeat_=0;nextClick_=clickPhase_=clickEnvelope_=0;nextClockPulse_=0;
  lastTap_=~std::uint64_t{};tapCount_=entryStep_=activeLockCount_=sequenceRevision_=lastInputRoute_=0;sequenceEnabled_=arpEnabled_=stepEntry_=clockSend_=false;
  for(auto& c:output_)c.fill(0);
  for(auto& c:input_)c.fill(0);
  return true;
}
bool Engine::setParameter(unsigned i,float value) noexcept {
  if(i>=parameters.size()||!std::isfinite(value))return false;
  if(!restoring_&&morph_.active&&selection::morphParameter(i)&&!morphControl(i))bakeMorph();
  if(parameters[i].quantum>0)value=static_cast<float>(std::round(value/parameters[i].quantum)*parameters[i].quantum);
  if(i==index(Param::clock_tempo)&&targets_[index(Param::clock_source)]>.5&&!applyingTempo_&&!restoring_)return true;
  if(i==index(Param::clock_source)&&value>.5)for(unsigned j=0;j<eventCount_;){if(events_[j].kind==Kind::Tempo){for(unsigned k=j+1;k<eventCount_;k++)events_[k-1]=events_[k];--eventCount_;}else ++j;}
  if(i==index(Param::clock_tempo)&&!applyingTempo_&&targets_[index(Param::clock_send)]>.5&&targets_[index(Param::clock_source)]<.5){const auto& p=parameters[i];const auto tenths=static_cast<unsigned>(std::llround(std::clamp(value,p.minimum,p.maximum)*10));return enqueueClock({clock_+static_cast<std::uint64_t>(sampleRate_*.12),Kind::Tempo,0,tenths,0});}
  if(!restoring_&&lockEditSteps_&&parameters[i].automatable){
    auto& p=sequencer_.patterns[lockEditPattern_];unsigned slot=seq::lockCount;for(unsigned l=0;l<seq::lockCount;l++)if(p.lockParameters[l]==i){slot=l;break;}if(slot==seq::lockCount)for(unsigned l=0;l<seq::lockCount;l++)if(p.lockParameters[l]==~0u){slot=l;break;}if(slot==seq::lockCount)return false;
    for(unsigned s=0;s<seq::stepCount;s++)if(lockEditSteps_&(std::uint64_t{1}<<s))sequencer_.lock(lockEditPattern_,s,slot,i,std::clamp(value,parameters[i].minimum,parameters[i].maximum),true);
    return true;
  }
  baseTargets_[i]=std::clamp(value,parameters[i].minimum,parameters[i].maximum);
  if(!restoring_&&!countingIn())recorder_.parameter(sequencer_,transportClock_,i,baseTargets_[i]);
  if(pendingPatch_!=~0u&&!parameters[i].id.starts_with("clock.")&&!parameters[i].id.starts_with("seq.")){queuedValues_[i]=std::clamp(static_cast<double>(value),static_cast<double>(parameters[i].minimum),static_cast<double>(parameters[i].maximum));queuedOverrides_[i]=true;return true;}
  for(unsigned slot=0;slot<activeLockCount_;slot++)if(activeLocks_[slot]==i)return true;
  return setEffectiveParameter(i,value);
}
bool Engine::setEffectiveParameter(unsigned i,double value)noexcept {
  if(i>=fx::firstParameter)effects_.invalidate();
  if(i>=parameters.size()||!std::isfinite(value))return false;
  if(parameters[i].quantum>0)value=static_cast<float>(std::round(value/parameters[i].quantum)*parameters[i].quantum);
  if(i==index(Param::voice_mode)||i==index(Param::voice_polyphony)||i==index(Param::unison_enabled)||i==index(Param::unison_count)||i==index(Param::quality_mode))topologyDirty_=true;
  if(i==index(Param::midi_mpe)||i==index(Param::midi_members)||i==index(Param::midi_uppermembers)){zoneDirty_=true;if(i!=index(Param::midi_mpe))zoneLastUpper_=i==index(Param::midi_uppermembers);}
  if(i==index(Param::voice_priority))priorityDirty_=true;
  const auto& p=parameters[i];targets_[i]=std::clamp(value,double(p.minimum),double(p.maximum));expressionDirty_=true;
  if(!clock_&&!powerFrames_&&power_==0){values_[i]=targets_[i];++valueEpoch_;return true;}
  if(!remaining_[i])changing_[changingCount_++]=i;
  remaining_[i]=std::max(1u,static_cast<unsigned>(sampleRate_*p.smoothingMs*0.001));steps_[i]=(targets_[i]-values_[i])/remaining_[i];return true;
}
void Engine::tickParameters() noexcept {
  if(changingCount_)++valueEpoch_;
  for(unsigned j=0;j<changingCount_;){const unsigned i=changing_[j];values_[i]+=steps_[i];if(i>=index(Param::midi_mpe))expressionDirty_=true;
    if(!--remaining_[i]){values_[i]=targets_[i];changing_[j]=changing_[--changingCount_];}else ++j;}
}
void Engine::setPower(bool enabled) noexcept {powerTarget_=enabled?1:0;powerFrames_=crossfadeLength_;powerStep_=(powerTarget_-power_)/powerFrames_;if(!enabled)allNotesOff(false);}
void Engine::setSeed(std::uint32_t seed) noexcept {seed_=seed?seed:1;bank_.setSeed(seed);oldBank_.setSeed(seed);effects_.setSeed(seed);sequencer_.seed(seed);arp_.seed(seed);}
bool Engine::enqueue(Event event) noexcept {
  if(eventCount_==events_.size()){++eventErrors_;return false;}unsigned at=eventCount_;
  while(at&&events_[at-1].frame>event.frame){events_[at]=events_[at-1];--at;}events_[at]=event;++eventCount_;return true;
}
bool Engine::noteOn(unsigned note,unsigned v,unsigned offset,unsigned channel) noexcept {if(note>=128||v>127||channel>=VoiceBank::channels){++eventErrors_;return false;}return enqueue({clock_+offset,Kind::Note,channel,note,v});}
bool Engine::noteOff(unsigned note,unsigned offset,unsigned channel) noexcept {return noteOn(note,0,offset,channel);}
bool Engine::midi(unsigned status,unsigned a,unsigned b,unsigned offset) noexcept {
  if(status<0x80||status>0xff||a>127||b>127||(status>=0xf0&&status!=0xf2&&status<0xf8)){++eventErrors_;return false;}
  return enqueue({clock_+offset,Kind::Midi,status,a,b});
}
bool Engine::midiTimestamp(unsigned status,unsigned a,unsigned b,double stamp,double perf,double context) noexcept {
  if(!std::isfinite(stamp)||!std::isfinite(perf)||!std::isfinite(context)){++eventErrors_;return false;}
  const double at=(context+(stamp-perf)*0.001)*sampleRate_-hostFrame_;
  const auto offset=static_cast<unsigned>(std::clamp(std::round(at-static_cast<double>(clock_)),0.0,sampleRate_*2));
  if(status==0xf8&&a<=127&&b<=127)return enqueue({clock_+offset,Kind::Midi,status,a,b,stamp*sampleRate_*.001});
  return midi(status,a,b,offset);
}
bool Engine::keyboard(unsigned key,bool down) noexcept {
  if(key>=keyboardCodes.size())return false;
  if(key==17){panelHold_=down;for(unsigned channel:{internal,17u}){bank_.pedal(channel,down||channels_[0].pedal,soundValues());oldBank_.pedal(channel,down||channels_[0].pedal,oldValues_);arp_.sustain(channel,down||channels_[0].pedal,soundTarget(index(Param::arp_latch))>.5);}return true;}
  if(key>=keys_.size()){
    if(down){if(key==13)keyboardOctave_=std::max(0,keyboardOctave_-1);if(key==14)keyboardOctave_=std::min(8,keyboardOctave_+1);if(key==15)keyboardVelocity_=std::max(16u,keyboardVelocity_-std::min(16u,keyboardVelocity_));if(key==16)keyboardVelocity_=std::min(127u,keyboardVelocity_+16);}
    return true;
  }
  if(down&&keys_[key]<0){const auto note=static_cast<unsigned>((keyboardOctave_+1)*12)+key;keys_[key]=static_cast<int>(note);return noteOn(note,keyboardVelocity_);}
  if(!down&&keys_[key]>=0){const auto note=static_cast<unsigned>(keys_[key]);keys_[key]=-1;return noteOff(note);}
  return true;
}
void Engine::allNotesOff(bool hard) noexcept {++sequenceRevision_;recorder_.finish(sequencer_,transportClock_.beat());if(recordTake_){endEdit();recordTake_=false;}songPlayer_.stop();lockEditSteps_=0;panelHold_=false;if(hard)effects_.panic();if(forecasting_){midiOut(0);midiOut(0xfc);if(lastScheduledStart_>clock_)midiOut(0xfc,0,0,lastScheduledStart_+1);}forecasting_=false;forecastEventCount_=0;sequencer_.fill(false);eventCount_=0;looping_=false;keys_.fill(-1);for(unsigned i=0;i<activeLockCount_;i++)setEffectiveParameter(activeLocks_[i],static_cast<float>(baseTargets_[activeLocks_[i]]));activeLockCount_=0;transportClock_.stop();sequencer_.reset(transportClock_.beat());arp_.clear();arp_.reset(transportClock_.beat());transposeHeld_={};bank_.allNotesOff(hard);oldBank_.allNotesOff(hard);for(auto& c:channels_)c.pedal=false;}
unsigned Engine::velocity(unsigned value)const noexcept {
  const auto mode=static_cast<unsigned>(std::round(values_[index(Param::midi_velocitycurve)]));const double v=value/127.0;
  return static_cast<unsigned>(std::clamp(std::round(mode==0?std::sqrt(v)*127:mode==2?v*v*127:mode==3?values_[index(Param::midi_fixedvelocity)]:value),1.0,127.0));
}
int Engine::manager(unsigned c)const noexcept {
  if(lowerMembers_&&c>=1&&c<=lowerMembers_)return 0;
  if(upperMembers_&&c<15&&c>=15-upperMembers_)return 15;
  return -1;
}
void Engine::configureZones() noexcept {
  if(!zoneDirty_)return;
  zoneDirty_=false;
  unsigned low=targets_[index(Param::midi_mpe)]>0.5?static_cast<unsigned>(std::round(targets_[index(Param::midi_members)])):0;
  unsigned high=targets_[index(Param::midi_mpe)]>0.5?static_cast<unsigned>(std::round(targets_[index(Param::midi_uppermembers)])):0;
  if(low&&high&&low+high>14){if(zoneLastUpper_)low=high>=15?0:14-high;else high=low>=15?0:14-low;}
  if(targets_[index(Param::midi_mpe)]>0.5){targets_[index(Param::midi_members)]=low;targets_[index(Param::midi_uppermembers)]=high;baseTargets_[index(Param::midi_members)]=low;baseTargets_[index(Param::midi_uppermembers)]=high;}
  if(low==lowerMembers_&&high==upperMembers_)return;
  bank_.allNotesOff();oldBank_.allNotesOff();channels_.fill({});lowerMembers_=low;upperMembers_=high;if(panelHold_)for(unsigned channel:{internal,17u}){bank_.pedal(channel,true,soundValues());arp_.sustain(channel,true,soundTarget(index(Param::arp_latch))>.5);}expressionDirty_=true;
}
void Engine::controller(unsigned c,unsigned cc,unsigned v) noexcept {
  if(c>=channels_.size()){++eventErrors_;return;}
  auto& ch=channels_[c];const int zone=manager(c);
  const unsigned revision=learn_.revision();if(!learn_.captured(c,cc)){++eventErrors_;return;}if(revision!=learn_.revision())++stateRevision_;
  if(learn_.apply(c,cc,v,mappingScope_,[&](unsigned p,double value){setParameter(p,static_cast<float>(value));}))return;
  // MPE member channels carry only per-note expressive controllers and RPN.
  if(zone>=0&&cc!=74&&cc!=101&&cc!=100&&cc!=6&&cc!=38)return;
  if(cc==101){ch.rpnMsb=v;}
  if(cc==100){ch.rpnLsb=v;}
  if(cc==6||cc==38){
    if(cc==6)ch.dataMsb=v;else ch.dataLsb=v;
    if(ch.rpnMsb==0&&ch.rpnLsb==0){const double range=std::min(96.0,ch.dataMsb+ch.dataLsb*0.01);if(zone>=0){for(unsigned member=0;member<16;member++)if(manager(member)==zone)channels_[member].bendRange=range;}else ch.bendRange=range;}
    if(cc==6&&ch.rpnMsb==0&&ch.rpnLsb==6&&(c==0||c==15)){
      unsigned low=lowerMembers_,high=upperMembers_;const unsigned count=std::min(15u,v);
      if(c==0){low=count;if(low>=15)high=0;else if(high&&low+high>14)high=14-low;}
      else{high=count;if(high>=15)low=0;else if(low&&low+high>14)low=14-high;}
      setParameter(index(Param::midi_members),static_cast<float>(low));setParameter(index(Param::midi_uppermembers),static_cast<float>(high));setParameter(index(Param::midi_mpe),(low||high)?1.f:0.f);configureZones();
    }
  }
  if(cc==1){ch.wheel=v;ch.wheelSeen=true;}
  if(cc==7){ch.volume=v;}
  if(cc==11){ch.expression=v;}
  if(cc==10){ch.pan=v;}
  if(cc==74){ch.slide=v;}
  if(cc==64){ch.pedal=v>=64;arp_.sustain(c,ch.pedal,soundTarget(index(Param::arp_latch))>.5);bank_.pedal(c,ch.pedal,soundValues());if((c==0&&lowerMembers_)||(c==15&&upperMembers_))for(unsigned member=0;member<16;member++)if(manager(member)==static_cast<int>(c)){bank_.pedal(member,ch.pedal||channels_[member].pedal,soundValues());arp_.sustain(member,ch.pedal||channels_[member].pedal,soundTarget(index(Param::arp_latch))>.5);}if(c==0)for(unsigned target:{internal,17u}){bank_.pedal(target,ch.pedal||panelHold_,soundValues());arp_.sustain(target,ch.pedal||panelHold_,soundTarget(index(Param::arp_latch))>.5);}}
  if(cc==120||cc==123||cc==121){
    for(unsigned target=0;target<VoiceBank::channels;target++)if(target==c||(target<16&&manager(target)==static_cast<int>(c))||(target>=16&&c==0)){
      if(cc==120||cc==123)arp_.clearChannel(target);
      if(cc==120){bank_.channelPanic(target);oldBank_.channelPanic(target);}
      if(cc==123)bank_.channelOff(target,soundValues());
      if(cc==121){if(target<16)channels_[target]={};bank_.pedal(target,false,soundValues());arp_.sustain(target,false,soundTarget(index(Param::arp_latch))>.5);}
    }
  }
  Param mapped=Param::test_frequency;bool map=true;
  if(cc==71)mapped=Param::filter_emphasis;else if(cc==74&&zone<0&&!((c==0&&lowerMembers_)||(c==15&&upperMembers_)))mapped=Param::filter_cutoff;else if(cc==73)mapped=Param::ampenv_attack;else if(cc==72)mapped=Param::ampenv_release;else if(cc==5)mapped=Param::voice_glide;else map=false;
  if(map){const auto& p=definition(mapped);const double u=v/127.0;const double value=p.logarithmic?p.minimum*std::pow(p.maximum/p.minimum,u):p.minimum+(p.maximum-p.minimum)*std::pow(u,1/p.skew);setParameter(index(mapped),static_cast<float>(value));}
  expressionDirty_=true;
}
void Engine::dispatch(const Event& e) noexcept {
  if(e.kind==Kind::Tempo){if(targets_[index(Param::clock_source)]<.5){applyingTempo_=true;setParameter(index(Param::clock_tempo),e.one*.1f);applyingTempo_=false;}return;}
  if(e.kind==Kind::Transport){runTransport(static_cast<Transport>(e.status));return;}
  if(e.kind==Kind::Note){performNote(e.one,e.two,e.status);return;}
  if(e.status>=0xf0){if(targets_[index(Param::clock_source)]>.5){if(e.status==0xf8){transportClock_.pulse(clock_,e.pulseTimestamp);applyingTempo_=true;setParameter(index(Param::clock_tempo),static_cast<float>(transportClock_.lockedTempo()));applyingTempo_=false;}else if(e.status==0xfa)runTransport(Transport::Restart);else if(e.status==0xfb)runTransport(Transport::Continue);else if(e.status==0xfc)runTransport(Transport::Stop);else if(e.status==0xf2){transportClock_.seek(e.one+(e.two<<7));sequencer_.release([&](seq::Event event){sequenceEvent(event);});sequencer_.seek(transportClock_.beat());arp_.release([&](seq::Event event){arpEvent(event);});arp_.reset(transportClock_.beat());nextClick_=std::ceil(transportClock_.beat());nextClockPulse_=static_cast<std::uint64_t>(std::ceil(transportClock_.beat()*24));}}return;}
  const unsigned c=e.status&15,type=e.status&0xf0;auto& ch=channels_[c];
  if(type==0x90&&e.two){performNote(e.one,e.two,c);return;}
  if(type==0x80||type==0x90){if(expressionDirty_)updateExpressions();bank_.latchExpression(c,e.one,expressions_[c]);performNote(e.one,0,c,type==0x80?e.two:0);return;}
  if(type==0xb0)controller(c,e.one,e.two);
  if(type==0xe0){ch.bend=e.one+(e.two<<7);expressionDirty_=true;}
  if(type==0xd0){ch.pressure=e.one;expressionDirty_=true;}
  if(type==0xa0&&manager(c)<0)bank_.polyPressure(c,e.one,e.two/127.0);
  if(type==0xc0&&manager(c)<0)loadBasicPatch(e.one);
}
void Engine::updateExpressions() noexcept {
  const auto bend=[&](unsigned c,bool member){const auto& ch=channels_[c];const double v=(static_cast<double>(ch.bend)-8192)/(ch.bend<8192?8192:8191);const double range=ch.bendRange>=0?ch.bendRange:member?values_[index(Param::midi_mpebend)]:values_[index(v<0?Param::midi_benddown:Param::midi_bendup)];return v*range;};
  const auto controls=[&](unsigned c,bool slide){const auto& ch=channels_[c];return Expression{bend(c,manager(c)>=0),ch.pressure/127.0,slide?(static_cast<double>(ch.slide)-64)/(ch.slide<64?64:63):0,(ch.volume/127.0)*(ch.expression/127.0),(static_cast<double>(ch.pan)-64)/64};};
  for(unsigned c=0;c<16;c++){
    const int z=manager(c);const bool master=(c==0&&lowerMembers_)||(c==15&&upperMembers_);
    expressions_[c].bendUnit=(static_cast<double>(channels_[c].bend)-8192)/(channels_[c].bend<8192?8192:8191);expressions_[c].globalBendUnit=z>=0?(static_cast<double>(channels_[static_cast<unsigned>(z)].bend)-8192)/(channels_[static_cast<unsigned>(z)].bend<8192?8192:8191):0;
    expressions_[c].mpe=z>=0;expressions_[c].note=controls(c,z>=0||master);
    const auto& wheel=channels_[z>=0?static_cast<unsigned>(z):c];expressions_[c].wheel=wheel.wheelSeen?wheel.wheel/127.0:values_[index(Param::controllers_wheel)];
    expressions_[c].global=z>=0?controls(static_cast<unsigned>(z),true):Expression{};
  }
  for(unsigned c=16;c<expressions_.size();c++)expressions_[c]=expressions_[0];
  expressionDirty_=false;
}
void Engine::transition(const Topology& topology) noexcept {oldBank_=bank_;oldValues_=morph_.active?morphValues_:values_;oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;bank_.remap(oldBank_,topology,morph_.active?morphValues_:values_);bank_.setTuning(tuning_.table);crossfade_=crossfadeLength_;}
bool Engine::loadBasicPatch(unsigned patch) noexcept {
  if(patch>=basicPatches.size())return false;
  if(!pendingPatchEdit_){beginEdit();pendingPatchEdit_=true;}
  if(morph_.active)bakeMorph();
  if(crossfade_){pendingPatch_=patch;pendingPlan_=basicPlan(patch);planDirty_=false;queuedOverrides_.fill(false);++stateRevision_;return true;}
  applyPatch(patch,false);return true;
}
void Engine::applyPatch(unsigned patch,bool queued)noexcept {
  mappingScope_=patch+1;soundStamp_=0;
  oldBank_=bank_;oldValues_=values_;oldValueEpoch_=valueEpoch_;oldExpressions_=expressions_;crossfade_=crossfadeLength_;patch_=patch;
  for(unsigned i=0;i<parameters.size();i++){
    const bool retained=i==index(Param::quality_mode)||parameters[i].id.starts_with("clock.")||parameters[i].id.starts_with("seq.");
    const double current=targets_[i];baseTargets_[i]=queued&&queuedOverrides_[i]?queuedValues_[i]:retained?baseTargets_[i]:basicValue(patch,i);
    double effective=retained?current:baseTargets_[i];for(unsigned slot=0;slot<activeLockCount_;slot++)if(activeLocks_[slot]==i)effective=activeLockValues_[slot];
    values_[i]=targets_[i]=effective;remaining_[i]=0;steps_[i]=0;
  }
  ++valueEpoch_;
  if(!queued)pendingPlan_=basicPlan(patch);
  bank_.remap(oldBank_,Topology::from(targets_),values_);bank_.setTuning(tuning_.table);bank_.setPlan(pendingPlan_);planDirty_=false;queuedOverrides_.fill(false);++stateRevision_;
  changingCount_=0;for(unsigned i=fx::firstParameter;i<parameters.size();i++){values_[i]=oldValues_[i];remaining_[i]=std::max(1u,static_cast<unsigned>(sampleRate_*parameters[i].smoothingMs*.001));steps_[i]=(targets_[i]-values_[i])/remaining_[i];changing_[changingCount_++]=i;}effects_.invalidate();expressionDirty_=zoneDirty_=priorityDirty_=true;topologyDirty_=false;
  if(pendingPatchEdit_){pendingPatchEdit_=false;endEdit();}
}
bool Engine::setRoute(unsigned slot,unsigned source,unsigned destination,unsigned via,unsigned curve)noexcept {auto valid=pendingPlan_;if(!valid.setRoute(slot,source,destination,via,curve))return false;ScopedEdit edit(*this);if(morph_.active&&destination!=index(Param::selection_evolve)&&(slot>=mod::slots||pendingPlan_.routes[slot].destination!=index(Param::selection_evolve)))bakeMorph();if(!pendingPlan_.setRoute(slot,source,destination,via,curve))return false;if(morph_.active)syncMorphRoute(slot);if(!source){const auto restoring=restoring_;restoring_=true;setParameter(index(Param::matrix1_amount)+slot,0);restoring_=restoring;}planDirty_=true;++stateRevision_;return true;}
bool Engine::assignModulation(unsigned source,unsigned destination)noexcept {if(!source||source>=mod::sourceCount||destination>=parameters.size()||!parameters[destination].modulatable)return false;ScopedEdit edit(*this);if(morph_.active&&destination!=index(Param::selection_evolve))bakeMorph();const int slot=pendingPlan_.assign(source,destination);if(slot<0)return false;if(morph_.active)syncMorphRoute(static_cast<unsigned>(slot));setParameter(index(Param::matrix1_amount)+static_cast<unsigned>(slot),static_cast<float>(mod::assignmentAmount));planDirty_=true;++stateRevision_;return true;}
bool Engine::setMacroTarget(unsigned macro,unsigned slot,unsigned destination,double low,double high)noexcept {
  if(macro>=mod::macroCount||slot>=mod::macroTargets||(destination!=mod::noDestination&&(destination>=parameters.size()||!parameters[destination].modulatable||!std::isfinite(low)||!std::isfinite(high))))return false;
  ScopedEdit edit(*this);
  if(morph_.active&&destination!=index(Param::selection_evolve)&&(macro>=mod::macroCount||slot>=mod::macroTargets||pendingPlan_.macros[macro][slot].destination!=index(Param::selection_evolve)))bakeMorph();
  if(destination!=mod::noDestination&&(destination>=parameters.size()||!std::isfinite(low)||!std::isfinite(high)))return false;
  const double anchor=destination<parameters.size()?mod::normalized(destination,target(destination)):0;
  if(!pendingPlan_.setMacro(macro,slot,destination,destination<parameters.size()?mod::normalized(destination,low):0,destination<parameters.size()?mod::normalized(destination,high):1,anchor))return false;
  if(morph_.active){syncMorphMacro(macro,slot);}
  planDirty_=true;++stateRevision_;return true;
}
bool Engine::assignMacro(unsigned macro,unsigned destination)noexcept {
  if(macro>=mod::macroCount||destination>=parameters.size()||!parameters[destination].modulatable)return false;
  for(unsigned i=0;i<mod::macroTargets;i++){
    if(pendingPlan_.macros[macro][i].destination==mod::noDestination){const double n=mod::normalized(destination,target(destination));return setMacroTarget(macro,i,destination,mod::physical(destination,n),mod::physical(destination,std::min(1.0,n+mod::assignmentAmount)));}
  }
  return false;
}
bool Engine::setMacroLabel(unsigned macro,const char* text,unsigned bytes)noexcept {ScopedEdit edit(*this);if(!pendingPlan_.label(macro,text,bytes))return false;if(morph_.active){morph_.a.plan.labels[macro]=morph_.b.plan.labels[macro]=morphPlan_.labels[macro]=pendingPlan_.labels[macro];}planDirty_=true;++stateRevision_;return true;}
bool Engine::learn(unsigned p,bool perPatch,bool omni,double low,double high)noexcept {if(!learn_.arm(p,perPatch?(pendingPatch_==~0u?mappingScope_:pendingPatch_+1):0,omni,low,high))return false;++stateRevision_;return true;}
bool Engine::importMappings(std::string_view text)noexcept {if(!learnStaging_.read(text,std::numeric_limits<unsigned>::max()))return false;learn_=learnStaging_;++stateRevision_;return true;}
double Engine::modulationRange(unsigned i,bool high)const noexcept {
  if(i>=parameters.size())return 0;
  double lo=0,hi=0;
  for(unsigned r=0;r<mod::slots;r++){const auto& route=pendingPlan_.routes[r];if(!route.source||route.destination!=i)continue;const auto a=mod::sourceBounds[route.source],b=route.via?mod::sourceBounds[route.via]:mod::Bounds{1,1};
    const std::array<double,4> products{mod::curve(a.low,route.curve)*b.low,mod::curve(a.low,route.curve)*b.high,mod::curve(a.high,route.curve)*b.low,mod::curve(a.high,route.curve)*b.high};const double amount=target(index(Param::matrix1_amount)+r)*parameters[i].modSpan;
    double slotLo=0,slotHi=0;for(double x:products){slotLo=std::min(slotLo,x*amount);slotHi=std::max(slotHi,x*amount);}lo+=slotLo;hi+=slotHi;
  }
  for(const auto& macro:pendingPlan_.macros)for(const auto& t:macro)if(t.destination==i){lo+=std::min(0.0,std::min(t.low,t.high)-t.anchor);hi+=std::max(0.0,std::max(t.low,t.high)-t.anchor);}
  const double offset=high?hi:lo;
  return offset==0?target(i):mod::physical(i,mod::normalized(i,target(i))+offset);
}
bool Engine::scheduleDemo() noexcept {
  const auto p=pendingPatch_<basicPatches.size()?pendingPatch_:patch_;
  if(p==11){
    constexpr std::array<unsigned,4> chord{48,51,55,58};
    for(unsigned i=0;i<chord.size();i++){
      const unsigned c=i+1;
      if(!midi(0x90+c,chord[i],100)||!midi(0xd0+c,40+i*20,0,static_cast<unsigned>(sampleRate_*0.5))||!midi(0xb0+c,74,48+i*16,static_cast<unsigned>(sampleRate_))||!midi(0xe0+c,0,66+i,static_cast<unsigned>(sampleRate_*1.5))||!midi(0x80+c,chord[i],0,static_cast<unsigned>(sampleRate_*3.2)))return false;
    }
  }
  else if(Topology::from(targets_).mode==2){constexpr std::array<unsigned,8> chord{48,55,60,63,67,70,74,79};for(unsigned n:chord)if(!noteOn(n,100)||!noteOff(n,static_cast<unsigned>(sampleRate_*3.2)))return false;}
  else if(p==7){if(!noteOn(48,100)||!noteOff(48,static_cast<unsigned>(sampleRate_*3)))return false;}
  else{constexpr std::array<unsigned,8> notes{48,48,55,51,48,60,55,48},legato{48,55,51,48,60,55,48,43};for(unsigned i=0;i<notes.size();i++){const auto on=static_cast<unsigned>(sampleRate_*i*0.5),off=on+static_cast<unsigned>(sampleRate_*(p==5?0.55:0.4));const auto n=p==5?legato[i]:notes[i];if(!noteOn(n,i%4==0?112:96,on)||!noteOff(n,off))return false;}}
  nextDemo_=clock_+static_cast<std::uint64_t>(sampleRate_*4);return true;
}
bool Engine::holdFixture() noexcept {
  allNotesOff();
  if(Topology::from(targets_).mode==2){for(unsigned n:{48u,55u,60u,63u,67u,70u,74u,79u})if(!noteOn(n,100))return false;return true;}
  return noteOn(48,100);
}
bool Engine::playDemo() noexcept {allNotesOff();looping_=targets_[index(Param::audition_loop)]>0.5;return scheduleDemo();}
bool Engine::render(std::size_t frames) noexcept {
  if(frames>maxBlock)return false;
  peak_=0;double sum=0;
  for(unsigned i=0;i<frames;i++){
    tickParameters();updateMorph();configureZones();
    if(priorityDirty_){const auto priority=static_cast<unsigned>(std::round(soundTarget(index(Param::voice_priority))));if(priority!=lastPriority_){lastPriority_=priority;bank_.priorityChanged(soundValues(),morph_.active?morphValues_:targets_);}priorityDirty_=false;}
    if(!crossfade_&&topologyDirty_){const auto topology=Topology::from(morph_.active?morphValues_:targets_);if(!(bank_.topology()==topology))transition(topology);topologyDirty_=false;}
    if(!crossfade_&&planDirty_&&pendingPatch_==~0u){oldBank_=bank_;oldValues_=morph_.active?morphValues_:values_;oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;bank_.setPlan(morph_.active?morphPlan_:pendingPlan_);crossfade_=crossfadeLength_;planDirty_=false;}
    if(looping_&&clock_>=nextDemo_){if(targets_[index(Param::audition_loop)]>0.5)scheduleDemo();else looping_=false;}
    while(eventCount_&&events_[0].frame<=clock_){dispatch(events_[0]);for(unsigned j=1;j<eventCount_;j++)events_[j-1]=events_[j];--eventCount_;}
    timing();
    updateMorph();const auto& live=morph_.active?morphValues_:values_;const auto& liveTargets=morph_.active?morphValues_:targets_;
    if(expressionDirty_)updateExpressions();
    if(powerFrames_){power_+=powerStep_;if(!--powerFrames_){power_=powerTarget_;if(power_==0){bank_.allNotesOff();oldBank_.allNotesOff();effects_.reset();fxOutput_.prepare(sampleRate_);fxBlend_={};}}}
    const auto clean=[](float x){return std::isfinite(x)?std::clamp(static_cast<double>(x),-16.0,16.0):0;};
    const double external=(clean(input_[0][i])+clean(input_[1][i]))*0.5;
    const double blend=values_[index(Param::test_enabled)],oldBlend=oldValues_[index(Param::test_enabled)];
    const double tone=(blend>0||(crossfade_&&oldBlend>0))?dsp::sine(phase_):0;
    const bool fxNeeded=(power_>0||powerFrames_>0||powerTarget_>0)&&(effects_.requiresAudio(liveTargets)||fxBlend_.value>0);Stereo raw{};
    Stereo audio=blend<1?bank_.frame(live,expressions_,external,morph_.active?morphOutputEpoch_:valueEpoch_,fxNeeded?&raw:nullptr):Stereo{};
    if(fxNeeded){raw.left=raw.left*(1-blend)+tone*blend;raw.right=raw.right*(1-blend)+tone*blend;}
    audio.left=audio.left*(1-blend)+tone*values_[index(Param::master_volume)]*blend;audio.right=audio.right*(1-blend)+tone*values_[index(Param::master_volume)]*blend;
    if(crossfade_){Stereo oldRaw{};auto previous=oldBlend<1?oldBank_.frame(oldValues_,oldExpressions_,external,oldValueEpoch_,fxNeeded?&oldRaw:nullptr):Stereo{};previous.left=previous.left*(1-oldBlend)+tone*oldValues_[index(Param::master_volume)]*oldBlend;previous.right=previous.right*(1-oldBlend)+tone*oldValues_[index(Param::master_volume)]*oldBlend;const double fade=static_cast<double>(crossfade_--)/crossfadeLength_;audio.left=audio.left*(1-fade)+previous.left*fade;audio.right=audio.right*(1-fade)+previous.right*fade;if(fxNeeded){raw.left=raw.left*(1-fade)+(oldRaw.left*(1-oldBlend)+tone*oldBlend)*fade;raw.right=raw.right*(1-fade)+(oldRaw.right*(1-oldBlend)+tone*oldBlend)*fade;}}
    if(fxNeeded){const auto& controls=bank_.masterValues(live);const auto wet=effects_.frame({raw.left,raw.right},controls,liveTargets,transportClock_.tempo());const auto out=fxOutput_.tick(wet,controls[index(Param::master_volume)]*controls[index(Param::selection_gain)],values_[index(Param::master_limiter)]);const double amount=fxBlend_.tick(effects_.desiredWeight(liveTargets),crossfadeLength_);audio.left+=(out.left-audio.left)*amount;audio.right+=(out.right-audio.right)*amount;}else effects_.idle();
    if(blend>0||(crossfade_&&oldBlend>0)){phase_+=(blend>0?values_[index(Param::test_frequency)]:oldValues_[index(Param::test_frequency)])/sampleRate_;if(phase_>=1)phase_-=1;}
    if(clickEnvelope_>1e-8){const double click=dsp::sine(clickPhase_)*clickEnvelope_*values_[index(Param::clock_clicklevel)]*values_[index(Param::master_volume)]*(countingIn()?1:values_[index(Param::clock_metronome)]);clickPhase_+=clickFrequency_/sampleRate_;if(clickPhase_>=1)clickPhase_-=1;clickEnvelope_*=1-1/(sampleRate_*.0025);audio.left+=click;audio.right+=click;}
    const double limiter=values_[index(Param::master_limiter)];
    const auto output=[&](double value){value*=power_;if(limiter>0){const double safe=std::clamp(value,-0.9660508789898133,0.9660508789898133);value+=limiter*(safe-value);}return std::isfinite(value)?static_cast<float>(value):0.f;};
    const float left=output(audio.left),right=audio.left==audio.right?left:output(audio.right);
    output_[0][i]=left;output_[1][i]=right;peak_=std::max(peak_,std::max(std::abs(left),std::abs(right)));
    sum+=static_cast<double>(left)*left;sum+=static_cast<double>(right)*right;
    transportClock_.tick();++clock_;if(!crossfade_&&pendingPatch_<basicPatches.size()){const auto next=pendingPatch_;pendingPatch_=~0u;applyPatch(next,true);}
  }
  rms_=frames?static_cast<float>(std::sqrt(sum/(frames*2))):0;return true;
}
bool Engine::transport(Transport command,unsigned offset)noexcept {if(static_cast<unsigned>(command)>static_cast<unsigned>(Transport::Tap))return false;const bool lead=targets_[index(Param::clock_send)]>.5&&targets_[index(Param::clock_source)]<.5&&command!=Transport::Tap;const Event event{clock_+offset+(lead?static_cast<std::uint64_t>(sampleRate_*.12):0),Kind::Transport,static_cast<unsigned>(command),0,0};return lead?enqueueClock(event):enqueue(event);}
bool Engine::loadSequence(unsigned fixture)noexcept {
  if(fixture>=seq::fixtures.size())return false;
  allNotesOff(false);const auto& f=seq::fixtures[fixture];if(!loadBasicPatch(f.patch)||!seq::loadFixture(sequencer_,fixture))return false;
  const auto set=[&](Param p,double value){setParameter(index(p),static_cast<float>(value));};
  set(Param::clock_tempo,f.tempo);set(Param::clock_swing,f.swing);set(Param::clock_numerator,f.numerator);set(Param::clock_denominator,f.denominator==8?2:1);set(Param::clock_source,0);set(Param::seq_enabled,1);set(Param::arp_enabled,f.arp?1:0);set(Param::arp_mode,2);set(Param::arp_octaves,2);set(Param::seq_transpose,0);stepEntry_=false;
  if(fixture==3){assignModulation(static_cast<unsigned>(mod::Source::SeqLane1),index(Param::filter_cutoff));assignModulation(static_cast<unsigned>(mod::Source::SeqLane2),index(Param::voice_pan));set(Param::voice_pan,-.25);}
  return true;
}
bool Engine::loadEffectFixture(unsigned fixture)noexcept {
  if(fixture>=fx::fixtures.size()||!loadSequence(fx::fixtures[fixture].sequence))return false;
  effects_.defaultOrder();
  const auto set=[&](Param p,double value){setParameter(index(p),static_cast<float>(value));};
  set(Param::fx_bypass,0);
  for(unsigned m=0;m<fx::moduleCount;m++)setParameter(fx::enabledParameters[m],fixture==9||m==(fixture<4?fixture:fixture<7?4:fixture-2)?1:0);
  set(Param::master_volume,.58);set(Param::fx_drive_amount,fixture==0?14:5);set(Param::fx_drive_mix,fixture==9?24:100);
  set(Param::fx_ensemble_mix,fixture==9?22:55);set(Param::fx_phaser_mix,fixture==9?20:55);
  set(Param::fx_delay_sync,1);set(Param::fx_delay_division,4);set(Param::fx_delay_feedback,48);set(Param::fx_delay_mix,fixture==9?22:40);
  set(Param::fx_reverb_mode,fixture==5?1:fixture==6||fixture==9?2:0);set(Param::fx_reverb_decay,fixture==6?3.6:2.5);set(Param::fx_reverb_mix,fixture==9?18:35);
  if(fixture==7){set(Param::fx_eq_low,4);set(Param::fx_eq_mid,-7);set(Param::fx_eq_midfreq,850);set(Param::fx_eq_high,3);set(Param::fx_eq_highpass,70);set(Param::fx_eq_lowpass,9000);}
  if(fixture==8||fixture==9){set(Param::fx_comp_threshold,-27);set(Param::fx_comp_ratio,4);set(Param::fx_comp_makeup,4);}
  if(fixture<4){const std::array<Param,4> mode{Param::fx_drive_mode,Param::fx_ensemble_mode,Param::fx_phaser_stages,Param::fx_delay_mode};auto& pattern=sequencer_.patterns[0];pattern.lockParameters[0]=index(mode[fixture]);for(unsigned step=0;step<seq::stepCount;step++){pattern.steps[step].locked[0]=true;pattern.steps[step].locks[0]=fixture==0?(step%16)/4:(step%16)*3/16;}}
  ++sequenceRevision_;++stateRevision_;return true;
}
bool Engine::selectPattern(unsigned pattern,unsigned boundary)noexcept {if(pattern>=seq::patternCount||boundary>3)return false;songPlayer_.stop();songMode_=false;if(pattern!=lockEditPattern_)lockEditSteps_=0;sequencer_.songTranspose(0);return sequencer_.select(pattern,boundary,transportClock_,transportClock_.bar(static_cast<unsigned>(targets_[index(Param::clock_numerator)]),2u<<static_cast<unsigned>(targets_[index(Param::clock_denominator)])));}
void Engine::midiOut(unsigned status,unsigned one,unsigned two,std::uint64_t frame)noexcept {
  if((targets_[index(Param::clock_send)]<.5||targets_[index(Param::clock_source)]>.5)&&status!=0&&!(status==0xfc&&forecasting_))return;
  if(midiOutputWrite_-midiOutputRead_==midiOutput_.size()){++eventErrors_;return;}
  midiOutput_[midiOutputWrite_++%midiOutput_.size()]={frame==~std::uint64_t{}?clock_:frame,status,one,two};
}
bool Engine::popMidiOut(MidiOut& event)noexcept {if(midiOutputRead_==midiOutputWrite_)return false;event=midiOutput_[midiOutputRead_++%midiOutput_.size()];return true;}
void Engine::runTransport(Transport command)noexcept {
  if(command==Transport::Tap){if(lastTap_!=~std::uint64_t{}&&clock_>lastTap_){const auto elapsed=clock_-lastTap_;if(elapsed<=sampleRate_*3){taps_[tapCount_++%taps_.size()]=elapsed;double sum=0;const unsigned count=std::min<unsigned>(tapCount_,taps_.size());for(unsigned i=0;i<count;i++)sum+=taps_[i];setParameter(index(Param::clock_tempo),static_cast<float>(std::round(sampleRate_*60*count/sum*10)*.1));}else tapCount_=0;}lastTap_=clock_;return;}
  ++sequenceRevision_;
  const auto release=[&]{sequencer_.release([&](seq::Event e){sequenceEvent(e);});arp_.release([&](seq::Event e){arpEvent(e);});for(unsigned i=0;i<activeLockCount_;i++)setEffectiveParameter(activeLocks_[i],static_cast<float>(baseTargets_[activeLocks_[i]]));activeLockCount_=0;};
  if(command==Transport::Stop){recorder_.finish(sequencer_,transportClock_.beat());if(recordTake_){endEdit();recordTake_=false;}songPlayer_.stop();sequencer_.songTranspose(0);transportClock_.stop();release();sequencer_.seek(transportClock_.beat(),false);looping_=false;if(!forecasting_){midiOut(0);midiOut(0xfc);}return;}
  if(command==Transport::Restart||command==Transport::Play){release();transportClock_.play(true);if(targets_[index(Param::clock_source)]<.5){transportClock_.tempo(targets_[index(Param::clock_tempo)]);transportTempo_=targets_[index(Param::clock_tempo)];}sequenceStartBeat_=command==Transport::Play&&targets_[index(Param::clock_countin)]>.5?transportClock_.bar(static_cast<unsigned>(targets_[index(Param::clock_numerator)]),2u<<static_cast<unsigned>(targets_[index(Param::clock_denominator)])):0;sequencer_.reset(sequenceStartBeat_);if(songMode_)songPlayer_.start(song_,sequencer_,sequenceStartBeat_,[&](seq::Event e){sequenceEvent(e);});if(recorder_.armed&&!recordTake_){beginEdit();recordTake_=true;}arp_.reset(sequenceStartBeat_);nextClick_=0;nextClockPulse_=0;if(!forecasting_)midiOut(0xfa);}
  else {transportClock_.play();if(songMode_)songPlayer_.resume(song_,sequencer_,transportClock_,[&](seq::Event e){sequenceEvent(e);});if(recorder_.armed&&!recordTake_){beginEdit();recordTake_=true;}arp_.reset(std::max(sequenceStartBeat_,transportClock_.beat()));if(!forecasting_)midiOut(0xfb);}
}
void Engine::performNote(unsigned note,unsigned v,unsigned channel,unsigned releaseVelocity)noexcept {
  if(!countingIn())recorder_.note(sequencer_,transportClock_,note,v,channel);
  if(stepEntry_){if(v){sequencer_.edit(sequencer_.selected(),entryStep_,static_cast<unsigned>(seq::StepField::note),note);sequencer_.edit(sequencer_.selected(),entryStep_,static_cast<unsigned>(seq::StepField::velocity),v);sequencer_.edit(sequencer_.selected(),entryStep_,static_cast<unsigned>(seq::StepField::on),1);}return;}
  if(targets_[index(Param::seq_enabled)]>.5&&targets_[index(Param::seq_transpose)]>.5){transposeHeld_[channel][note]=v>0;if(v)sequencer_.transpose(static_cast<int>(note)-48);else if(targets_[index(Param::seq_latch)]<.5){int last=48;for(const auto& row:transposeHeld_)for(unsigned n=0;n<128;n++)if(row[n])last=static_cast<int>(n);sequencer_.transpose(last-48);}return;}
  arp_.note(note,v,channel,soundTarget(index(Param::arp_latch))>.5);
  if(soundTarget(index(Param::arp_enabled))>.5){if(v&&!transportClock_.running())transport(Transport::Continue);return;}
  const auto play=[&](unsigned n){if(v)bank_.noteOn(n,velocity(v),channel,soundValues());else{if(expressionDirty_)updateExpressions();bank_.latchExpression(channel,n,expressions_[channel]);bank_.noteOff(n,channel,soundValues(),releaseVelocity);}};
  if(soundTarget(index(Param::arp_chordmemory))>.5&&arp_.chordCount()){for(unsigned i=0;i<arp_.chordCount();i++){const auto n=static_cast<int>(note)+arp_.chord(i);if(n>=0&&n<128)play(static_cast<unsigned>(n));}}else play(note);
}
void Engine::arpEvent(seq::Event event)noexcept {if(event.kind==seq::Kind::On)bank_.noteOn(event.a,event.b,19,soundValues(),event.slide?targets_[index(Param::seq_slidetime)]*.001:0,event.accent?targets_[index(Param::seq_accent)]:0);else if(event.kind==seq::Kind::Off)bank_.noteOff(event.a,19,soundValues());}
void Engine::sequenceEvent(seq::Event event)noexcept {
  switch(event.kind){
    case seq::Kind::On:if(arpEnabled_)arp_.note(event.a,static_cast<unsigned>(std::clamp(event.b+(event.accent?targets_[index(Param::seq_accent)]*32:0),1.,127.)),18,false,event.accent,event.slide);else bank_.noteOn(event.a,static_cast<unsigned>(std::clamp(event.b+(event.accent?targets_[index(Param::seq_accent)]*32:0),1.,127.)),18,soundValues(),event.slide?targets_[index(Param::seq_slidetime)]*.001:0,event.accent?targets_[index(Param::seq_accent)]:0,event.legato);break;
    case seq::Kind::Off:if(arpEnabled_)arp_.note(event.a,0,18,false);else bank_.noteOff(event.a,18,soundValues());break;
    case seq::Kind::Step:recorder_.step(sequencer_,event.a,transportClock_.beat());for(unsigned i=0;i<activeLockCount_;i++)setEffectiveParameter(activeLocks_[i],static_cast<float>(baseTargets_[activeLocks_[i]]));activeLockCount_=0;break;
    case seq::Kind::Lock:if(activeLockCount_<seq::lockCount){activeLocks_[activeLockCount_]=event.a;activeLockValues_[activeLockCount_++]=event.value;setEffectiveParameter(event.a,static_cast<float>(event.value));}break;
    case seq::Kind::Lane:laneValues_[event.a]=event.value;bank_.setSequenceLane(event.a,event.value);break;
    case seq::Kind::Pattern:if(event.a!=lockEditPattern_)lockEditSteps_=0;oldBank_=bank_;oldValues_=soundValues();oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;bank_.channelPanic(18);crossfade_=crossfadeLength_;break;
  }
}
void Engine::timing()noexcept {
  bank_.setSequenceGain(sequencer_.patterns[sequencer_.selected()].get(seq::PatternField::gain));
  const unsigned route=(targets_[index(Param::seq_enabled)]>.5&&targets_[index(Param::seq_transpose)]>.5?1u:0u)|(soundTarget(index(Param::arp_enabled))>.5?2u:0u)|(soundTarget(index(Param::arp_chordmemory))>.5?4u:0u)|(stepEntry_?8u:0u);
  if(route!=lastInputRoute_){for(unsigned channel=0;channel<18;channel++){bank_.channelOff(channel,soundValues());oldBank_.channelOff(channel,oldValues_);if(stepEntry_)arp_.clearChannel(channel);}if(stepEntry_&&!arp_.hasNotes())arp_.release([&](seq::Event event){arpEvent(event);});transposeHeld_={};sequencer_.transpose(0);lastInputRoute_=route;}

  const bool sequence=targets_[index(Param::seq_enabled)]>.5,arp=soundTarget(index(Param::arp_enabled))>.5,send=targets_[index(Param::clock_send)]>.5;
  if(sequence!=sequenceEnabled_){
    sequencer_.release([&](seq::Event e){sequenceEvent(e);});
    const double start=std::max(sequenceStartBeat_,transportClock_.beat());
    sequencer_.reset(start);
    sequenceEnabled_=sequence;
    // Enabling a stopped song must leave its entries editable. Play and
    // Restart already enter the first entry when the transport starts.
    if(sequence&&songMode_&&transportClock_.running())
      songPlayer_.start(song_,sequencer_,start,[&](seq::Event e){sequenceEvent(e);});
  }
  if(arp!=arpEnabled_){arp_.clearChannel(18);arp_.release([&](seq::Event e){arpEvent(e);});bank_.channelOff(18,soundValues());bank_.channelOff(19,soundValues());arp_.reset(std::max(sequenceStartBeat_,transportClock_.beat()));arpEnabled_=arp;
    const auto& current=sequencer_.patterns[sequencer_.selected()].steps[sequencer_.step()];
    if(sequence)for(unsigned n=0;n<128;n++)if(sequencer_.active(n))sequenceEvent({seq::Kind::On,n,static_cast<unsigned>(current.get(seq::StepField::velocity)),0,false,current.get(seq::StepField::accent)>.5});
    if(arp&&arp_.hasNotes()&&!transportClock_.running())transport(Transport::Continue);
  }
  const double tempo=targets_[index(Param::clock_tempo)];if(targets_[index(Param::clock_source)]<.5&&tempo!=transportTempo_){transportClock_.tempo(tempo);transportTempo_=tempo;if(!forecasting_)forecastClock_.tempo(tempo);}
  if(send!=clockSend_){if(!send)midiOut(0);clockSend_=send;nextClockPulse_=static_cast<std::uint64_t>(std::ceil(transportClock_.beat()*24));}
  forecastMidi();
  if(!transportClock_.running())return;
  if(targets_[index(Param::clock_source)]>.5&&transportClock_.lastPulse()!=~std::uint64_t{}&&clock_-transportClock_.lastPulse()>sampleRate_*2){runTransport(Transport::Stop);return;}
  if(songPlayer_.tick(song_,sequencer_,transportClock_,[&](seq::Event e){sequenceEvent(e);})){runTransport(Transport::Stop);return;}
  if(sequence)sequencer_.tick(transportClock_,targets_[index(Param::clock_swing)],targets_[index(Param::clock_swingdivision)]>.5,[&](seq::Event e){sequenceEvent(e);},transportClock_.bar(static_cast<unsigned>(targets_[index(Param::clock_numerator)]),2u<<static_cast<unsigned>(targets_[index(Param::clock_denominator)])));
  if(arp)arp_.tick(transportClock_,morph_.active?morphArpValues_:targets_,[&](seq::Event e){arpEvent(e);});
  const double meterUnit=4.0/(2u<<static_cast<unsigned>(targets_[index(Param::clock_denominator)]));
  if(transportClock_.reached(nextClick_)){const double bar=transportClock_.bar(static_cast<unsigned>(targets_[index(Param::clock_numerator)]),2u<<static_cast<unsigned>(targets_[index(Param::clock_denominator)]));clickFrequency_=std::fmod(nextClick_+1e-8,bar)<1e-6?1500:1000;clickPhase_=0;clickEnvelope_=targets_[index(Param::clock_metronome)]>.5||countingIn()?1:0;nextClick_+=meterUnit;}

  if(sequencer_.errors()){++eventErrors_;runTransport(Transport::Stop);}
}

bool Engine::sequenceCommand(unsigned op,unsigned a,unsigned b,unsigned c,double d,double e,double f)noexcept {
  if(!std::isfinite(d)||!std::isfinite(e)||!std::isfinite(f)||(op==4&&(d<0||d>127))||(op==8&&(d<0||d>=parameters.size())))return false;
  const bool edit=(op>=2&&op<=6)||op==8||op==9||op==10||op==11||op==12||(op>=15&&op<=20)||op==26||op==29;
  if(edit)beginEdit();
  bool ok=false;
  switch(op){
    case 0:ok=transport(static_cast<Transport>(a));break;
    case 1:ok=selectPattern(a,b);break;
    case 2:ok=sequencer_.settings(a,b,d);break;
    case 3:ok=sequencer_.edit(a,b,c,d);break;
    case 4:ok=sequencer_.notes(a,b,c,static_cast<unsigned>(d));break;
    case 5:ok=sequencer_.noteCount(a,b,c);break;
    case 6:ok=captureChord();break;
    case 7:ok=setStepEntry(a,b!=0);break;
    case 8:ok=sequencer_.lock(a,b,c,static_cast<unsigned>(d),e,f>.5);break;
    case 9:ok=sequencer_.lane(a,b,c,d);break;
    case 10:if(a<seq::patternCount&&b<seq::patternCount){sequencer_.patterns[b]=sequencer_.patterns[a];ok=true;}break;
    case 11:if(a<seq::patternCount){auto& p=sequencer_.patterns[a];for(auto& step:p.steps)step=seq::Step{};ok=true;}break;
    case 12:ok=loadSequence(a);break;
    case 13:sequencer_.fill(a!=0);ok=true;break;
    case 14:if(d>=seq::recordQuantizeMinimum&&d<=seq::recordQuantizeMaximum){recorder_.quantize=d;recorder_.armed=a!=0;if(recorder_.armed){stepEntry_=false;setParameter(index(Param::seq_enabled),1);}if(recorder_.armed&&transportClock_.running()&&!recordTake_){beginEdit();recordTake_=true;}if(!recorder_.armed){recorder_.finish(sequencer_,transportClock_.beat());if(recordTake_){endEdit();recordTake_=false;}}ok=true;}break;
    case 15:if(a<seq::patternCount)ok=editor_.copy(sequencer_.patterns[a],b,c);break;
    case 16:if(a<seq::patternCount)ok=editor_.paste(sequencer_.patterns[a],b);break;
    case 17:if(a<seq::patternCount&&d>=1&&d<=seq::stepCount)ok=editor_.transform(sequencer_.patterns[a],b,c,static_cast<unsigned>(d),e,static_cast<unsigned>(f));break;
    case 18:if(!songPlayer_.running()&&d>=seq::songTransposeMinimum&&d<=seq::songTransposeMaximum)ok=song_.set(a,b,c,static_cast<int>(d));break;
    case 19:if(!songPlayer_.running())ok=song_.remove(a);break;
    case 20:song_.loop=a!=0;ok=true;break;
    case 21:if(!a||song_.count){songMode_=a!=0;songPlayer_.stop();sequencer_.songTranspose(0);sequencer_.limitVisits(0);if(a)setParameter(index(Param::seq_enabled),1);ok=true;}break;
    case 22:ok=undo();break;
    case 23:ok=redo();break;
    case 24:beginEdit();ok=true;break;
    case 25:endEdit();ok=true;break;
    case 26:if(a<seq::patternCount&&b<seq::stepCount&&c<128){auto& p=sequencer_.patterns[a];auto& st=p.steps[b];unsigned found=st.noteCount;for(unsigned n=0;n<st.noteCount;n++)if(st.notes[n]==c)found=n;
      if(d>.5){const unsigned slot=p.get(seq::PatternField::poly)>.5&&st.get(seq::StepField::on)>.5?found:0;if(slot<seq::polyphony){ok=sequencer_.notes(a,b,slot,c);if(ok)sequencer_.edit(a,b,static_cast<unsigned>(seq::StepField::on),1);}}
      else if(found<st.noteCount){if(st.noteCount==1)ok=sequencer_.edit(a,b,static_cast<unsigned>(seq::StepField::on),0);else{for(unsigned n=found+1;n<st.noteCount;n++)st.notes[n-1]=st.notes[n];--st.noteCount;st.values[static_cast<unsigned>(seq::StepField::note)]=st.notes[0];ok=true;}}
    }break;
    case 27:if(a<seq::patternCount&&b<seq::stepCount){if(lockEditPattern_!=a)lockEditSteps_=0;lockEditPattern_=a;if(c)lockEditSteps_|=std::uint64_t{1}<<b;else lockEditSteps_&=~(std::uint64_t{1}<<b);ok=true;}break;
    case 28:lockEditSteps_=0;ok=true;break;
    case 29:ok=loadSongFixture();break;
    default:break;
  }
  if(edit)endEdit();
  if(ok)++sequenceRevision_;
  return ok;
}

bool Engine::enqueueClock(Event event)noexcept {
  if(forecastEventCount_==forecastEvents_.size()){++eventErrors_;return false;}if(!enqueue(event))return false;
  unsigned at=forecastEventCount_;while(at&&forecastEvents_[at-1].frame>event.frame){forecastEvents_[at]=forecastEvents_[at-1];--at;}forecastEvents_[at]=event;++forecastEventCount_;return true;
}
void Engine::forecastMidi()noexcept {
  const bool enabled=targets_[index(Param::clock_send)]>.5&&targets_[index(Param::clock_source)]<.5;
  if(!enabled){if(forecasting_){midiOut(0);midiOut(0xfc);}forecasting_=false;return;}
  if(!forecasting_){forecastEventCount_=0;for(unsigned i=0;i<eventCount_;i++)if(events_[i].kind==Kind::Tempo||events_[i].kind==Kind::Transport)forecastEvents_[forecastEventCount_++]=events_[i];forecastClock_=transportClock_;forecastFrame_=clock_;forecastPulse_=static_cast<std::uint64_t>(std::ceil(forecastClock_.beat()*24-1e-9));forecasting_=true;}
  const auto limit=clock_+static_cast<std::uint64_t>(sampleRate_*.1);
  while(forecastFrame_<=limit){
    while(forecastEventCount_&&forecastEvents_[0].frame<=forecastFrame_){
      const auto event=forecastEvents_[0];for(unsigned i=1;i<forecastEventCount_;i++)forecastEvents_[i-1]=forecastEvents_[i];--forecastEventCount_;
      if(event.kind==Kind::Tempo)forecastClock_.tempo(event.one*.1);
      else if(event.kind==Kind::Transport){const auto command=static_cast<Transport>(event.status);
        if(command==Transport::Play||command==Transport::Restart){forecastClock_.play(true);forecastPulse_=0;midiOut(0xfa,0,0,forecastFrame_);lastScheduledStart_=forecastFrame_;}
        else if(command==Transport::Stop){forecastClock_.stop();midiOut(0xfc,0,0,forecastFrame_);}
        else if(command==Transport::Continue){forecastClock_.play();midiOut(0xfb,0,0,forecastFrame_);lastScheduledStart_=forecastFrame_;}
      }
    }
    if(forecastClock_.running()&&forecastClock_.reached(forecastPulse_/24.0)){midiOut(0xf8,0,0,forecastFrame_);++forecastPulse_;}
    forecastClock_.tick();++forecastFrame_;
  }
}

void Engine::captureSession(Session& s)const noexcept {
  s.tuning=tuning_;s.mappings=learn_.mappings;s.mappingScope=mappingScope_;s.songMode=songMode_;
  s.morph=morph_.active?morph_:selection::Morph{};
  s.values=baseTargets_;s.plan=pendingPlan_;s.patterns=sequencer_.patterns;s.song=song_;s.effects=effects_.order();s.pattern=sequencer_.selected();s.patch=patch_;s.seed=seed_;s.chordCount=arp_.chordCount();for(unsigned i=0;i<seq::chordNotes;i++)s.chord[i]=arp_.chord(i);
  s.values[index(Param::clock_tempo)]=static_cast<float>(target(index(Param::clock_tempo)));
  if(pendingPatch_<basicPatches.size()){s.patch=pendingPatch_;for(unsigned i=0;i<parameters.size();i++)if(i!=index(Param::quality_mode)&&!parameters[i].id.starts_with("clock.")&&!parameters[i].id.starts_with("seq."))s.values[i]=queuedOverrides_[i]?queuedValues_[i]:basicValue(pendingPatch_,i);}
}
bool Engine::loadSongFixture()noexcept {
  recorder_.armed=false;runTransport(Transport::Stop);songMode_=false;song_={};lockEditSteps_=0;
  if(!loadSequence(1))return false;
  for(unsigned p=2;p<4;p++){sequencer_.patterns[p]=sequencer_.patterns[0];for(unsigned s=0;s<16;s++){auto& step=sequencer_.patterns[p].steps[s];if(p==2){step.set(static_cast<unsigned>(seq::StepField::on),s%4==0?1:0);step.set(static_cast<unsigned>(seq::StepField::gate),90);}else{step.set(static_cast<unsigned>(seq::StepField::ratchet),s%4==3?4:1);step.set(static_cast<unsigned>(seq::StepField::accent),s%4==0?1:0);}}}
  for(unsigned p=0;p<4;p++)song_.set(p,p,p%2?2:1,p==2?-12:0);
  setParameter(index(Param::fx_delay_enabled),1);setParameter(index(Param::fx_delay_mix),.16f);setParameter(index(Param::fx_reverb_enabled),1);setParameter(index(Param::fx_reverb_mix),.12f);songMode_=true;++sequenceRevision_;return true;
}
bool Engine::restoreSession(const Session& s)noexcept {
  changeTuning(s.tuning);learn_.restore(s.mappings);mappingScope_=s.mappingScope;songMode_=s.songMode;
  morph_=s.morph;morphAmount_=-1;morphEpoch_=0;morphSide_=false;if(morph_.active)morphPlan_=selection::morphPlan(morph_);
  restoring_=true;patch_=s.patch;activeLockCount_=0;pendingPatch_=~0u;queuedOverrides_.fill(false);
  const auto clockSource=index(Param::clock_source);if(baseTargets_[clockSource]!=s.values[clockSource])setParameter(clockSource,static_cast<float>(s.values[clockSource]));
  for(unsigned i=0;i<parameters.size();i++)if(baseTargets_[i]!=s.values[i]||(i==index(Param::clock_tempo)&&static_cast<float>(target(i))!=static_cast<float>(s.values[i]))){setParameter(i,static_cast<float>(s.values[i]));if(i!=index(Param::clock_tempo)&&baseTargets_[i]!=s.values[i]){baseTargets_[i]=s.values[i];setEffectiveParameter(i,s.values[i]);}}
  pendingPlan_=s.plan;planDirty_=true;const bool patternChanged=sequencer_.patterns!=s.patterns||sequencer_.selected()!=s.pattern;sequencer_.patterns=s.patterns;song_=s.song;
  if(patternChanged)sequencer_.changeAt(s.pattern,transportClock_.beat(),[&](seq::Event e){sequenceEvent(e);});
  for(unsigned i=0;i<fx::movableCount;i++)for(unsigned j=i;j<fx::movableCount;j++)if(effects_.order()[j]==s.effects[i]){if(j!=i)effects_.move(j,i);break;}
  arp_.restoreChord(s.chord,s.chordCount);setSeed(s.seed);priorityDirty_=true;++sequenceRevision_;++stateRevision_;restoring_=false;return true;
}
void Engine::changeTuning(const tuning::State& state)noexcept {
  if(state==tuning_)return;
  if(!crossfade_){oldBank_=bank_;oldValues_=morph_.active?morphValues_:values_;oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;crossfade_=crossfadeLength_;}
  tuning_=state;bank_.setTuning(tuning_.table);++stateRevision_;
}
bool Engine::applyTuning(const tuning::State& state,bool reset,bool live)noexcept {
  if(recorder_.armed||!state.valid()||pendingPatch_!=~0u||crossfade_)return false;
  if(!live){beginEdit();}
  changeTuning(state);
  if(reset){const bool wasRestoring=restoring_;restoring_=true;for(auto p:{Param::master_reference,Param::master_tune})setParameter(index(p),definition(p).initial);restoring_=wasRestoring;}
  if(!live){++stateRevision_;endEdit();}return true;
}
bool Engine::undo()noexcept {const auto* state=history_.undo(soundStamp_);return state&&restoreSession(*state);}
bool Engine::redo()noexcept {const auto* state=history_.redo(soundStamp_);return state&&restoreSession(*state);}
bool Engine::applyPrepared(const Session& s,bool project,bool withPattern,unsigned stamp)noexcept {
  if(recorder_.armed)return false;
  beginEdit();captureSession(prepared_);
  if(project)prepared_=s;else if(!patch::mergeSound(prepared_,s,withPattern)){endEdit();return false;}
  soundStamp_=stamp;
  oldBank_=bank_;oldValues_=morph_.active?morphValues_:values_;oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;crossfade_=crossfadeLength_;
  restoreSession(prepared_);if(morph_.active)selection::morphValues(morph_,mod::normalized(index(Param::selection_evolve),values_[index(Param::selection_evolve)]),values_,morphValues_);bank_.remap(oldBank_,Topology::from(morph_.active?morphValues_:targets_),soundValues());bank_.setTuning(tuning_.table);bank_.setPlan(morph_.active?morphPlan_:pendingPlan_);topologyDirty_=planDirty_=false;endEdit();return true;
}
bool Engine::enableEvolve(const Session& a,const Session& b,bool enabled,unsigned stamp)noexcept {
  if(recorder_.armed)return false;
  if(morph_.active){updateMorph();}
  oldBank_=bank_;oldValues_=morph_.active?morphValues_:values_;oldValueEpoch_=morph_.active?morphOutputEpoch_:valueEpoch_;oldExpressions_=expressions_;
  beginEdit();captureSession(prepared_);prepared_.morph.active=enabled;soundStamp_=stamp;
  if(enabled){prepared_.morph.a=selection::snapshotSound(a);prepared_.morph.b=selection::snapshotSound(b);prepared_.values[index(Param::selection_evolve)]=0;}
  restoreSession(prepared_);if(enabled)selection::morphValues(morph_,0,values_,morphValues_);const auto& live=enabled?morphValues_:values_;bank_.remap(oldBank_,Topology::from(live),live);bank_.setTuning(tuning_.table);bank_.setPlan(enabled?morphPlan_:pendingPlan_);planDirty_=topologyDirty_=false;crossfade_=crossfadeLength_;endEdit();return true;
}
void Engine::updateMorph()noexcept {
  if(!morph_.active)return;
  const double t=mod::normalized(index(Param::selection_evolve),bank_.modulationValue(index(Param::selection_evolve),values_));
  const bool switchSide=!crossfade_&&morphSide_!=(t>=.5);
  if(morphEpoch_!=valueEpoch_||morphAmount_!=t||switchSide){
    if(switchSide&&morphAmount_>=0){oldBank_=bank_;oldValues_=morphValues_;oldValueEpoch_=morphOutputEpoch_;oldExpressions_=expressions_;}
    if(switchSide)morphSide_=t>=.5;
    selection::morphValues(morph_,t,values_,morphValues_);for(unsigned i=0;i<parameters.size();i++){if(morphControl(i))morphValues_[i]=values_[i];else if(selection::morphParameter(i)&&parameters[i].quantum>0)morphValues_[i]=morphSide_?morph_.b.values[i]:morph_.a.values[i];}morphEpoch_=valueEpoch_;
    morphArpValues_=morphValues_;for(auto p:{Param::clock_swing,Param::clock_swingdivision,Param::clock_numerator,Param::clock_denominator})morphArpValues_[index(p)]=targets_[index(p)];
    if(switchSide&&morphAmount_>=0){bank_.remap(oldBank_,Topology::from(morphValues_),morphValues_);bank_.setTuning(tuning_.table);bank_.priorityChanged(morphValues_,morphValues_);lastPriority_=static_cast<unsigned>(morphValues_[index(Param::voice_priority)]);crossfade_=crossfadeLength_;topologyDirty_=planDirty_=false;}
    if(morphAmount_<0||switchSide){topologyDirty_=true;const auto& order=morphSide_?morph_.b.effects:morph_.a.effects;for(unsigned i=0;i<fx::movableCount;i++)for(unsigned j=i;j<fx::movableCount;j++)if(effects_.order()[j]==order[i]){if(i!=j)effects_.move(j,i);break;}}
    morphAmount_=t;++morphOutputEpoch_;
  }bank_.setMorphAmount(t);
}
void Engine::bakeMorph()noexcept {
  updateMorph();captureSession(prepared_);prepared_.values=morphValues_;prepared_.morph.active=false;prepared_.plan=morphAmount_<.5?morph_.a.plan:morph_.b.plan;prepared_.effects=morphAmount_<.5?morph_.a.effects:morph_.b.effects;restoreSession(prepared_);
}
bool Engine::setSoundScope(unsigned scope)noexcept {if(!scope)return false;auto mappings=learn_.mappings;for(auto& m:mappings)if(m.scope==mappingScope_)m.scope=scope;learn_.restore(mappings);mappingScope_=scope;++stateRevision_;return true;}
bool Engine::morphControl(unsigned p)const noexcept {
  if(p>=index(Param::matrix1_amount)&&p<index(Param::matrix1_amount)+mod::slots)return pendingPlan_.routes[p-index(Param::matrix1_amount)].destination==index(Param::selection_evolve);
  if(p>=index(Param::macro1_value)&&p<index(Param::macro1_value)+mod::macroCount){
    for(const auto& target:pendingPlan_.macros[p-index(Param::macro1_value)]){
      if(target.destination==index(Param::selection_evolve))return true;
    }
  }
  return false;
}
void Engine::syncMorphRoute(unsigned slot)noexcept {morph_.a.plan.routes[slot]=morph_.b.plan.routes[slot]=pendingPlan_.routes[slot];morph_.a.plan.compile();morph_.b.plan.compile();morphPlan_=selection::morphPlan(morph_);morphAmount_=-1;morphEpoch_=0;}
void Engine::syncMorphMacro(unsigned macro,unsigned slot)noexcept {morph_.a.plan.macros[macro][slot]=morph_.b.plan.macros[macro][slot]=pendingPlan_.macros[macro][slot];morph_.a.plan.compile();morph_.b.plan.compile();morphPlan_=selection::morphPlan(morph_);morphAmount_=-1;morphEpoch_=0;}

}

#include "Engine.h"
#include "patch/BasicPatches.h"
#include <algorithm>
#include <cmath>
namespace natura {
namespace {constexpr unsigned internal=16;}
bool Engine::prepare(double rate,unsigned factor) noexcept {
  if(!std::isfinite(rate)||rate<44100||rate>192000||(factor!=2&&factor!=4&&factor!=8))return false;
  sampleRate_=rate;clock_=0;valueEpoch_=oldValueEpoch_=1;eventCount_=eventErrors_=changingCount_=0;patch_=lastPriority_=0;pendingPatch_=~0u;
  crossfade_=0;phase_=power_=powerStep_=powerTarget_=0;powerFrames_=0;crossfadeLength_=static_cast<unsigned>(rate*0.01);peak_=rms_=0;
  for(unsigned i=0;i<parameters.size();i++){values_[i]=targets_[i]=parameters[i].initial;remaining_[i]=0;steps_[i]=0;}
  values_[index(Param::quality_mode)]=targets_[index(Param::quality_mode)]=factor==2?0:factor==8?2:1;
  oldValues_=values_;channels_.fill({});expressions_.fill({});oldExpressions_=expressions_;keys_.fill(-1);
  lowerMembers_=upperMembers_=0;keyboardOctave_=3;keyboardVelocity_=100;expressionDirty_=topologyDirty_=zoneDirty_=priorityDirty_=true;hostFrameSet_=looping_=false;hostFrame_=0;
  bank_.prepare(rate,factor);oldBank_.prepare(rate,factor);pendingPlan_=mod::Plan{};planDirty_=false;stateRevision_=0;learn_=mod::MidiLearn{};queuedOverrides_.fill(false);
  for(auto& c:output_)c.fill(0);
  for(auto& c:input_)c.fill(0);
  return true;
}
bool Engine::setParameter(unsigned i,float value) noexcept {
  if(i>=parameters.size()||!std::isfinite(value))return false;
  if(pendingPatch_!=~0u){queuedValues_[i]=std::clamp(static_cast<double>(value),static_cast<double>(parameters[i].minimum),static_cast<double>(parameters[i].maximum));queuedOverrides_[i]=true;return true;}
  if(i==index(Param::voice_mode)||i==index(Param::voice_polyphony)||i==index(Param::unison_enabled)||i==index(Param::unison_count)||i==index(Param::quality_mode))topologyDirty_=true;
  if(i==index(Param::midi_mpe)||i==index(Param::midi_members)||i==index(Param::midi_uppermembers)){zoneDirty_=true;if(i!=index(Param::midi_mpe))zoneLastUpper_=i==index(Param::midi_uppermembers);}
  if(i==index(Param::voice_priority))priorityDirty_=true;
  const auto& p=parameters[i];targets_[i]=std::clamp(value,p.minimum,p.maximum);expressionDirty_=true;
  if(!clock_&&!powerFrames_&&power_==0){values_[i]=targets_[i];++valueEpoch_;return true;}
  if(!remaining_[i])changing_[changingCount_++]=i;
  remaining_[i]=std::max(1u,static_cast<unsigned>(sampleRate_*p.smoothingMs*0.001));steps_[i]=(targets_[i]-values_[i])/remaining_[i];return true;
}
void Engine::tickParameters() noexcept {
  if(changingCount_)++valueEpoch_;
  for(unsigned j=0;j<changingCount_;){const unsigned i=changing_[j];values_[i]+=steps_[i];if(i>=index(Param::midi_mpe))expressionDirty_=true;
    if(!--remaining_[i]){values_[i]=targets_[i];changing_[j]=changing_[--changingCount_];}else ++j;}
}
void Engine::setPower(bool enabled) noexcept {powerTarget_=enabled?1:0;powerFrames_=crossfadeLength_;powerStep_=(powerTarget_-power_)/powerFrames_;if(!enabled)allNotesOff();}
void Engine::setSeed(std::uint32_t seed) noexcept {bank_.setSeed(seed);oldBank_.setSeed(seed);}
bool Engine::enqueue(Event event) noexcept {
  if(eventCount_==events_.size()){++eventErrors_;return false;}unsigned at=eventCount_;
  while(at&&events_[at-1].frame>event.frame){events_[at]=events_[at-1];--at;}events_[at]=event;++eventCount_;return true;
}
bool Engine::noteOn(unsigned note,unsigned v,unsigned offset,unsigned channel) noexcept {if(note>=128||v>127||channel>=VoiceBank::channels){++eventErrors_;return false;}return enqueue({clock_+offset,Kind::Note,channel,note,v});}
bool Engine::noteOff(unsigned note,unsigned offset,unsigned channel) noexcept {return noteOn(note,0,offset,channel);}
bool Engine::midi(unsigned status,unsigned a,unsigned b,unsigned offset) noexcept {
  if(status<0x80||status>0xef||a>127||b>127){if(status>=0xf8&&status<=0xff)return true;++eventErrors_;return false;}
  return enqueue({clock_+offset,Kind::Midi,status,a,b});
}
bool Engine::midiTimestamp(unsigned status,unsigned a,unsigned b,double stamp,double perf,double context) noexcept {
  if(!std::isfinite(stamp)||!std::isfinite(perf)||!std::isfinite(context)){++eventErrors_;return false;}
  const double at=(context+(stamp-perf)*0.001)*sampleRate_-hostFrame_;
  const auto offset=static_cast<unsigned>(std::clamp(std::round(at-static_cast<double>(clock_)),0.0,sampleRate_*2));
  return midi(status,a,b,offset);
}
bool Engine::keyboard(unsigned key,bool down) noexcept {
  if(key>=keyboardCodes.size())return false;
  if(key>=keys_.size()){
    if(down){if(key==13)keyboardOctave_=std::max(0,keyboardOctave_-1);if(key==14)keyboardOctave_=std::min(8,keyboardOctave_+1);if(key==15)keyboardVelocity_=std::max(16u,keyboardVelocity_-std::min(16u,keyboardVelocity_));if(key==16)keyboardVelocity_=std::min(127u,keyboardVelocity_+16);}
    return true;
  }
  if(down&&keys_[key]<0){const auto note=static_cast<unsigned>((keyboardOctave_+1)*12)+key;keys_[key]=static_cast<int>(note);return noteOn(note,keyboardVelocity_);}
  if(!down&&keys_[key]>=0){const auto note=static_cast<unsigned>(keys_[key]);keys_[key]=-1;return noteOff(note);}
  return true;
}
void Engine::allNotesOff() noexcept {eventCount_=0;looping_=false;keys_.fill(-1);bank_.allNotesOff();oldBank_.allNotesOff();for(auto& c:channels_)c.pedal=false;}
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
  if(targets_[index(Param::midi_mpe)]>0.5){targets_[index(Param::midi_members)]=low;targets_[index(Param::midi_uppermembers)]=high;}
  if(low==lowerMembers_&&high==upperMembers_)return;
  bank_.allNotesOff();oldBank_.allNotesOff();channels_.fill({});lowerMembers_=low;upperMembers_=high;expressionDirty_=true;
}
void Engine::controller(unsigned c,unsigned cc,unsigned v) noexcept {
  auto& ch=channels_[c];const int zone=manager(c);
  const unsigned revision=learn_.revision();if(!learn_.captured(c,cc)){++eventErrors_;return;}if(revision!=learn_.revision())++stateRevision_;
  if(learn_.apply(c,cc,v,patch_+1,[&](unsigned p,double value){setParameter(p,static_cast<float>(value));}))return;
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
  if(cc==64){ch.pedal=v>=64;bank_.pedal(c,ch.pedal,values_);if((c==0&&lowerMembers_)||(c==15&&upperMembers_))for(unsigned member=0;member<16;member++)if(manager(member)==static_cast<int>(c))bank_.pedal(member,ch.pedal||channels_[member].pedal,values_);if(c==0)bank_.pedal(internal,ch.pedal,values_);}
  if(cc==120||cc==123||cc==121){
    for(unsigned target=0;target<VoiceBank::channels;target++)if(target==c||(target<16&&manager(target)==static_cast<int>(c))||(target>=16&&c==0)){
      if(cc==120){bank_.channelPanic(target);oldBank_.channelPanic(target);}
      if(cc==123)bank_.channelOff(target,values_);
      if(cc==121){if(target<16)channels_[target]={};bank_.pedal(target,false,values_);}
    }
  }
  Param mapped=Param::test_frequency;bool map=true;
  if(cc==71)mapped=Param::filter_emphasis;else if(cc==74&&zone<0&&!((c==0&&lowerMembers_)||(c==15&&upperMembers_)))mapped=Param::filter_cutoff;else if(cc==73)mapped=Param::ampenv_attack;else if(cc==72)mapped=Param::ampenv_release;else if(cc==5)mapped=Param::voice_glide;else map=false;
  if(map){const auto& p=definition(mapped);const double u=v/127.0;const double value=p.logarithmic?p.minimum*std::pow(p.maximum/p.minimum,u):p.minimum+(p.maximum-p.minimum)*std::pow(u,1/p.skew);setParameter(index(mapped),static_cast<float>(value));}
  expressionDirty_=true;
}
void Engine::dispatch(const Event& e) noexcept {
  if(e.kind==Kind::Note){if(e.two)bank_.noteOn(e.one,velocity(e.two),e.status,values_);else {if(expressionDirty_)updateExpressions();bank_.latchExpression(e.status,e.one,expressions_[e.status]);bank_.noteOff(e.one,e.status,values_);}return;}
  const unsigned c=e.status&15,type=e.status&0xf0;auto& ch=channels_[c];
  if(type==0x90&&e.two){bank_.noteOn(e.one,velocity(e.two),c,values_);return;}
  if(type==0x80||type==0x90){if(expressionDirty_)updateExpressions();bank_.latchExpression(c,e.one,expressions_[c]);bank_.noteOff(e.one,c,values_,type==0x80?e.two:0);return;}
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
  expressions_[16]=expressions_[17]=expressions_[0];expressionDirty_=false;
}
void Engine::transition(const Topology& topology) noexcept {oldBank_=bank_;oldValues_=values_;oldValueEpoch_=valueEpoch_;oldExpressions_=expressions_;bank_.remap(oldBank_,topology,values_);crossfade_=crossfadeLength_;}
bool Engine::loadBasicPatch(unsigned patch) noexcept {
  if(patch>=basicPatches.size())return false;
  if(crossfade_){pendingPatch_=patch;pendingPlan_=basicPlan(patch);planDirty_=false;queuedOverrides_.fill(false);++stateRevision_;return true;}
  applyPatch(patch,false);return true;
}
void Engine::applyPatch(unsigned patch,bool queued)noexcept {
  oldBank_=bank_;oldValues_=values_;oldValueEpoch_=valueEpoch_;oldExpressions_=expressions_;crossfade_=crossfadeLength_;patch_=patch;
  const std::array<unsigned,4> settings{index(Param::quality_mode),index(Param::clock_tempo),index(Param::clock_numerator),index(Param::clock_denominator)};
  std::array<double,4> retained{};for(unsigned i=0;i<4;i++)retained[i]=targets_[settings[i]];
  for(unsigned i=0;i<parameters.size();i++){values_[i]=targets_[i]=queued&&queuedOverrides_[i]?queuedValues_[i]:basicValue(patch,i);remaining_[i]=0;steps_[i]=0;}
  for(unsigned i=0;i<4;i++)if(!queued||!queuedOverrides_[settings[i]])values_[settings[i]]=targets_[settings[i]]=retained[i];
  ++valueEpoch_;
  if(!queued)pendingPlan_=basicPlan(patch);
  bank_.remap(oldBank_,Topology::from(targets_),values_);bank_.setPlan(pendingPlan_);planDirty_=false;queuedOverrides_.fill(false);++stateRevision_;
  changingCount_=0;expressionDirty_=zoneDirty_=priorityDirty_=true;topologyDirty_=false;
}
bool Engine::setRoute(unsigned slot,unsigned source,unsigned destination,unsigned via,unsigned curve)noexcept {if(!pendingPlan_.setRoute(slot,source,destination,via,curve))return false;if(!source)setParameter(index(Param::matrix1_amount)+slot,0);planDirty_=true;++stateRevision_;return true;}
bool Engine::assignModulation(unsigned source,unsigned destination)noexcept {const int slot=pendingPlan_.assign(source,destination);if(slot<0)return false;setParameter(index(Param::matrix1_amount)+static_cast<unsigned>(slot),static_cast<float>(mod::assignmentAmount));planDirty_=true;++stateRevision_;return true;}
bool Engine::setMacroTarget(unsigned macro,unsigned slot,unsigned destination,double low,double high)noexcept {
  if(destination!=mod::noDestination&&(destination>=parameters.size()||!std::isfinite(low)||!std::isfinite(high)))return false;
  const double anchor=destination<parameters.size()?mod::normalized(destination,target(destination)):0;
  if(!pendingPlan_.setMacro(macro,slot,destination,destination<parameters.size()?mod::normalized(destination,low):0,destination<parameters.size()?mod::normalized(destination,high):1,anchor))return false;
  planDirty_=true;++stateRevision_;return true;
}
bool Engine::assignMacro(unsigned macro,unsigned destination)noexcept {
  if(macro>=mod::macroCount||destination>=parameters.size()||!parameters[destination].modulatable)return false;
  for(unsigned i=0;i<mod::macroTargets;i++){
    if(pendingPlan_.macros[macro][i].destination==mod::noDestination){const double n=mod::normalized(destination,target(destination));return setMacroTarget(macro,i,destination,mod::physical(destination,n),mod::physical(destination,std::min(1.0,n+mod::assignmentAmount)));}
  }
  return false;
}
bool Engine::setMacroLabel(unsigned macro,const char* text,unsigned bytes)noexcept {if(!pendingPlan_.label(macro,text,bytes))return false;planDirty_=true;++stateRevision_;return true;}
bool Engine::learn(unsigned p,bool perPatch,bool omni,double low,double high)noexcept {if(!learn_.arm(p,perPatch?(pendingPatch_==~0u?patch_:pendingPatch_)+1:0,omni,low,high))return false;++stateRevision_;return true;}
bool Engine::importMappings(std::string_view text)noexcept {if(!learnStaging_.read(text,static_cast<unsigned>(basicPatches.size())))return false;learn_=learnStaging_;++stateRevision_;return true;}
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
    tickParameters();configureZones();
    if(priorityDirty_){const auto priority=static_cast<unsigned>(std::round(targets_[index(Param::voice_priority)]));if(priority!=lastPriority_){lastPriority_=priority;bank_.priorityChanged(values_,targets_);}priorityDirty_=false;}
    if(!crossfade_&&topologyDirty_){const auto topology=Topology::from(targets_);if(!(bank_.topology()==topology))transition(topology);topologyDirty_=false;}
    if(!crossfade_&&planDirty_&&pendingPatch_==~0u){oldBank_=bank_;oldValues_=values_;oldValueEpoch_=valueEpoch_;oldExpressions_=expressions_;bank_.setPlan(pendingPlan_);crossfade_=crossfadeLength_;planDirty_=false;}
    if(looping_&&clock_>=nextDemo_){if(targets_[index(Param::audition_loop)]>0.5)scheduleDemo();else looping_=false;}
    while(eventCount_&&events_[0].frame<=clock_){dispatch(events_[0]);for(unsigned j=1;j<eventCount_;j++)events_[j-1]=events_[j];--eventCount_;}
    if(expressionDirty_)updateExpressions();
    if(powerFrames_){power_+=powerStep_;if(!--powerFrames_)power_=powerTarget_;}
    const auto clean=[](float x){return std::isfinite(x)?std::clamp(static_cast<double>(x),-16.0,16.0):0;};
    const double external=(clean(input_[0][i])+clean(input_[1][i]))*0.5;
    const double blend=values_[index(Param::test_enabled)],oldBlend=oldValues_[index(Param::test_enabled)];
    const double tone=(blend>0||(crossfade_&&oldBlend>0))?dsp::sine(phase_):0;
    Stereo audio=blend<1?bank_.frame(values_,expressions_,external,valueEpoch_):Stereo{};
    audio.left=audio.left*(1-blend)+tone*values_[index(Param::master_volume)]*blend;audio.right=audio.right*(1-blend)+tone*values_[index(Param::master_volume)]*blend;
    if(crossfade_){auto previous=oldBlend<1?oldBank_.frame(oldValues_,oldExpressions_,external,oldValueEpoch_):Stereo{};previous.left=previous.left*(1-oldBlend)+tone*oldValues_[index(Param::master_volume)]*oldBlend;previous.right=previous.right*(1-oldBlend)+tone*oldValues_[index(Param::master_volume)]*oldBlend;const double fade=static_cast<double>(crossfade_--)/crossfadeLength_;audio.left=audio.left*(1-fade)+previous.left*fade;audio.right=audio.right*(1-fade)+previous.right*fade;}
    if(blend>0||(crossfade_&&oldBlend>0)){phase_+=(blend>0?values_[index(Param::test_frequency)]:oldValues_[index(Param::test_frequency)])/sampleRate_;if(phase_>=1)phase_-=1;}
    const double limiter=values_[index(Param::master_limiter)];
    const auto output=[&](double value){value*=power_;if(limiter>0){const double safe=std::clamp(value,-0.9660508789898133,0.9660508789898133);value+=limiter*(safe-value);}return std::isfinite(value)?static_cast<float>(value):0.f;};
    const float left=output(audio.left),right=audio.left==audio.right?left:output(audio.right);
    output_[0][i]=left;output_[1][i]=right;peak_=std::max(peak_,std::max(std::abs(left),std::abs(right)));
    sum+=static_cast<double>(left)*left;sum+=static_cast<double>(right)*right;
    ++clock_;if(!crossfade_&&pendingPatch_<basicPatches.size()){const auto next=pendingPatch_;pendingPatch_=~0u;applyPatch(next,true);}
  }
  rms_=frames?static_cast<float>(std::sqrt(sum/(frames*2))):0;return true;
}
}

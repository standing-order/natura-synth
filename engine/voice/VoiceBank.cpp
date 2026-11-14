#include "VoiceBank.h"
namespace natura {
namespace { double get(const Values& p,Param id)noexcept{return p[index(id)];} }
Topology Topology::from(const Values& p) noexcept {
  Topology t;t.mode=static_cast<unsigned>(std::round(get(p,Param::voice_mode)));
  t.stack=(t.mode==3||(t.mode==2&&get(p,Param::unison_enabled)>0.5))?static_cast<unsigned>(std::round(get(p,Param::unison_count))):1;
  t.stack=std::clamp(t.stack,static_cast<unsigned>(definition(Param::unison_count).minimum),static_cast<unsigned>(definition(Param::unison_count).maximum));
  t.capacity=t.mode==2?std::min(static_cast<unsigned>(std::round(get(p,Param::voice_polyphony))),VoiceBank::maxVoices/t.stack):1;
  t.capacity=std::clamp(t.capacity,static_cast<unsigned>(definition(Param::voice_polyphony).minimum),VoiceBank::maxPolyphony);
  const auto quality=static_cast<unsigned>(std::round(get(p,Param::quality_mode)));t.factor=quality==0?2:quality==2?8:4;return t;
}
void VoiceBank::prepare(double rate,unsigned factor) noexcept {
  tuning_={};plan_=mod::Plan{};referenceVoice_=0;rate_=rate;inputRunning_=false;previousMono_=true;normalization_=1;topology_={0,1,1,factor};serial_=steals_=0;seed_=1;latestNote_=69;priority_=0;
  for(auto& channel:held_){channel.fill({});}
  sequenceGain_=sequenceGainTarget_=1;sequenceGainStep_=0;sequenceGainFrames_=0;
  groups_.fill({});pedals_.fill(false);renderVoice_.fill(false);
  for(unsigned i=0;i<voices_.size();i++)voices_[i].prepare(rate,factor,i);
  for(auto& row:pressure_)row.fill(-1);
  leftDecimator_.reset();rightDecimator_.reset();input_.reset();rawLeft_.reset();rawRight_.reset();rawRunning_=false;
  previousLeft_=previousRight_=blockedLeft_=blockedRight_=preLimiterPeak_=0;
  setSeed(1);
  dcPole_=dsp::exp(-2*dsp::pi*2.5/rate);fadeLength_=std::max(1u,static_cast<unsigned>(rate*0.003));
}
void VoiceBank::setTuning(const tuning::Table& table)noexcept {
  if(tuning_==table)return;
  tuning_=table;
  for(unsigned c=0;c<channels;c++)for(unsigned n=0;n<128;n++)if(!table.noteMapped(n,c))held_[c][n]={};
  for(unsigned g=0;g<topology_.capacity;g++){
    auto& group=groups_[g];if(group.pending.valid&&!table.noteMapped(group.pending.note,group.pending.channel))group.pending.valid=false;
    if(!group.active)continue;
    if(!table.noteMapped(group.note,group.channel)){group.active=group.held=false;group.pending.valid=false;for(unsigned u=0;u<topology_.stack;u++)voices_[g*topology_.stack+u].clearEnvelopes();}
    else for(unsigned u=0;u<topology_.stack;u++)voices_[g*topology_.stack+u].retune(table.notePitch(group.note,group.channel)-group.note);
  }
}
void VoiceBank::setSeed(std::uint32_t seed) noexcept {seed_=seed?seed:1;modRandom_=seed_^0xa511e9b3u;for(unsigned i=0;i<2;i++)globalLfo_[i].seed(seed_^(0x85ebca6bu*(i+1)));for(unsigned i=0;i<voices_.size();i++)voices_[i].setSeed(seed_,i);}
double VoiceBank::groupLoudness(unsigned group)const noexcept {double level=0;for(unsigned u=0;u<topology_.stack;u++)level=std::max(level,voices_[group*topology_.stack+u].loudness());return level;}
double VoiceBank::groupLevel(unsigned group)const noexcept {double level=0;for(unsigned u=0;u<topology_.stack;u++)level=std::max(level,voices_[group*topology_.stack+u].level());return level;}
void VoiceBank::start(unsigned group,unsigned note,unsigned velocity,unsigned channel,const Values& p,bool legato,bool fresh) noexcept {
  auto& g=groups_[group];g.note=note;g.channel=channel;g.active=g.held=true;g.started=++serial_;g.pending.valid=false;g.fade=0;g.rise=fresh?fadeLength_:0;latestNote_=note;referenceVoice_=group*topology_.stack;
  for(unsigned u=0;u<topology_.stack;u++){
    auto& voice=voices_[group*topology_.stack+u];
    if(fresh)voice.clearEnvelopes();
    if(topology_.stack>1&&!legato)voice.randomizePhase();
    voice.noteOn(note,velocity,legato,voice.effective(p),held_[channel][note].slide,held_[channel][note].accent,held_[channel][note].tied,tuning_.notePitch(note,channel)-note);
  }
}
void VoiceBank::monoSelect(const Values& p,bool retrigger,bool legato) noexcept {
  unsigned note=0,channel=0;bool found=false;
  const auto priority=priority_;
  for(unsigned c=0;c<channels;c++)for(unsigned n=0;n<128;n++)if(held_[c][n].velocity){
    if(!found||(priority==0&&held_[c][n].order>held_[channel][note].order)||(priority==1&&n<note)||(priority==2&&n>note)){note=n;channel=c;found=true;}
  }
  if(!found){if(groups_[0].held)for(unsigned u=0;u<topology_.stack;u++)voices_[u].noteOff(held_[groups_[0].channel][groups_[0].note].releaseVelocity);groups_[0].held=false;return;}
  const auto& g=groups_[0];
  if(!g.active||g.note!=note||g.channel!=channel||retrigger||groupLevel(0)==0)start(0,note,held_[channel][note].velocity,channel,p,legato,false);
}
void VoiceBank::noteOn(unsigned note,unsigned velocity,unsigned channel,const Values& p,double slideSeconds,double accent,bool tied) noexcept {
  if(note>=128||channel>=channels||!velocity||!tuning_.noteMapped(note,channel))return;
  bool legato=false;for(const auto& row:held_)for(const auto& h:row)legato|=h.velocity>0;
  held_[channel][note]={++serial_,velocity,true,static_cast<double>(randomStep(modRandom_))/4294967296.0,64,slideSeconds,accent,tied};pressure_[channel][note]=-1;latestNote_=note;
  if(topology_.mode!=2){monoSelect(p,groups_[0].note==note&&groups_[0].channel==channel,legato);return;}
  unsigned chosen=0;bool found=false;
  for(unsigned i=0;i<topology_.capacity;i++)if(groups_[i].active&&groups_[i].note==note&&groups_[i].channel==channel){chosen=i;found=true;break;}
  if(found){if(groups_[chosen].fade)groups_[chosen].pending={note,channel,velocity,true};else start(chosen,note,velocity,channel,p,false,false);return;}
  for(unsigned i=0;i<topology_.capacity;i++)if(!groups_[i].active){chosen=i;found=true;break;}
  if(found){start(chosen,note,velocity,channel,p,false,true);return;}
  bool released=false;
  for(unsigned i=0;i<topology_.capacity;i++)if(!groups_[i].held&&(!released||groups_[i].released<groups_[chosen].released)){chosen=i;released=true;}
  if(!released){double quietest=groupLoudness(0);for(unsigned i=1;i<topology_.capacity;i++){const double level=groupLoudness(i);if(level<quietest||(level==quietest&&groups_[i].started<groups_[chosen].started)){chosen=i;quietest=level;}}}
  auto& g=groups_[chosen];g.pending={note,channel,velocity,true};if(!g.fade){g.fade=fadeLength_;++steals_;}
}
void VoiceBank::release(unsigned note,unsigned channel,const Values& p) noexcept {
  held_[channel][note].velocity=0;
  if(topology_.mode!=2){monoSelect(p,false,true);return;}
  for(unsigned i=0;i<topology_.capacity;i++){
    auto& g=groups_[i];if(g.pending.valid&&g.pending.note==note&&g.pending.channel==channel)g.pending.valid=false;
    if(g.active&&g.note==note&&g.channel==channel){for(unsigned u=0;u<topology_.stack;u++)voices_[i*topology_.stack+u].noteOff(held_[channel][note].releaseVelocity);g.held=false;g.released=++serial_;}
  }
}
void VoiceBank::noteOff(unsigned note,unsigned channel,const Values& p,unsigned releaseVelocity) noexcept {
  if(note>=128||channel>=channels)return;
  held_[channel][note].releaseVelocity=releaseVelocity;held_[channel][note].down=false;
  for(unsigned g=0;g<topology_.capacity;g++)if(groups_[g].active&&groups_[g].channel==channel&&groups_[g].note==note)for(unsigned u=0;u<topology_.stack;u++)voices_[g*topology_.stack+u].setReleaseVelocity(releaseVelocity);
  if(!pedals_[channel])release(note,channel,p);
}
void VoiceBank::pedal(unsigned channel,bool down,const Values& p) noexcept {if(channel>=channels)return;pedals_[channel]=down;if(!down)for(unsigned n=0;n<128;n++)if(held_[channel][n].velocity&&!held_[channel][n].down)release(n,channel,p);}
void VoiceBank::channelOff(unsigned channel,const Values& p) noexcept {if(channel>=channels)return;pedals_[channel]=false;for(unsigned n=0;n<128;n++)if(held_[channel][n].velocity){held_[channel][n].down=false;release(n,channel,p);}}
void VoiceBank::channelPanic(unsigned channel) noexcept {
  if(channel>=channels)return;
  held_[channel].fill({});pedals_[channel]=false;
  for(unsigned g=0;g<topology_.capacity;g++)if(groups_[g].active&&groups_[g].channel==channel){groups_[g].held=false;groups_[g].pending.valid=false;for(unsigned u=0;u<topology_.stack;u++)voices_[g*topology_.stack+u].panic();}
}
void VoiceBank::allNotesOff(bool panic) noexcept {
  for(auto& row:held_){row.fill({});}
  pedals_.fill(false);
  for(unsigned g=0;g<topology_.capacity;g++){groups_[g].held=false;groups_[g].pending.valid=false;for(unsigned u=0;u<topology_.stack;u++){auto& voice=voices_[g*topology_.stack+u];if(panic)voice.panic();else voice.noteOff();}}
}
void VoiceBank::latchExpression(unsigned channel,unsigned note,const Performance& p) noexcept {
  for(unsigned g=0;g<topology_.capacity;g++)if(groups_[g].active&&groups_[g].channel==channel&&groups_[g].note==note){groups_[g].frozen=p.note;groups_[g].frozenBend=p.bendUnit;}
}
void VoiceBank::priorityChanged(const Values& p,const Values& targets) noexcept {priority_=static_cast<unsigned>(std::round(get(targets,Param::voice_priority)));if(topology_.mode!=2)monoSelect(p,false,true);}
void VoiceBank::remap(const VoiceBank& source,const Topology& topology,const Values& p) noexcept {
  *this=source;topology_=topology;normalization_=1/std::sqrt(static_cast<double>(topology.capacity*topology.stack));
  if(topology.mode==source.topology_.mode&&topology.capacity==source.topology_.capacity&&topology.stack==source.topology_.stack){
    for(unsigned i=0;i<topology.capacity*topology.stack;i++)voices_[i].setQuality(topology.factor);
  }else{
    groups_.fill({});
    struct Candidate{unsigned note{},channel{},velocity{};std::uint64_t order{};};std::array<Candidate,maxPolyphony> candidates{};unsigned count=0;
    if(topology.mode==2){
      for(unsigned c=0;c<channels;c++)for(unsigned n=0;n<128;n++)if(held_[c][n].velocity){
        Candidate value{n,c,held_[c][n].velocity,held_[c][n].order};unsigned at=std::min(count,topology.capacity-1);
        if(count==topology.capacity&&value.order<candidates[at].order)continue;
        while(at&&candidates[at-1].order<value.order){candidates[at]=candidates[at-1];--at;}candidates[at]=value;count=std::min(count+1,topology.capacity);
      }
    }else{
      const auto priority=priority_;
      for(unsigned c=0;c<channels;c++)for(unsigned n=0;n<128;n++)if(held_[c][n].velocity){const auto& h=held_[c][n];if(!count||(priority==0&&h.order>candidates[0].order)||(priority==1&&n<candidates[0].note)||(priority==2&&n>candidates[0].note)){candidates[0]={n,c,h.velocity,h.order};count=1;}}
    }
    for(unsigned g=0;g<count;g++){
      const auto& candidate=candidates[g];const MonoVoice* tone=&source.voices_[0];bool matched=false;
      for(unsigned old=0;old<source.topology_.capacity;old++)if(source.groups_[old].active&&source.groups_[old].note==candidate.note&&source.groups_[old].channel==candidate.channel){tone=&source.voices_[old*source.topology_.stack];matched=true;break;}
      for(unsigned u=0;u<topology.stack;u++){auto& voice=voices_[g*topology.stack+u];voice.copyTone(*tone,seed_,g*topology.stack+u,topology.factor);if(!matched)voice.noteOn(candidate.note,candidate.velocity,true,p,held_[candidate.channel][candidate.note].slide,held_[candidate.channel][candidate.note].accent,held_[candidate.channel][candidate.note].tied,tuning_.notePitch(candidate.note,candidate.channel)-candidate.note);if(topology.stack>1&&u)voice.randomizePhase();}
      groups_[g]={candidate.note,candidate.channel,0,0,true,true,candidate.order,0,{}};
    }
    // Preserve released contours when the expanded topology has spare groups.
    for(unsigned old=0;old<source.topology_.capacity&&count<topology.capacity;old++)if(source.groups_[old].active&&!source.groups_[old].held){
      groups_[count]=source.groups_[old];groups_[count].fade=groups_[count].rise=0;groups_[count].pending.valid=false;
      for(unsigned u=0;u<topology.stack;u++)voices_[count*topology.stack+u].copyTone(source.voices_[old*source.topology_.stack],seed_,count*topology.stack+u,topology.factor);
      ++count;
    }
  }
  if(topology.factor!=source.topology_.factor){leftDecimator_.reset();rightDecimator_.reset();input_.reset();rawLeft_.reset();rawRight_.reset();rawRunning_=false;}
}
Stereo VoiceBank::frame(const Values& p,const std::array<Performance,channels>& expressions,double external,std::uint64_t epoch,Stereo* preFx) noexcept {
  if(sequenceGainFrames_){sequenceGain_+=sequenceGainStep_;if(!--sequenceGainFrames_)sequenceGain_=sequenceGainTarget_;}
  const unsigned stack=topology_.stack;const double spread=get(p,Param::voice_spread);
  const double normalization=normalization_;
  for(unsigned g=0;g<topology_.capacity;g++){
    auto& group=groups_[g];
    if(group.active&&!group.held&&!group.fade&&groupLevel(g)==0)group.active=false;
    const double fade=group.fade?static_cast<double>(group.fade)/fadeLength_:group.rise?1-static_cast<double>(group.rise)/fadeLength_:1;
    for(unsigned u=0;u<stack;u++){
      const unsigned slot=g*stack+u;auto& voice=voices_[slot];renderVoice_[slot]=group.active;
      const double position=stack>1?(2.0*u/(stack-1)-1):(topology_.capacity>1?2.0*g/(topology_.capacity-1)-1:0);
      voice.setDetune((position<0?-1:1)*position*position*get(p,Param::unison_detune)*(stack>1?1:0));
      const auto& performance=expressions[group.channel];
      auto expression=performance.note;
      if(performance.mpe){
        if(held_[group.channel][group.note].down){group.frozen=performance.note;group.frozenBend=performance.bendUnit;}else expression=group.frozen;
        expression.bend+=performance.global.bend;expression.pressure=std::min(1.0,expression.pressure+performance.global.pressure);
        expression.slide=std::clamp(expression.slide+performance.global.slide,-1.0,1.0);expression.volume*=performance.global.volume;expression.pan=std::clamp(expression.pan+performance.global.pan,-1.0,1.0);
      }
      if(pressure_[group.channel][group.note]>=0)expression.pressure=pressure_[group.channel][group.note];
      if(group.channel==18||group.channel==19)expression.volume*=sequenceGain_;
      voice.setExpression(expression);
      if(plan_.active){auto modulationPerformance=performance;if(performance.mpe&&!held_[group.channel][group.note].down){modulationPerformance.note=group.frozen;modulationPerformance.bendUnit=group.frozenBend;}voice.modulate(p,plan_,globalLfo_,modulationPerformance,pressure_[group.channel][group.note],held_[group.channel][group.note].random,stack>1?position:0,epoch);}
      else voice.modulate(p,plan_,globalLfo_,performance,0,0,0,epoch);
      const auto& effective=voice.effective(p);
      if(!group.active){voice.idleFrame(effective);continue;}
      voice.beginFrame(effective);const double pan=std::clamp(position*spread+voice.pan()+effective[index(Param::voice_pan)],-1.0,1.0);
      leftGain_[slot]=(pan==0?1:std::sqrt(1-pan))*normalization*fade;rightGain_[slot]=(pan==0?1:std::sqrt(1+pan))*normalization*fade;
    }
  }
  std::array<double,8> input{},left{},right{},drivenLeft{},drivenRight{};
  if(get(p,Param::mixer_fifth_enabled)>0&&get(p,Param::mixer_fifth)>0&&get(p,Param::input_source)>0){input=input_.tick(external,topology_.factor);inputRunning_=true;}
  else if(inputRunning_){input_.reset();inputRunning_=false;}
  const auto& masterValues=plan_.active?voices_[referenceVoice_].effective(p):p;
  const double drive=get(masterValues,Param::master_drive),gain=1+drive*0.6,compensation=drive>0?1/(1+drive*0.1):1,wet=std::min(drive,1.0),volume=get(masterValues,Param::master_volume)*get(masterValues,Param::selection_gain),limiter=get(p,Param::master_limiter);
  if(preFx&&!rawRunning_){rawLeft_.reset();rawRight_.reset();}rawRunning_=preFx!=nullptr;
  constexpr double ceiling=0.9660508789898133;
  const auto master=[&](double sample){if(drive>0)sample+=(dsp::soft(sample*gain)*compensation-sample)*wet;sample=dsp::limiterInput(sample*volume);preLimiterPeak_=std::max(preLimiterPeak_,std::abs(sample));if(limiter>0){const double limited=ceiling*dsp::soft(sample/ceiling);sample=limiter==1?limited:sample+(limited-sample)*limiter;}return sample;};
  bool mono=true;
  for(unsigned sub=0;sub<topology_.factor;sub++){
    double l=0,r=0;
    for(unsigned i=0;i<topology_.capacity*stack;i++)if(renderVoice_[i]){const double value=voices_[i].tickOversampled(p,input[sub],plan_);l+=value*leftGain_[i];r+=value*rightGain_[i];}
    left[sub]=master(l);right[sub]=l==r?left[sub]:master(r);mono&=l==r;
    if(preFx){const auto driven=[&](double sample){if(drive>0)sample+=(dsp::soft(sample*gain)*compensation-sample)*wet;return sample;};drivenLeft[sub]=driven(l);drivenRight[sub]=l==r?drivenLeft[sub]:driven(r);}
  }
  // A dormant right decimator receives the previous mono state exactly once,
  // before its first stereo frame. Copying it every mono sample wastes work.
  if(!mono&&previousMono_)rightDecimator_=leftDecimator_;
  const double l=leftDecimator_.tick(left,topology_.factor);const double r=mono?l:rightDecimator_.tick(right,topology_.factor);
  if(preFx){preFx->left=rawLeft_.tick(drivenLeft,topology_.factor);preFx->right=rawRight_.tick(drivenRight,topology_.factor);}
  previousMono_=mono;
  const bool identicalDc=mono&&previousLeft_==previousRight_&&blockedLeft_==blockedRight_;
  blockedLeft_=dsp::flush(l-previousLeft_+dcPole_*blockedLeft_);blockedRight_=identicalDc?blockedLeft_:dsp::flush(r-previousRight_+dcPole_*blockedRight_);previousLeft_=l;previousRight_=r;
  for(unsigned g=0;g<topology_.capacity;g++){
    auto& group=groups_[g];if(group.rise)--group.rise;
    if(group.fade&&!--group.fade){const auto pending=group.pending;if(pending.valid&&held_[pending.channel][pending.note].velocity)start(g,pending.note,pending.velocity,pending.channel,p,false,true);else{for(unsigned u=0;u<stack;u++)voices_[g*stack+u].clearEnvelopes();group.active=group.held=false;group.pending.valid=false;}}
  }
  for(unsigned i=0;i<2;i++){const auto setting=mod::settings(masterValues,i);globalLfo_[i].advance(mod::lfoFrequency(setting,masterValues)/rate_);}
  return {blockedLeft_,blockedRight_};
}
double VoiceBank::level()const noexcept {double value=0;for(unsigned g=0;g<topology_.capacity;g++)if(groups_[g].active)value=std::max(value,groupLevel(g));return value;}
unsigned VoiceBank::activeVoices()const noexcept {unsigned value=0;for(unsigned g=0;g<topology_.capacity;g++)if(groups_[g].active&&groupLevel(g)>0)value+=topology_.stack;return value;}
}

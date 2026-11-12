#include "MonoVoice.h"
#include "../dsp/Mixer.h"
namespace natura {
namespace { double get(const Values& p,Param key) noexcept { return p[index(key)]; } }
void MonoVoice::prepare(double rate,unsigned factor,unsigned index) noexcept {
  *this=MonoVoice{};rate_=rate;amp_.prepare(rate);contour_.prepare(rate);mod_.prepare(rate,index);setQuality(factor);setSeed(1,index);
}
void MonoVoice::setQuality(unsigned factor) noexcept {
  factor_=factor;
  const std::array<double,3> corners{80,800,8000};
  for(unsigned i=0;i<3;i++)pinkPole_[i]=dsp::exp(-2*dsp::pi*corners[i]/(rate_*factor_));
}
void MonoVoice::setSeed(std::uint32_t seed,unsigned index) noexcept {
  seed_=seed;index_=index;
  genes_.seed(seed,index);random_=voiceSeed(seed,index);driftRandom_=voiceSeed(seed^0x85ebca6bu,index);drift_=driftTarget_=driftStep_=0;
  mod_.seed(seed,index);
  frequencyInputs_[0]=shapeInputs_[0]=filterInputs_[0]=-10000;
}
void MonoVoice::copyTone(const MonoVoice& source,std::uint32_t seed,unsigned index,unsigned factor) noexcept {
  *this=source;if(seed_!=seed||index_!=index)setSeed(seed,index);setQuality(factor);
}
void MonoVoice::randomizePhase() noexcept { for(auto& osc:oscillators_)osc.randomPhase(static_cast<double>(randomStep(random_))/4294967296.0); }
void MonoVoice::configure(const Values& p) noexcept {
  const double dna=get(p,Param::voice_dna)*get(p,Param::dna_envelope);
  const double a=1+genes_.attack*dna*0.1,d=1+genes_.decay*dna*0.1,r=1+genes_.release*dna*0.1;
  const double ampRelease=get(p,Param::ampenv_releasetie)>0.5?get(p,Param::ampenv_decay):get(p,Param::ampenv_release);
  const double filterRelease=get(p,Param::filterenv_releasetie)>0.5?get(p,Param::filterenv_decay):get(p,Param::filterenv_release);
  const auto curve=static_cast<unsigned>(std::round(get(p,Param::voice_curve)));
  amp_.configure(get(p,Param::ampenv_attack)*a,get(p,Param::ampenv_decay)*d,get(p,Param::ampenv_sustain),ampRelease*r,curve);
  contour_.configure(get(p,Param::filterenv_attack)*a,get(p,Param::filterenv_decay)*d,get(p,Param::filterenv_sustain),filterRelease*r,curve);
}
void MonoVoice::noteOn(unsigned note,unsigned velocity,bool legato,const Values& p,double slideSeconds,double accent,bool tied,double tuningOffset) noexcept {
  configure(p);accent_=accent;note_=note;velocity_=velocity;glideFrom_=pitch_;glideTo_=note+tuningOffset;glideFrame_=0;
  double time=slideSeconds>0?slideSeconds:get(p,Param::voice_glide);
  if(slideSeconds>0||tied)legato=true;
  if(get(p,Param::voice_glidelegato)>0.5&&!legato)time=0;
  if(slideSeconds==0&&get(p,Param::voice_glidemode)>0.5)time*=std::abs(glideTo_-glideFrom_)/12;
  glideFrames_=static_cast<std::uint64_t>(time*rate_);
  if(!hasPitch_||!glideFrames_){pitch_=glideTo_;glideFrames_=0;}hasPitch_=true;
  if(get(p,Param::osc_reset)>0.5&&!legato)for(auto& osc:oscillators_)osc.reset();
  const bool retrigger=slideSeconds==0&&!tied&&(!legato||(get(p,Param::voice_mode)!=1&&get(p,Param::voice_retrigger)<0.5));
  amp_.noteOn(retrigger);contour_.noteOn(retrigger);mod_.noteOn(p,retrigger);
  mod_.sources[static_cast<unsigned>(mod::Source::ReleaseVelocity)]=0;
}
void MonoVoice::retune(double offset)noexcept {
  const double target=note_+offset;if(glideTo_==target)return;
  glideFrom_=pitch_;glideTo_=target;glideFrame_=0;glideFrames_=std::max(std::uint64_t{1},static_cast<std::uint64_t>(rate_*.005));
}
void MonoVoice::modulate(const Values& p,const mod::Plan& plan,const std::array<mod::Lfo,2>& global,const Performance& performance,double polyPressure,double randomNote,double spread,std::uint64_t epoch) noexcept {
  modulating_=plan.active;
  if(plan.active||get(p,Param::controllers_osc)>0||get(p,Param::controllers_filter)>0){
    if(amp_.value()==0){wheel_=wheelTarget_=performance.wheel;wheelFrames_=0;}
    else if(performance.wheel!=wheelTarget_){wheelTarget_=performance.wheel;wheelFrames_=std::max(1u,static_cast<unsigned>(rate_*.005));wheelStep_=(wheelTarget_-wheel_)/wheelFrames_;}
    if(wheelFrames_){wheel_+=wheelStep_;if(!--wheelFrames_)wheel_=wheelTarget_;}
  }
  if(!modulating_){mod_.idle(p,global);return;}
  auto& s=mod_.sources;
  s[static_cast<unsigned>(mod::Source::Osc3)]=oscillatorSource_;
  s[static_cast<unsigned>(mod::Source::FilterEnv)]=contour_.value();s[static_cast<unsigned>(mod::Source::AmpEnv)]=amp_.value();
  s[static_cast<unsigned>(mod::Source::Velocity)]=velocity_/127.0;s[static_cast<unsigned>(mod::Source::Note)]=note_/127.0;
  s[static_cast<unsigned>(mod::Source::Wheel)]=wheel_;
  s[static_cast<unsigned>(mod::Source::Bend)]=std::clamp(performance.bendUnit+performance.globalBendUnit,-1.0,1.0);
  s[static_cast<unsigned>(mod::Source::Aftertouch)]=performance.mpe?performance.global.pressure:performance.note.pressure;
  s[static_cast<unsigned>(mod::Source::PolyPressure)]=std::max(0.0,polyPressure);
  s[static_cast<unsigned>(mod::Source::MpePressure)]=performance.mpe?performance.note.pressure:0;
  s[static_cast<unsigned>(mod::Source::MpeSlide)]=performance.mpe?performance.note.slide:0;
  s[static_cast<unsigned>(mod::Source::RandomNote)]=randomNote;s[static_cast<unsigned>(mod::Source::VoiceIndex)]=index_/31.0;s[static_cast<unsigned>(mod::Source::UnisonSpread)]=spread;
  mod_.frame(p,plan,global,epoch);
}
void MonoVoice::setExpression(const Expression& target) noexcept {
  if(amp_.value()==0){expression_=expressionTarget_=target;expressionFrames_=0;return;}
  if(target==expressionTarget_)return;
  expressionTarget_=target;expressionFrames_=std::max(1u,static_cast<unsigned>(rate_*0.005));
  expressionStep_={(target.bend-expression_.bend)/expressionFrames_,(target.pressure-expression_.pressure)/expressionFrames_,(target.slide-expression_.slide)/expressionFrames_,(target.volume-expression_.volume)/expressionFrames_,(target.pan-expression_.pan)/expressionFrames_};
}
double MonoVoice::noise(double pink) noexcept {
  const double white=static_cast<double>(randomStep(random_))/2147483648.0-1;
  if(pink==0)return white;
  double value=white*0.1;
  for(unsigned i=0;i<3;i++){pinkState_[i]=white+(pinkState_[i]-white)*pinkPole_[i];value+=pinkState_[i];}
  return white+(value*0.8-white)*pink;
}
void MonoVoice::beginFrame(const Values& p) noexcept {
  if((clock_&15)==0)configure(p);
  if(expressionFrames_){
    expression_.bend+=expressionStep_.bend;expression_.pressure+=expressionStep_.pressure;expression_.slide+=expressionStep_.slide;expression_.volume+=expressionStep_.volume;expression_.pan+=expressionStep_.pan;
    if(!--expressionFrames_)expression_=expressionTarget_;
  }
  if((clock_++&2047)==0){
    const double next=driftTarget_+(static_cast<double>(randomStep(driftRandom_))/2147483648.0-1)*0.015;
    driftTarget_=next>1?2-next:next<-1?-2-next:next;driftStep_=(driftTarget_-drift_)/2048;
  }
  drift_+=driftStep_;
  const double dna=get(p,Param::voice_dna);
  const double driftDepth=dna*get(p,Param::dna_drift);
  driftMultiplier_=driftDepth==0?1:dsp::exp2(drift_*6*dna*get(p,Param::dna_drift)/1200);
  if(glideFrame_<glideFrames_){const double u=static_cast<double>(++glideFrame_)/glideFrames_;pitch_=glideFrom_+(glideTo_-glideFrom_)*(1-dsp::exp(-5*u))/(1-dsp::exp(-5));}else pitch_=glideTo_;
  const double env=contour_.tick(),amp=amp_.tick(),velocity=static_cast<double>(velocity_)/127;
  ampLevel_=amp*(1-get(p,Param::ampenv_velocity)*(1-velocity))*expression_.volume*(1+expression_.pressure*get(p,Param::midi_pressure)*0.5)*(1+genes_.gain*dna*get(p,Param::dna_vca)*0.05)*get(p,Param::amp_level);
  const double contour=env*(1-get(p,Param::filterenv_velocity)*(1-velocity));
  const double master=get(p,Param::master_tune)*0.01,played=pitch_+expression_.bend+detune_*0.01;
  const std::array<double,16> frequencyInputs{played,master,get(p,Param::master_reference),get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range),get(p,Param::osc2_tune),get(p,Param::osc3_tune),get(p,Param::osc3_keyboard),get(p,Param::osc3_lowrate),dna,get(p,Param::dna_tuning),detune_,get(p,Param::osc1_pitch),get(p,Param::osc2_pitch),get(p,Param::osc3_pitch)};
  if(frequencyInputs!=frequencyInputs_){
    frequencyInputs_=frequencyInputs;
    const std::array<double,3> ranges{get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range)},tunings{get(p,Param::osc1_pitch),get(p,Param::osc2_tune)+get(p,Param::osc2_pitch),get(p,Param::osc3_tune)+get(p,Param::osc3_pitch)};
    for(unsigned i=0;i<3;i++){
      const double note=i==2?69+(played-69)*get(p,Param::osc3_keyboard):played;
      frequencies_[i]=get(p,Param::master_reference)*dsp::exp2((note-69+master+tunings[i]+genes_.tuning[i]*dna*get(p,Param::dna_tuning)*0.06)/12+std::min(ranges[i],4.0)-2);
    }
    if(ranges[2]>4){const double pitch=get(p,Param::osc3_pitch),low=get(p,Param::osc3_lowrate)*(pitch==0?1:dsp::exp2(pitch/12));frequencies_[2]=frequencies_[2]*(5-ranges[2])+low*(ranges[2]-4);}
  }
  const std::array<Param,3> shapes{Param::osc1_shape,Param::osc2_shape,Param::osc3_shape},widths{Param::osc1_width,Param::osc2_width,Param::osc3_width};
  const double asymmetry=dna*get(p,Param::dna_asymmetry)*0.05*(1+genes_.asymmetry*0.1),curvature=dna*get(p,Param::dna_curvature)*0.25;
  const std::array<double,8> shapeInputs{get(p,shapes[0]),get(p,shapes[1]),get(p,shapes[2]),get(p,widths[0]),get(p,widths[1]),get(p,widths[2]),asymmetry,curvature};
  if(shapeInputs!=shapeInputs_){shapeInputs_=shapeInputs;for(unsigned i=0;i<3;i++){shapes_[i]=dsp::Oscillator::Shape::from(get(p,shapes[i]),get(p,widths[i]),definition(widths[i]).minimum,definition(widths[i]).maximum);shapes_[i].analog(asymmetry,curvature);}}
  levels_={get(p,Param::mixer_osc1)*get(p,Param::mixer_osc1_enabled)*0.25,get(p,Param::mixer_osc2)*get(p,Param::mixer_osc2_enabled)*0.25,get(p,Param::mixer_osc3)*get(p,Param::mixer_osc3_enabled)*0.25,get(p,Param::mixer_noise)*get(p,Param::mixer_noise_enabled)*0.25,get(p,Param::mixer_fifth)*get(p,Param::mixer_fifth_enabled)*0.25};
  const double offset=genes_.filter*dna*get(p,Param::dna_filter)*0.08+expression_.slide*get(p,Param::midi_slide);
  const std::array<double,10> filterInputs{played,master,get(p,Param::master_reference),get(p,Param::filter_cutoff),get(p,Param::filter_contour)+accent_,get(p,Param::filter_keytrack),contour,offset,get(p,Param::filter2_cutoff),get(p,Param::filter2_keytrack)};
  if(filterInputs!=filterInputs_){filterInputs_=filterInputs;
  const double ref=get(p,Param::master_reference)/definition(Param::master_reference).initial;
  const double key=(played-69+master)/12+(ref==1?0:std::log2(ref));
  cutoff_=std::clamp(get(p,Param::filter_cutoff)*dsp::exp2((get(p,Param::filter_contour)+accent_)*contour+get(p,Param::filter_keytrack)*key+offset),static_cast<double>(definition(Param::filter_cutoff).minimum),static_cast<double>(definition(Param::filter_cutoff).maximum));
  secondCutoff_=std::clamp(get(p,Param::filter2_cutoff)*dsp::exp2(get(p,Param::filter2_keytrack)*key+offset),static_cast<double>(definition(Param::filter2_cutoff).minimum),static_cast<double>(definition(Param::filter2_cutoff).maximum));
  }
  framePitch1_=get(p,Param::osc1_pitch);framePitch2_=get(p,Param::osc2_pitch);framePitch3_=get(p,Param::osc3_pitch);frameCutoff_=get(p,Param::filter_cutoff);frameSecondCutoff_=get(p,Param::filter2_cutoff);
}
double MonoVoice::tickOversampled(const Values& base,double external,const mod::Plan& plan) noexcept {
  const Values& p=effective(base);
  const double osRate=rate_*factor_;
  const double noiseValue=noise(get(p,Param::noise_color));
  if(modulating_)mod_.sources[static_cast<unsigned>(mod::Source::Noise)]=noiseValue;
  if(plan.audio)mod_.audio(base,plan,oscillatorSource_,noiseValue);
  const bool classic=(get(p,Param::controllers_osc)>0||get(p,Param::controllers_filter)>0)&&wheel_>0;
  const double classicPrevious=classic?(oscillatorSource_*(1-get(p,Param::controllers_mix))+noiseValue*get(p,Param::controllers_mix))*wheel_:0;
  double pitchMod=classicPrevious;
  const auto pitchMultiplier=[&](Param id,double frame){const double st=get(p,id)-frame+pitchMod*get(p,Param::controllers_pitchdepth)*get(p,Param::controllers_osc);return st==0?1:dsp::exp2(st/12);};
  const double increment3=frequencies_[2]*driftMultiplier_*pitchMultiplier(Param::osc3_pitch,framePitch3_)/osRate;
  const double source=(plan.movingShapeMask&4)?oscillators_[2].tickMoving(increment3,shapes_[2]):oscillators_[2].tick(increment3,shapes_[2]);oscillatorSource_=source;
  if(plan.audio)mod_.audio(base,plan,source,noiseValue);
  const double classicValue=classic?(source*(1-get(p,Param::controllers_mix))+noiseValue*get(p,Param::controllers_mix))*wheel_:0;
  pitchMod=classicValue;
  const double increment=std::clamp(frequencies_[0]*driftMultiplier_*pitchMultiplier(Param::osc1_pitch,framePitch1_)*(1+get(p,Param::osc1_fm)*source)/osRate,-0.45,0.45);
  const double sync=get(p,Param::osc2_sync)>0.5?oscillators_[0].wrapFraction(increment):-1;
  const double increment2=frequencies_[1]*driftMultiplier_*pitchMultiplier(Param::osc2_pitch,framePitch2_)/osRate;
  const double one=(plan.movingShapeMask&1)?oscillators_[0].tickMoving(increment,shapes_[0]):oscillators_[0].tick(increment,shapes_[0]);
  const double two=(plan.movingShapeMask&2)?oscillators_[1].tickMoving(increment2,shapes_[1],sync):oscillators_[1].tick(increment2,shapes_[1],sync);
  const double fifth=levels_[4]>0?dsp::soft(feedback_)*(1-get(p,Param::input_source))+external*get(p,Param::input_source):0;
  const double mixed=dsp::mixerSaturation(one*levels_[0]+two*levels_[1]+source*levels_[2]+noiseValue*levels_[3]+fifth*levels_[4]);
  const double cutoffMod=(plan.audio?get(p,Param::filter_cutoff)/frameCutoff_:1)*(classic?dsp::exp2(classicValue*get(p,Param::controllers_filterdepth)*get(p,Param::controllers_filter)):1);
  double filtered=ladder_.tick(mixed*(1+get(p,Param::filter_drive)*0.35),cutoff_*cutoffMod,get(p,Param::filter_emphasis),get(p,Param::filter_basscomp),osRate,get(p,Param::filter_mode));
  const double routing=get(p,Param::filter2_routing);
  if(routing>0){const double parallel=std::max(0.0,routing-1);const double second=filter2_.tick(filtered+(mixed-filtered)*parallel,secondCutoff_*(plan.audio?get(p,Param::filter2_cutoff)/frameSecondCutoff_:1),get(p,Param::filter2_resonance),osRate,get(p,Param::filter2_mode));filtered=routing<=1?filtered+(second-filtered)*routing:second+(filtered-second)*parallel*0.5;}else filter2_.reset();
  feedback_=dsp::flush(filtered);
  return dsp::soft(filtered*ampLevel_*0.5)*3.2;
}
void MonoVoice::idleFrame(const Values& p) noexcept {
  beginFrame(p);
  for(unsigned i=0;i<3;i++)oscillators_[i].skip(std::clamp(frequencies_[i]*driftMultiplier_/(rate_*factor_),-0.45,0.45)*factor_);
}
}

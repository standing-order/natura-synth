#include "MonoVoice.h"
#include "../dsp/Mixer.h"
namespace natura {
namespace { double get(const Values& p,Param key) noexcept { return p[index(key)]; } }
void MonoVoice::prepare(double rate,unsigned factor,unsigned index) noexcept {
  *this=MonoVoice{};rate_=rate;amp_.prepare(rate);contour_.prepare(rate);setQuality(factor);setSeed(1,index);
}
void MonoVoice::setQuality(unsigned factor) noexcept {
  factor_=factor;
  const std::array<double,3> corners{80,800,8000};
  for(unsigned i=0;i<3;i++)pinkPole_[i]=dsp::exp(-2*dsp::pi*corners[i]/(rate_*factor_));
}
void MonoVoice::setSeed(std::uint32_t seed,unsigned index) noexcept {
  seed_=seed;index_=index;
  genes_.seed(seed,index);random_=voiceSeed(seed,index);driftRandom_=voiceSeed(seed^0x85ebca6bu,index);drift_=driftTarget_=driftStep_=0;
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
void MonoVoice::noteOn(unsigned note,unsigned velocity,bool legato,const Values& p) noexcept {
  configure(p);note_=note;velocity_=velocity;glideFrom_=pitch_;glideTo_=note;glideFrame_=0;
  double time=get(p,Param::voice_glide);
  if(get(p,Param::voice_glidelegato)>0.5&&!legato)time=0;
  if(get(p,Param::voice_glidemode)>0.5)time*=std::abs(glideTo_-glideFrom_)/12;
  glideFrames_=static_cast<std::uint64_t>(time*rate_);
  if(!hasPitch_||!glideFrames_){pitch_=note;glideFrames_=0;}hasPitch_=true;
  if(get(p,Param::osc_reset)>0.5&&!legato)for(auto& osc:oscillators_)osc.reset();
  const bool retrigger=!legato||(get(p,Param::voice_mode)!=1&&get(p,Param::voice_retrigger)<0.5);
  amp_.noteOn(retrigger);contour_.noteOn(retrigger);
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
  ampLevel_=amp*(1-get(p,Param::ampenv_velocity)*(1-velocity))*expression_.volume*(1+expression_.pressure*get(p,Param::midi_pressure)*0.5)*(1+genes_.gain*dna*get(p,Param::dna_vca)*0.05);
  const double contour=env*(1-get(p,Param::filterenv_velocity)*(1-velocity));
  const double master=get(p,Param::master_tune)*0.01,played=pitch_+expression_.bend+detune_*0.01;
  const std::array<double,13> frequencyInputs{played,master,get(p,Param::master_reference),get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range),get(p,Param::osc2_tune),get(p,Param::osc3_tune),get(p,Param::osc3_keyboard),get(p,Param::osc3_lowrate),dna,get(p,Param::dna_tuning),detune_};
  if(frequencyInputs!=frequencyInputs_){
    frequencyInputs_=frequencyInputs;
    const std::array<double,3> ranges{get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range)},tunings{0,get(p,Param::osc2_tune),get(p,Param::osc3_tune)};
    for(unsigned i=0;i<3;i++){
      const double note=i==2?69+(played-69)*get(p,Param::osc3_keyboard):played;
      frequencies_[i]=get(p,Param::master_reference)*dsp::exp2((note-69+master+tunings[i]+genes_.tuning[i]*dna*get(p,Param::dna_tuning)*0.06)/12+std::min(ranges[i],4.0)-2);
    }
    if(ranges[2]>4)frequencies_[2]=frequencies_[2]*(5-ranges[2])+get(p,Param::osc3_lowrate)*(ranges[2]-4);
  }
  const std::array<Param,3> shapes{Param::osc1_shape,Param::osc2_shape,Param::osc3_shape},widths{Param::osc1_width,Param::osc2_width,Param::osc3_width};
  const double asymmetry=dna*get(p,Param::dna_asymmetry)*0.05*(1+genes_.asymmetry*0.1),curvature=dna*get(p,Param::dna_curvature)*0.25;
  const std::array<double,8> shapeInputs{get(p,shapes[0]),get(p,shapes[1]),get(p,shapes[2]),get(p,widths[0]),get(p,widths[1]),get(p,widths[2]),asymmetry,curvature};
  if(shapeInputs!=shapeInputs_){shapeInputs_=shapeInputs;for(unsigned i=0;i<3;i++){shapes_[i]=dsp::Oscillator::Shape::from(get(p,shapes[i]),get(p,widths[i]),definition(widths[i]).minimum,definition(widths[i]).maximum);shapes_[i].analog(asymmetry,curvature);}}
  levels_={get(p,Param::mixer_osc1)*get(p,Param::mixer_osc1_enabled)*0.25,get(p,Param::mixer_osc2)*get(p,Param::mixer_osc2_enabled)*0.25,get(p,Param::mixer_osc3)*get(p,Param::mixer_osc3_enabled)*0.25,get(p,Param::mixer_noise)*get(p,Param::mixer_noise_enabled)*0.25,get(p,Param::mixer_fifth)*get(p,Param::mixer_fifth_enabled)*0.25};
  const double offset=genes_.filter*dna*get(p,Param::dna_filter)*0.08+expression_.slide*get(p,Param::midi_slide);
  const std::array<double,10> filterInputs{played,master,get(p,Param::master_reference),get(p,Param::filter_cutoff),get(p,Param::filter_contour),get(p,Param::filter_keytrack),contour,offset,get(p,Param::filter2_cutoff),get(p,Param::filter2_keytrack)};
  if(filterInputs!=filterInputs_){filterInputs_=filterInputs;
  const double ref=get(p,Param::master_reference)/definition(Param::master_reference).initial;
  const double key=(played-69+master)/12+(ref==1?0:std::log2(ref));
  cutoff_=std::clamp(get(p,Param::filter_cutoff)*dsp::exp2(get(p,Param::filter_contour)*contour+get(p,Param::filter_keytrack)*key+offset),static_cast<double>(definition(Param::filter_cutoff).minimum),static_cast<double>(definition(Param::filter_cutoff).maximum));
  secondCutoff_=std::clamp(get(p,Param::filter2_cutoff)*dsp::exp2(get(p,Param::filter2_keytrack)*key+offset),static_cast<double>(definition(Param::filter2_cutoff).minimum),static_cast<double>(definition(Param::filter2_cutoff).maximum));
  }
}
double MonoVoice::tickOversampled(const Values& p,double external) noexcept {
  const double osRate=rate_*factor_;
  const double source=oscillators_[2].tick(frequencies_[2]*driftMultiplier_/osRate,shapes_[2]);
  const double increment=std::clamp(frequencies_[0]*driftMultiplier_*(1+get(p,Param::osc1_fm)*source)/osRate,-0.45,0.45);
  const double sync=get(p,Param::osc2_sync)>0.5?oscillators_[0].wrapFraction(increment):-1;
  const double one=oscillators_[0].tick(increment,shapes_[0]),two=oscillators_[1].tick(frequencies_[1]*driftMultiplier_/osRate,shapes_[1],sync);
  const double fifth=levels_[4]>0?dsp::soft(feedback_)*(1-get(p,Param::input_source))+external*get(p,Param::input_source):0;
  const double mixed=dsp::mixerSaturation(one*levels_[0]+two*levels_[1]+source*levels_[2]+noise(get(p,Param::noise_color))*levels_[3]+fifth*levels_[4]);
  double filtered=ladder_.tick(mixed*(1+get(p,Param::filter_drive)*0.35),cutoff_,get(p,Param::filter_emphasis),get(p,Param::filter_basscomp),osRate,get(p,Param::filter_mode));
  const double routing=get(p,Param::filter2_routing);
  if(routing>0){const double parallel=std::max(0.0,routing-1);const double second=filter2_.tick(filtered+(mixed-filtered)*parallel,secondCutoff_,get(p,Param::filter2_resonance),osRate,get(p,Param::filter2_mode));filtered=routing<=1?filtered+(second-filtered)*routing:second+(filtered-second)*parallel*0.5;}else filter2_.reset();
  feedback_=dsp::flush(filtered);
  return dsp::soft(filtered*ampLevel_*0.5)*3.2;
}
void MonoVoice::idleFrame(const Values& p) noexcept {
  beginFrame(p);
  for(unsigned i=0;i<3;i++)oscillators_[i].skip(std::clamp(frequencies_[i]*driftMultiplier_/(rate_*factor_),-0.45,0.45)*factor_);
}
}

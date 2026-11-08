#include "MonoVoice.h"
#include "../dsp/Mixer.h"
namespace natura {
namespace {
double get(const Values& p,Param key) noexcept { return p[index(key)]; }
}
void MonoVoice::prepare(double rate,unsigned factor) noexcept {
  *this=MonoVoice{};rate_=rate;factor_=factor;
  amp_.prepare(rate);contour_.prepare(rate);ladder_.reset();decimator_.reset();
  for(auto& oscillator:oscillators_)oscillator.reset();
  const std::array<double,3> corners{80,800,8000};
  for(unsigned i=0;i<3;i++)pinkPole_[i]=dsp::exp(-2*dsp::pi*corners[i]/(rate*factor));
  dcPole_=dsp::exp(-2*dsp::pi*2.5/rate);
}
void MonoVoice::configure(const Values& p) noexcept {
  const double ampRelease=get(p,Param::ampenv_releasetie)>0.5?get(p,Param::ampenv_decay):get(p,Param::ampenv_release);
  const double filterRelease=get(p,Param::filterenv_releasetie)>0.5?get(p,Param::filterenv_decay):get(p,Param::filterenv_release);
  const auto curve=static_cast<unsigned>(std::round(get(p,Param::voice_curve)));
  amp_.configure(get(p,Param::ampenv_attack),get(p,Param::ampenv_decay),get(p,Param::ampenv_sustain),ampRelease,curve);
  contour_.configure(get(p,Param::filterenv_attack),get(p,Param::filterenv_decay),get(p,Param::filterenv_sustain),filterRelease,curve);
}
void MonoVoice::noteOn(unsigned note,unsigned velocity,bool legato,const Values& p) noexcept {
  configure(p);note_=note;velocity_=velocity;
  glideFrom_=pitch_;glideTo_=note;glideFrame_=0;
  double time=get(p,Param::voice_glide);
  if(get(p,Param::voice_glidelegato)>0.5 && !legato)time=0;
  if(get(p,Param::voice_glidemode)>0.5)time*=std::abs(glideTo_-glideFrom_)/12;
  glideFrames_=static_cast<std::uint64_t>(time*rate_);
  if(!hasPitch_ || !glideFrames_){pitch_=note;glideFrames_=0;}
  hasPitch_=true;
  if(get(p,Param::osc_reset)>0.5 && !legato)for(auto& osc:oscillators_)osc.reset();
  const bool retrigger=!legato || get(p,Param::voice_retrigger)<0.5;
  amp_.noteOn(retrigger);contour_.noteOn(retrigger);
}
double MonoVoice::noise(bool pink) noexcept {
  random_^=random_<<13;random_^=random_>>17;random_^=random_<<5;
  const double white=static_cast<double>(random_)/2147483648.0-1;
  if(!pink)return white;
  double output=white*0.1;
  for(unsigned i=0;i<3;i++){pinkState_[i]=white+(pinkState_[i]-white)*pinkPole_[i];output+=pinkState_[i];}
  return output*0.8;
}
double MonoVoice::tick(const Values& NATURA_RESTRICT p) noexcept {
  if((clock_++&15)==0)configure(p);
  if(glideFrame_<glideFrames_){
    const double u=static_cast<double>(++glideFrame_)/glideFrames_;
    pitch_=glideFrom_+(glideTo_-glideFrom_)*(1-dsp::exp(-5*u))/(1-dsp::exp(-5));
  }else pitch_=glideTo_;
  const double filterEnvelope=contour_.tick(),ampEnvelope=amp_.tick();
  const double velocity=static_cast<double>(velocity_)/127;
  const double amp=ampEnvelope*(1-get(p,Param::ampenv_velocity)*(1-velocity));
  const double contour=filterEnvelope*(1-get(p,Param::filterenv_velocity)*(1-velocity));
  const double oversampledRate=rate_*factor_;
  const double masterSemitones=get(p,Param::master_tune)*0.01;
  const std::array<double,10> frequencyInputs {pitch_,masterSemitones,get(p,Param::master_reference),
    get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range),
    get(p,Param::osc2_tune),get(p,Param::osc3_tune),get(p,Param::osc3_keyboard),get(p,Param::osc3_lowrate)};
  if(frequencyInputs!=frequencyInputs_){
    frequencyInputs_=frequencyInputs;
    const std::array<double,3> ranges {get(p,Param::osc1_range),get(p,Param::osc2_range),get(p,Param::osc3_range)};
    const std::array<double,3> tunings {0,get(p,Param::osc2_tune),get(p,Param::osc3_tune)};
    for(unsigned i=0;i<3;i++){
      const double note=i==2?69+(pitch_-69)*get(p,Param::osc3_keyboard):pitch_;
      frequencies_[i]=get(p,Param::master_reference)*dsp::exp2((note-69+masterSemitones+tunings[i])/12+std::min(ranges[i],4.0)-2);
    }
    if(ranges[2]>4)frequencies_[2]=frequencies_[2]*(5-ranges[2])+get(p,Param::osc3_lowrate)*(ranges[2]-4);
  }
  const std::array<Param,3> shapes {Param::osc1_shape,Param::osc2_shape,Param::osc3_shape};
  const std::array<Param,3> widths {Param::osc1_width,Param::osc2_width,Param::osc3_width};
  const std::array<double,6> shapeInputs {get(p,shapes[0]),get(p,shapes[1]),get(p,shapes[2]),get(p,widths[0]),get(p,widths[1]),get(p,widths[2])};
  if(shapeInputs!=shapeInputs_){
    shapeInputs_=shapeInputs;
    for(unsigned i=0;i<3;i++)shapes_[i]=dsp::Oscillator::Shape::from(get(p,shapes[i]),get(p,widths[i]),definition(widths[i]).minimum,definition(widths[i]).maximum);
  }
  const std::array<double,4> levels {
    get(p,Param::mixer_osc1)*get(p,Param::mixer_osc1_enabled)*0.25,
    get(p,Param::mixer_osc2)*get(p,Param::mixer_osc2_enabled)*0.25,
    get(p,Param::mixer_osc3)*get(p,Param::mixer_osc3_enabled)*0.25,
    get(p,Param::mixer_noise)*get(p,Param::mixer_noise_enabled)*0.25
  };
  const std::array<double,7> filterInputs {pitch_,masterSemitones,get(p,Param::master_reference),get(p,Param::filter_cutoff),get(p,Param::filter_contour),get(p,Param::filter_keytrack),contour};
  if(filterInputs!=filterInputs_){
    filterInputs_=filterInputs;
    const double reference=get(p,Param::master_reference)/definition(Param::master_reference).initial;
    const double keyOctaves=(pitch_-69+masterSemitones)/12+(reference==1?0:std::log2(reference));
    cutoff_=std::clamp(get(p,Param::filter_cutoff)*dsp::exp2(
      get(p,Param::filter_contour)*contour+get(p,Param::filter_keytrack)*keyOctaves),
      static_cast<double>(definition(Param::filter_cutoff).minimum),static_cast<double>(definition(Param::filter_cutoff).maximum));
  }
  std::array<double,8> output{};
  const double drive=get(p,Param::master_drive),driveGain=1+drive*0.6;
  const double driveCompensation=drive>0?1/(1+drive*0.1):1;
  const double driveWet=std::min(drive,1.0),limiter=get(p,Param::master_limiter);
  for(unsigned sub=0;sub<factor_;sub++){
    const double source=oscillators_[2].tick(frequencies_[2]/oversampledRate,shapes_[2]);
    const double increment=std::clamp(frequencies_[0]*(1+get(p,Param::osc1_fm)*source)/oversampledRate,-0.45,0.45);
    const double sync=get(p,Param::osc2_sync)>0.5?oscillators_[0].wrapFraction(increment):-1;
    const double one=oscillators_[0].tick(increment,shapes_[0]);
    const double two=oscillators_[1].tick(frequencies_[1]/oversampledRate,shapes_[1],sync);
    const double sum=one*levels[0]+two*levels[1]+source*levels[2]+noise(get(p,Param::noise_color)>0.5)*levels[3];
    const double mixed=dsp::mixerSaturation(sum);
    const double filtered=ladder_.tick(mixed*(1+get(p,Param::filter_drive)*0.35),cutoff_,
      get(p,Param::filter_emphasis),get(p,Param::filter_basscomp),oversampledRate,get(p,Param::filter_mode));
    double sample=dsp::soft(filtered*amp*0.5)*3.2;
    if(drive>0)sample+=(dsp::soft(sample*driveGain)*driveCompensation-sample)*driveWet;
    sample*=get(p,Param::master_volume);
    constexpr double ceiling=0.9660508789898133;
    if(limiter>0){const double limited=ceiling*dsp::soft(sample/ceiling);sample=limiter==1?limited:sample+(limited-sample)*limiter;}
    output[sub]=sample;
  }
  const double sample=decimator_.tick(output,factor_);
  const double blocked=sample-lastInput_+dcPole_*lastOutput_;
  lastInput_=sample;lastOutput_=dsp::flush(blocked);
  return lastOutput_;
}
}

#pragma once
#include "Document.h"
#include "../selection/SoundFitness.h"
namespace natura::patch {
inline constexpr std::array<std::string_view,64> factoryNames{
  "Tar Pit","Survival Bass","Root Pressure","Basalt Heart","Deep Burrow","Subspecies","Fossil Fuel","Tectonic Weight",
  "Apex Predator","Solar Spine","Amber Fang","Canopy Call","Iron Pollen","Bright Adaptation","Flint Signal","First Flight",
  "Primordial Soup","Fern Cathedral","Spore Cloud","Moss Horizon","Living Canopy","Ancient Rain","Slow Bloom","Glacial Air",
  "Missing Link","River Pebbles","Seed Piano","Amber Keys","Copper Petal","Mineral Bells",
  "Galapagos Pluck","Dew Point","Bristlecone","Seed Scatter","Acorn Spark","Glass Fern",
  "Fossil Brass","Golden Horn","Copper Herd","Dawn Fanfare",
  "Mycelium Strings","Silk Canopy","Tidal Bow","Vine Choir",
  "Cambrian Burst","Natural Born Groove","Spiral Colony","Night Pollinator","Root Circuit","Wild Recurrence",
  "Pebble Strike","Hollow Log","Seed Rattle","Volcanic Drum",
  "Meteor Dust","Electric Spores","Ice Fracture","Swarm Beacon","Erosion Field",
  "Deep Time","Mantle Drift","Ocean Floor","Still Organism","Magnetic Earth"};
inline constexpr std::array<std::string_view,11> factoryCategories{"Bass","Lead","Pad","Keys","Pluck","Brass","Strings","Sequence","Percussion","FX","Drone"};
inline constexpr std::array<unsigned,11> categoryCounts{8,8,8,6,6,4,4,6,4,5,5};
inline constexpr std::array<std::string_view,11> recipes{
 "A low-register saw and pulse pair, a short ladder contour and restrained drive. Timbre opens the weight into a growl.",
 "A focused saw lead with a second oscillator, legato movement and a bright contour. Motion adds slow pitch character.",
 "An eight-voice detuned bed with a soft attack, stereo spread and a long release. Tail extends the chord's release.",
 "A polyphonic triangle-and-pulse keyboard with a rounded onset and a falling filter contour. Contour sets the note's bloom.",
 "A short pluck with a fast filter envelope, tuned oscillator color and small delay reflections. Play sparse notes for clear tails.",
 "Two saws with a shaped brass onset, polyphonic voices and a resonant middle. Timbre controls the horn's open edge.",
 "A layered polyphonic pulse-and-saw string sound, gentle ensemble and slow motion. Tail lengthens the hanging release.",
 "A compact rhythmic recipe with velocity accents and a repeating melodic cell. The demo includes slides and uneven gates.",
 "A pitched analog percussion recipe made from oscillator contour, FM and filtered noise. No samples are used.",
 "A synthetic texture combining a pitched core, colored noise and modulation. Motion changes the rate of the moving texture.",
 "A sustained low triangle-and-saw organism with slow contours, subtle drift and a long atmospheric release."};
inline unsigned factoryCategory(unsigned index,unsigned& variant){unsigned start=0;for(unsigned c=0;c<categoryCounts.size();c++){if(index<start+categoryCounts[c]){variant=index-start;return c;}start+=categoryCounts[c];}variant=0;return 0;}
inline bool factoryRecipe(unsigned index,Document& d){
  if(index>=factoryNames.size())return false;std::destroy_at(&d);std::construct_at(&d);Documents::initialize(d);unsigned v=0;const auto c=factoryCategory(index,v);auto& s=d.session;
  d.metadata.id="factory-"+(index<10?std::string("0"):std::string{})+std::to_string(index);d.metadata.name=factoryNames[index];d.metadata.category=factoryCategories[c];d.metadata.description=recipes[c];d.metadata.description+=" Recipe variation "+std::to_string(v+1)+" changes oscillator color, register and contour.";d.metadata.createdAt="2026-11-10";d.metadata.tags={c==1||c==9?"Bright":"Warm",c==2||c==3||c==5||c==6?"Poly":"Mono","Mod Wheel"};s.seed=123+index;s.patch=0;
  s.mappingScope=scopeId(d.metadata.id);
  const auto set=[&](Param id,double value){const auto i=natura::index(id);s.values[i]=static_cast<float>(std::clamp(value,double(parameters[i].minimum),double(parameters[i].maximum)));};
  set(Param::voice_dna,.12+.025*v);set(Param::filter_cutoff,550+v*240);set(Param::filter_contour,1.6);set(Param::filterenv_attack,.005);set(Param::filterenv_decay,.18+.035*v);set(Param::filterenv_sustain,.15);set(Param::ampenv_attack,.005);set(Param::ampenv_decay,.35);set(Param::ampenv_sustain,.65);set(Param::ampenv_release,.12+.025*v);set(Param::mixer_osc1,4);set(Param::mixer_osc2,1.5+.15*v);set(Param::osc2_tune,(v%2?-1:1)*(.02+.01*v));set(Param::osc2_shape,v%2?4:2);set(Param::osc1_width,.28+.06*v);set(Param::lfo1_rate,.18+.08*v);
  if(c==0){set(Param::osc1_range,1);set(Param::osc2_range,1);set(Param::filter_cutoff,220+v*65);set(Param::filter_emphasis,2.5+.35*v);set(Param::filter_drive,.8+.2*v);set(Param::filter_contour,2.5);}
  if(c==1){set(Param::filter_cutoff,1500+v*550);set(Param::filter_emphasis,2+.3*v);set(Param::voice_glide,.025+.01*v);set(Param::voice_glidelegato,1);if(v==4||v==6){set(Param::osc2_sync,1);set(Param::osc2_tune,4+v*.3);}}
  if(c==2||c==3||c==5||c==6){set(Param::voice_mode,2);set(Param::voice_polyphony,8);set(Param::voice_spread,.7);set(Param::osc2_tune,-.04-.01*v);}
  // Recipe values are in physical units. Rack mix controls take percentages.
  if(c==2||c==6){set(Param::ampenv_attack,.08+.025*v);set(Param::ampenv_release,.7+.08*v);set(Param::filterenv_attack,.12+.02*v);set(Param::filterenv_sustain,.5);set(Param::fx_ensemble_enabled,1);set(Param::fx_ensemble_mix,22);set(Param::fx_reverb_enabled,1);set(Param::fx_reverb_mix,12);}
  // Reduce pitch excursion on four pads and strings so chords and the C3
  // audition both meet the level targets at the same output gain.
  if(c==2&&v<2)set(Param::fx_ensemble_depth,30);
  if(c==6&&(v==0||v==2))set(Param::fx_ensemble_depth,20);
  if(c==3||c==4){set(Param::osc1_shape,v%2?0:1);set(Param::osc1_fm,.15+.15*v);set(Param::filter_cutoff,1800+v*700);set(Param::filter_contour,2.2);set(Param::filterenv_decay,.12+.02*v);set(Param::ampenv_decay,.18+.03*v);set(Param::ampenv_sustain,.18);set(Param::ampenv_release,.18);set(Param::fx_delay_enabled,1);set(Param::fx_delay_mix,10);}
  // Give Missing Link a longer body to meet loudness targets while preserving attack headroom.
  if(c==3&&v==0)set(Param::ampenv_decay,.28);
  if(c==5){set(Param::ampenv_attack,.025+.01*v);set(Param::filterenv_attack,.04);set(Param::filter_contour,2.6);set(Param::filter_cutoff,1300+v*450);set(Param::mixer_osc2,3);}
  if(c==6){set(Param::osc1_shape,4);set(Param::osc1_width,.4);set(Param::filter_cutoff,1700+v*400);}
  if(c==7){set(Param::filter_emphasis,4+.25*v);set(Param::filter_contour,3);set(Param::filterenv_decay,.11+.02*v);set(Param::ampenv_sustain,.4);set(Param::fx_delay_enabled,1);set(Param::fx_delay_mix,10);}
  if(c==8){set(Param::osc1_shape,0);set(Param::osc1_range,1+v%2);set(Param::osc1_fm,.3+.25*v);set(Param::mixer_noise_enabled,1);set(Param::mixer_noise,.15+.1*v);set(Param::filter_contour,4);set(Param::filterenv_decay,.07+.02*v);set(Param::ampenv_decay,.11+.025*v);set(Param::ampenv_sustain,.15);set(Param::ampenv_release,.08);set(Param::mixer_osc2,0);}
  if(c==9){set(Param::osc1_fm,.5+v*.25);set(Param::mixer_noise_enabled,1);set(Param::mixer_noise,.4+.15*v);set(Param::filter_mode,v%2);set(Param::filter_cutoff,1200+v*900);set(Param::fx_phaser_enabled,1);set(Param::fx_phaser_mix,25);set(Param::ampenv_release,.7);}
  if(c==10){set(Param::osc1_shape,0);set(Param::osc1_range,1);set(Param::osc2_range,1);set(Param::ampenv_attack,.03+.01*v);set(Param::ampenv_sustain,.8);set(Param::ampenv_release,1.2);set(Param::filterenv_attack,.3);set(Param::filterenv_sustain,.6);set(Param::filter_cutoff,600+v*180);set(Param::fx_reverb_enabled,1);set(Param::fx_reverb_mix,10);}
  set(Param::clock_tempo,c==0?104:c==7?126:112);set(Param::seq_enabled,1);
  constexpr std::array<Param,4> targets{Param::filter_cutoff,Param::filter_contour,Param::lfo1_rate,Param::ampenv_release};constexpr std::array<std::string_view,4> labels{"Timbre","Contour","Motion","Tail"};
  for(unsigned m=0;m<4;m++){const auto i=natura::index(targets[m]);const double center=mod::normalized(i,s.values[i]),low=std::max(0.,center-.2),high=std::min(1.,center+.2);s.plan.setMacro(m,0,i,low,high,(low+high)*.5);s.plan.label(m,labels[m].data(),labels[m].size());s.values[natura::index(Param::macro1_value)+m]=.5;}
  s.plan.setRoute(0,static_cast<unsigned>(mod::Source::Lfo1),natura::index(Param::osc1_pitch),0,0);set(Param::matrix1_amount,.004);
  s.plan.setRoute(1,static_cast<unsigned>(mod::Source::Wheel),natura::index(Param::filter_cutoff),0,0);set(Param::matrix2_amount,.25);
  auto& p=s.patterns[0];p.set(static_cast<unsigned>(seq::PatternField::length),16);p.set(static_cast<unsigned>(seq::PatternField::poly),c==2||c==3||c==5||c==6?1:0);
  constexpr std::array<int,8> notes{0,7,12,3,10,7,5,0};for(unsigned st=0;st<16;st++){auto& step=p.steps[st];const bool pad=c==2||c==6||c==10;step.set(static_cast<unsigned>(seq::StepField::on),pad?st%8==0:c==7?st%4!=2:st%2==0);const unsigned note=(c==0||c==8?36u:48u)+notes[(st/2+v)%notes.size()];step.set(static_cast<unsigned>(seq::StepField::note),note);step.set(static_cast<unsigned>(seq::StepField::velocity),st%4==0?100:82);step.set(static_cast<unsigned>(seq::StepField::gate),pad?100:c==4?45:65);step.set(static_cast<unsigned>(seq::StepField::accent),c==7&&st%4==0?1:0);step.set(static_cast<unsigned>(seq::StepField::slide),c==7&&st%4==3?1:0);if(c==2||c==5||c==6){step.noteCount=3;step.notes={note,note+3,note+7,note+12};}}
  return SessionCodec::validate(s);
}
// Normalize recipes using both C3 and their demo, then rerender the exact
// saved float trim. No master-volume changes and no post-render normalization.
inline bool factoryNormalize(Document& d,Engine& engine,selection::SoundFitness& meter){
  double gainLow=0,gainHigh=1e9,averageLufs=0,target=0;for(unsigned c=0;c<selection::categoryNames.size();c++)if(d.metadata.category==selection::categoryNames[c])target=selection::categoryLufsTargets[c];
  for(bool demo:{false,true}){if(!meter.begin(engine,d.session,48000,demo))return false;while(meter.render(engine)){}const double peak=meter.value(0),pre=meter.value(2),lufs=meter.value(7);if(peak<=0||meter.value(3)>selection::maximumDc)return false;averageLufs+=lufs*.5;gainLow=std::max({gainLow,std::pow(10.,(selection::factoryPeakMinimumDb+.1)/20)/peak,std::pow(10.,(target-2.9-lufs)/20)});gainHigh=std::min({gainHigh,std::pow(10.,-1.5/20)/std::max(peak,pre),std::pow(10.,(target+2.9-lufs)/20)});}
  const auto i=natura::index(Param::selection_gain);if(gainLow>gainHigh||gainLow>parameters[i].maximum||gainHigh<parameters[i].minimum)return false;d.session.values[i]=static_cast<float>(std::clamp(std::pow(10.,(target-averageLufs)/20),std::max(gainLow,double(parameters[i].minimum)),std::min(gainHigh,double(parameters[i].maximum))));
  for(unsigned pass=0;pass<4;pass++){
    double raise=1,lower=1;bool passed=true;
    for(bool demo:{false,true}){if(!meter.begin(engine,d.session,48000,demo))return false;while(meter.render(engine)){}const auto peak=meter.value(0),pre=meter.value(2),lufs=meter.value(7);if(meter.value(3)>selection::maximumDc||peak<=0)return false;if(!meter.value(5)||peak<std::pow(10.,selection::factoryPeakMinimumDb/20)||std::abs(lufs-target)>3)passed=false;if(peak<std::pow(10.,selection::factoryPeakMinimumDb/20))raise=std::max(raise,std::pow(10.,selection::factoryPeakMinimumDb/20)*1.001/peak);if(lufs<target-3)raise=std::max(raise,std::pow(10.,(target-2.99-lufs)/20));if(pre>std::pow(10.,selection::peakMaximumDb/20))lower=std::min(lower,std::pow(10.,selection::peakMaximumDb/20)*.999/pre);if(lufs>target+3)lower=std::min(lower,std::pow(10.,(target+2.99-lufs)/20));}
    if(passed)return true;if(raise>1&&lower<1)return false;const double gain=d.session.values[i]*(raise>1?raise:lower);if(gain<parameters[i].minimum||gain>parameters[i].maximum)return false;d.session.values[i]=static_cast<float>(gain);
  }return false;
}
}

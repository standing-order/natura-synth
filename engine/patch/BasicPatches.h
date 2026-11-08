#pragma once
#include "../voice/MonoVoice.h"
#include <array>
namespace natura {
struct Change { Param id; double value; };
struct BasicPatch { const char* name; const char* description; const Change* changes; unsigned count; };
inline constexpr std::array<Change,0> initChanges{};
inline constexpr auto bassChanges=std::to_array<Change>({
  {Param::osc1_range,1},{Param::mixer_osc1,6},{Param::osc2_range,1},{Param::mixer_osc2,2},
  {Param::osc2_tune,-0.04},{Param::filter_cutoff,240},{Param::filter_emphasis,4},
  {Param::filter_contour,3},{Param::filterenv_decay,0.22},{Param::filterenv_sustain,0},
  {Param::ampenv_decay,0.4},{Param::ampenv_sustain,0.7},{Param::filter_drive,1.5}
});
inline constexpr auto pulseChanges=std::to_array<Change>({
  {Param::osc1_shape,4},{Param::mixer_osc1,5},{Param::filter_cutoff,900},{Param::filter_emphasis,5.5},
  {Param::filter_contour,3},{Param::filterenv_attack,0.001},{Param::filterenv_decay,0.18},
  {Param::filterenv_sustain,0},{Param::ampenv_attack,0.001},{Param::ampenv_decay,0.3},
  {Param::ampenv_sustain,0.2},{Param::ampenv_release,0.15}
});
inline constexpr auto brassChanges=std::to_array<Change>({
  {Param::mixer_osc1,4},{Param::mixer_osc2,3},{Param::osc2_tune,0.07},
  {Param::filter_cutoff,1100},{Param::filter_contour,2.5},{Param::filterenv_attack,0.07},
  {Param::filterenv_decay,0.3},{Param::filterenv_sustain,0.5},{Param::ampenv_attack,0.035},
  {Param::ampenv_release,0.2}
});
inline constexpr auto triangleChanges=std::to_array<Change>({
  {Param::osc1_shape,0},{Param::mixer_osc1,3},{Param::filter_cutoff,18000},{Param::filter_contour,0},
  {Param::filter_emphasis,0},{Param::ampenv_attack,0.008},{Param::ampenv_decay,0.6},
  {Param::ampenv_sustain,0.5},{Param::ampenv_release,0.6}
});
inline constexpr auto syncChanges=std::to_array<Change>({
  {Param::mixer_osc1,0},{Param::mixer_osc2,5},{Param::osc2_sync,1},{Param::osc2_tune,7},
  {Param::osc2_range,3},{Param::filter_cutoff,5500},{Param::filter_emphasis,2},
  {Param::filter_contour,1},{Param::voice_glide,0.08},{Param::voice_glidelegato,1}
});
inline constexpr auto fmChanges=std::to_array<Change>({
  {Param::osc1_shape,0},{Param::osc3_shape,0},{Param::osc3_tune,7},{Param::osc3_range,2},
  {Param::osc1_fm,2},{Param::mixer_osc1,4.5},{Param::filter_cutoff,2800},
  {Param::filter_emphasis,3},{Param::filter_contour,2},{Param::filter_drive,1}
});
inline constexpr auto tideChanges=std::to_array<Change>({
  {Param::osc1_shape,1},{Param::mixer_osc2,3},{Param::osc2_tune,-0.06},
  {Param::osc3_shape,0},{Param::osc3_range,1},{Param::mixer_osc3,1.5},
  {Param::filter_cutoff,700},{Param::filter_contour,3},{Param::filterenv_attack,1.4},
  {Param::filterenv_decay,1.8},{Param::filterenv_sustain,0.65},
  {Param::ampenv_attack,0.8},{Param::ampenv_release,1.8},{Param::voice_retrigger,1}
});
inline constexpr auto choirChanges=std::to_array<Change>({
  {Param::voice_mode,2},{Param::voice_polyphony,8},{Param::voice_spread,0.8},{Param::voice_dna,0.55},
  {Param::mixer_osc2,2.5},{Param::osc2_tune,-0.03},{Param::filter_cutoff,1400},{Param::filter_contour,1.5},
  {Param::ampenv_attack,0.08},{Param::ampenv_release,0.6},{Param::filterenv_attack,0.16}
});
inline constexpr auto orbitChanges=std::to_array<Change>({
  {Param::voice_mode,3},{Param::unison_count,4},{Param::unison_detune,24},{Param::voice_spread,0.9},
  {Param::osc1_shape,1},{Param::mixer_osc2,2},{Param::filter_cutoff,2400},{Param::filter_contour,1},
  {Param::ampenv_attack,0.012},{Param::ampenv_release,0.3}
});
inline constexpr auto understoryChanges=std::to_array<Change>({
  {Param::voice_mode,1},{Param::voice_glide,0.06},{Param::voice_glidelegato,1},
  {Param::osc1_range,1},{Param::mixer_osc1,5},{Param::mixer_fifth_enabled,1},{Param::mixer_fifth,6},
  {Param::filter_cutoff,600},{Param::filter_emphasis,6},{Param::filter_contour,2},{Param::dna_curvature,0.5}
});
inline constexpr auto crossCurrentChanges=std::to_array<Change>({
  {Param::voice_mode,2},{Param::voice_polyphony,8},{Param::midi_mpe,1},{Param::voice_spread,0.6},
  {Param::osc1_shape,3},{Param::filter_cutoff,6000},{Param::filter_contour,0},
  {Param::filter2_routing,1},{Param::filter2_mode,1},{Param::filter2_cutoff,1500},
  {Param::filter2_resonance,4},{Param::ampenv_attack,0.02},{Param::ampenv_release,0.4}
});
template<std::size_t N> constexpr BasicPatch basic(const char* name,const char* description,const std::array<Change,N>& c) { return {name,description,c.data(),N}; }
inline constexpr std::array<BasicPatch,12> basicPatches {{
  basic("First Light","One open saw voice: the baseline core tone.",initChanges),
  basic("Deep Current","Two low oscillators, a driven ladder and a falling contour.",bassChanges),
  basic("Copper Pulse","A wide pulse pluck with a resonant filter bite.",pulseChanges),
  basic("Contour Brass","Two saws with a rounded attack and bright opening contour.",brassChanges),
  basic("Glass Triangle","A clean triangle with a long, gentle tail.",triangleChanges),
  basic("Hard Sun","A hard-synced lead with legato glide.",syncChanges),
  basic("Zero Crossing","Through-zero frequency modulation from oscillator three.",fmChanges),
  basic("Slow Tide","A breathing mono texture with three oscillators.",tideChanges),
  basic("Forest Choir","Eight seeded voice cards spread into a warm, slowly opening chord.",choirChanges),
  basic("Orbit","Four detuned, randomly phased voices on each mono note.",orbitChanges),
  basic("Understory","A legato bass thickened by bounded post-filter feedback.",understoryChanges),
  basic("Cross Current","Polyphonic bandpass Filter 2, ready for independent MPE expression.",crossCurrentChanges)
}};
inline double basicValue(unsigned patch,unsigned parameter) noexcept {
  if(patch>=basicPatches.size() || parameter>=parameters.size())return 0;
  double value=parameters[parameter].initial;
  for(unsigned i=0;i<basicPatches[patch].count;i++)if(index(basicPatches[patch].changes[i].id)==parameter)value=basicPatches[patch].changes[i].value;
  return value;
}
inline constexpr std::array<const char*,13> auditionNames {"C3","C#3","D3","D#3","E3","F3","F#3","G3","G#3","A3","A#3","B3","C4"};
inline constexpr std::array<unsigned,13> auditionNotes {48,49,50,51,52,53,54,55,56,57,58,59,60};
}

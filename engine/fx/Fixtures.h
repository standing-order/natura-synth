#pragma once
#include "generated/Effects.h"
namespace natura::fx {
struct Fixture {const char* name;const char* description;unsigned sequence;};
inline constexpr std::array<Fixture,10> fixtures {{
  {"Four Embers","Tube, Transistor, Tape and Fuzz alternate every four steps; output matched by autogain.",0},
  {"Fern Choir","Chorus I, Chorus II and three-phase Strings alternate over four-note chords.",3},
  {"Turning Fronds","Four, eight and twelve all-pass stages alternate over a steady phrase.",0},
  {"Echo Species","Tape, BBD and Digital alternate; synced stereo repeats continue after Stop.",0},
  {"Coiled Rain","Three dispersive springs, transient drip and a released tail.",0},
  {"Copper Pool","Eight-line Plate over eight voices; listen for the predelay and dense tail.",3},
  {"Canopy Hall","Sixteen-line Hall over eight voices; a wide, damped decay.",3},
  {"Carved Bark","Low and high shelves, a mid cut and band limits shape the dry phrase.",0},
  {"Soft Gravity","Linked soft-knee compression; a quiet threshold and makeup lift the phrase.",0},
  {"Living Canopy","Eight voices, sequencer lanes and all seven effects in their default order.",3}
}};
}

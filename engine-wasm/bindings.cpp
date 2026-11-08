#include "Engine.h"
#include "patch/BasicPatches.h"
namespace { natura::Engine engine; }
extern "C" {
int natura_init(double rate) { return engine.prepare(rate); }
int natura_init_quality(double rate,unsigned factor) { return engine.prepare(rate,factor); }
int natura_set_parameter(unsigned index, float value) { return engine.setParameter(index, value); }
void natura_set_power(int enabled) { engine.setPower(enabled != 0); }
int natura_render(unsigned frames) { return engine.render(frames); }
const float* natura_left() { return engine.left(); }
const float* natura_right() { return engine.right(); }
float natura_peak() { return engine.peak(); }
float natura_rms() { return engine.rms(); }
int natura_note_on(unsigned note,unsigned velocity,unsigned offset) { return engine.noteOn(note,velocity,offset); }
int natura_note_off(unsigned note,unsigned offset) { return engine.noteOff(note,offset); }
int natura_screen(unsigned note,unsigned velocity) { return engine.noteOn(note,velocity,0,17); }
void natura_panic() { engine.allNotesOff(); }
int natura_hold_fixture() { return engine.holdFixture(); }
int natura_play_demo() { return engine.playDemo(); }
void natura_set_seed(unsigned seed) { engine.setSeed(seed); }
int natura_load_patch(unsigned patch) { return engine.loadBasicPatch(patch); }
unsigned natura_note() { return engine.note(); }
float natura_voice_level() { return engine.voiceLevel(); }
unsigned natura_event_errors() { return engine.eventErrors(); }
unsigned natura_current_patch() { return engine.patch(); }
float* natura_input_left() { return engine.inputLeft(); }
float* natura_input_right() { return engine.inputRight(); }
int natura_midi(unsigned status,unsigned one,unsigned two,double stamp,double performance,double context) { return engine.midiTimestamp(status,one,two,stamp,performance,context); }
void natura_host_frame(double frame) { engine.setHostFrame(frame); }
int natura_keyboard(unsigned key,int down) { return engine.keyboard(key,down!=0); }
unsigned natura_keyboard_count() { return natura::keyboardCodes.size(); }
const char* natura_keyboard_code(unsigned i) { return i<natura::keyboardCodes.size()?natura::keyboardCodes[i]:""; }
int natura_keyboard_octave() { return engine.keyboardOctave(); }
unsigned natura_keyboard_velocity() { return engine.keyboardVelocity(); }
unsigned natura_active_voices() { return engine.activeVoices(); }
float natura_voice_led(unsigned i) { return engine.voiceLevel(i); }
double natura_steals() { return static_cast<double>(engine.steals()); }
double natura_parameter_target(unsigned i) { return engine.target(i); }
unsigned natura_parameter_count() { return natura::parameters.size(); }
unsigned natura_patch_count() { return natura::basicPatches.size(); }
const char* natura_patch_name(unsigned p) { return p<natura::basicPatches.size()?natura::basicPatches[p].name:""; }
const char* natura_patch_description(unsigned p) { return p<natura::basicPatches.size()?natura::basicPatches[p].description:""; }
double natura_patch_value(unsigned p,unsigned parameter) { return natura::basicValue(p,parameter); }
unsigned natura_audition_count() { return natura::auditionNotes.size(); }
unsigned natura_audition_note(unsigned n) { return n<natura::auditionNotes.size()?natura::auditionNotes[n]:0; }
const char* natura_audition_name(unsigned n) { return n<natura::auditionNames.size()?natura::auditionNames[n]:""; }
}

#include "Engine.h"
#include "patch/BasicPatches.h"
namespace {
natura::Engine engine;std::array<char,natura::mod::stateBytes> state;
constexpr unsigned liveOffset=80+natura::parameters.size(),sourceOffset=liveOffset+natura::parameters.size(),stateOffset=sourceOffset+natura::mod::sourceCount;
std::array<double,stateOffset+4> telemetry{};
}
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
int natura_mod_command(unsigned op,unsigned a,unsigned b,unsigned c,double d,double e,double f) {
  switch(op){
    case 0:return engine.setRoute(a,b,c,static_cast<unsigned>(d),static_cast<unsigned>(e));
    case 1:return engine.assignModulation(a,b);
    case 2:return engine.setMacroTarget(a,b,c,d,e);
    case 3:return engine.assignMacro(a,b);
    case 4:return engine.learn(a,b!=0,c!=0,d,e);
    case 5:engine.cancelLearn();return 1;
    case 6:return engine.removeMapping(a);
    case 7:return engine.setMappingRange(a,d,e);
    default:(void)f;return 0;
  }
}
double natura_mod_value(unsigned kind,unsigned a,unsigned b) {
  const auto& p=engine.modulation();
  if(kind<4&&a<natura::mod::slots){const auto& r=p.routes[a];return kind==0?r.source:kind==1?r.destination:kind==2?r.via:r.curve;}
  if(kind>=4&&kind<=7&&a<natura::mod::macroCount&&b<natura::mod::macroTargets){const auto& t=p.macros[a][b];if(kind==4)return t.destination;if(t.destination>=natura::parameters.size())return 0;return kind==5?natura::mod::physical(t.destination,t.low):kind==6?natura::mod::physical(t.destination,t.high):t.anchor;}
  if(kind==8)return engine.modulationValue(a);
  if(kind==9||kind==10)return engine.modulationRange(a,kind==10);
  if(kind==11)return engine.modulationSource(a);
  if(kind==12)return engine.stateRevision();
  if(kind==13)return engine.midiLearn().revision();
  if(kind==14)return engine.midiLearn().armed();
  if(kind>=15&&kind<=20&&a<natura::mod::learnMappings){const auto& m=engine.midiLearn().mappings[a];return kind==15?m.parameter:kind==16?m.cc:kind==17?m.channel:kind==18?m.scope:kind==19?m.low:m.high;}
  return 0;
}
const char* natura_macro_label(unsigned m){return m<natura::mod::macroCount?engine.modulation().labels[m].data():"";}
char* natura_state_buffer(){return state.data();}
unsigned natura_state_capacity(){return state.size();}
int natura_macro_label_set(unsigned m,unsigned bytes){return bytes<=state.size()&&engine.setMacroLabel(m,state.data(),bytes);}
unsigned natura_mappings_export(){return engine.exportMappings(state.data(),state.size());}
int natura_mappings_import(unsigned bytes){return bytes<=state.size()&&engine.importMappings({state.data(),bytes});}
const double* natura_telemetry(){return telemetry.data();}
unsigned natura_telemetry_count(){return telemetry.size();}
void natura_update_telemetry(){
  telemetry[1]=engine.peak();telemetry[2]=engine.rms();
  for(unsigned i=0;i<32;i++){telemetry[4+i]=engine.left()[i*4];telemetry[48+i]=engine.voiceLevel(i);}
  telemetry[36]=engine.note();telemetry[37]=engine.voiceLevel();telemetry[38]=engine.eventErrors();telemetry[39]=engine.patch();
  telemetry[40]=engine.activeVoices();telemetry[41]=static_cast<double>(engine.steals());telemetry[42]=engine.keyboardOctave();telemetry[43]=engine.keyboardVelocity();
  for(unsigned i=0;i<natura::parameters.size();i++){telemetry[80+i]=engine.target(i);telemetry[liveOffset+i]=engine.modulationValue(i);}
  for(unsigned i=0;i<natura::mod::sourceCount;i++)telemetry[sourceOffset+i]=engine.modulationSource(i);
  telemetry[stateOffset]=engine.stateRevision();telemetry[stateOffset+1]=engine.midiLearn().revision();telemetry[stateOffset+2]=engine.midiLearn().armed();
}
}

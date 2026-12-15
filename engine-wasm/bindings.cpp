#include "../engine/tuning/Files.h"
#include "Engine.h"
#include "patch/BasicPatches.h"
#include "seq/Fixtures.h"
#include "fx/Fixtures.h"
#include "seq/MidiPattern.h"
#include "OfflineHost.h"
#include "patch/Document.h"
#include "selection/SoundHost.h"
namespace {
natura::Engine engine;natura::OfflineHost editor;std::array<char,natura::mod::stateBytes> state;
constexpr unsigned liveOffset=80+natura::parameters.size(),sourceOffset=liveOffset+natura::parameters.size(),stateOffset=sourceOffset+natura::mod::sourceCount;
constexpr unsigned timingOffset=stateOffset+4,soundOffset=timingOffset+16;
std::array<double,soundOffset+2> telemetry{};
constexpr unsigned seqWidth=10+natura::seq::songEntries*3+6+natura::seq::chordNotes+natura::seq::patternCount+natura::seq::patternFields.size()+natura::seq::lockCount+natura::seq::stepCount*(natura::seq::stepFields.size()+natura::seq::polyphony+1+natura::seq::laneCount+natura::seq::lockCount*2);
std::array<double,seqWidth> seqState{};
std::array<double,256*4> midiOutput{};
natura::seq::MidiFile midiFile; natura::seq::Sequencer midiScratch;
std::array<char,natura::json::Parser::maximumBytes> documentBytes{};natura::patch::Document document;std::string documentError;
natura::selection::SoundHost sounds;
unsigned documentOutput(std::string_view text){if(text.size()>documentBytes.size())return 0;std::memcpy(documentBytes.data(),text.data(),text.size());return text.size();}
constexpr auto noteNames=[] {std::array<std::array<char,8>,128> names{};constexpr auto pitch=natura::seq::rootNames;for(unsigned n=0;n<128;n++){unsigned at=0;for(unsigned i=0;pitch[n%12][i];i++)names[n][at++]=pitch[n%12][i];if(n<12){names[n][at++]='-';names[n][at++]='1';}else names[n][at++]=static_cast<char>('0'+n/12-1);}return names;}();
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
unsigned natura_panel_key_count(unsigned octave) { const auto start=(std::min(octave,8u)+1)*12;return std::min(48u,128u-start); }
unsigned natura_panel_key_note(unsigned octave,unsigned key) {return key<natura_panel_key_count(octave)?(std::min(octave,8u)+1)*12+key:0;}
int natura_fx_command(unsigned op,unsigned a,unsigned b){return op==0?engine.moveEffect(a,b):op==1?engine.loadEffectFixture(a):0;}
unsigned natura_fx_order(unsigned position){return position<natura::fx::moduleCount?engine.effects().order()[position]:~0u;}
unsigned natura_fx_fixture_count(){return natura::fx::fixtures.size();}
const char* natura_fx_fixture(unsigned i,unsigned kind){return i<natura::fx::fixtures.size()?(kind?natura::fx::fixtures[i].description:natura::fx::fixtures[i].name):"";}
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
int natura_seq_command(unsigned op,unsigned a,unsigned b,unsigned c,double d,double e,double f){return engine.sequenceCommand(op,a,b,c,d,e,f);}
unsigned natura_seq_state_count(){return seqState.size();}
const double* natura_seq_state(){
  unsigned at=0;const auto put=[&](double v){seqState[at++]=v;};const auto& seq=engine.sequencer();const auto& pattern=seq.patterns[seq.selected()];
  put(engine.sequenceRevision());put(seq.selected());put(seq.queued());put(engine.stepEntry());put(engine.entryStep());put(engine.arpeggiator().chordCount());
  for(unsigned i=0;i<natura::seq::chordNotes;i++)put(engine.arpeggiator().chord(i));
  for(const auto& p:seq.patterns){bool filled=false;for(const auto& step:p.steps)filled|=step.get(natura::seq::StepField::on)>.5;put(filled);}
  for(auto value:pattern.values)put(value);for(auto p:pattern.lockParameters)put(p);
  for(const auto& step:pattern.steps){for(auto v:step.values)put(v);for(auto n:step.notes)put(n);put(step.noteCount);for(auto v:step.lanes)put(v);for(auto v:step.locks)put(v);for(bool b:step.locked)put(b);}
  put(engine.recorder().armed);put(engine.recorder().quantize);put(engine.recorder().errors);put(engine.songMode());put(engine.song().loop);put(engine.song().count);put(engine.songPlayer().position());put(engine.songPlayer().running());put(engine.undoCount());put(engine.redoCount());for(const auto& e:engine.song().entries){put(e.pattern);put(e.repeats);put(e.transpose);}
  return seqState.data();
}
const char* natura_seq_note_name(unsigned note){return note<128?noteNames[note].data():"";}
unsigned natura_seq_fixture_count(){return natura::seq::fixtures.size();}
const char* natura_seq_fixture(unsigned index,unsigned kind){if(index>=natura::seq::fixtures.size())return "";return kind?natura::seq::fixtures[index].description:natura::seq::fixtures[index].name;}
const double* natura_midi_output(){return midiOutput.data();}
unsigned natura_midi_output_update(){unsigned count=0;natura::Engine::MidiOut event;while(count<256&&engine.popMidiOut(event)){const unsigned at=count++*4;midiOutput[at]=event.frame+engine.midiHostOffset();midiOutput[at+1]=event.status;midiOutput[at+2]=event.one;midiOutput[at+3]=event.two;}return count;}
std::uint8_t* natura_midi_file_buffer(){return midiFile.bytes.data();}
unsigned natura_midi_file_capacity(){return midiFile.bytes.size();}
int natura_midi_file_read(unsigned bytes){return bytes<=midiFile.bytes.size()&&midiFile.read({midiFile.bytes.data(),bytes});}
unsigned natura_midi_file_write(){return midiFile.write()?midiFile.size:0;}
int natura_midi_file_config(unsigned count,double bpm,unsigned numerator,unsigned denominator){if(count>midiFile.notes.size()||!std::isfinite(bpm))return 0;midiFile.count=count;midiFile.bpm=bpm;midiFile.numerator=numerator;midiFile.denominator=denominator;return 1;}
int natura_midi_file_set(unsigned i,unsigned tick,unsigned duration,unsigned note,unsigned velocity,unsigned channel){if(i>=midiFile.notes.size()||note>127||velocity<1||velocity>127||channel>15)return 0;midiFile.notes[i]={tick,duration,note,velocity,channel};return 1;}
double natura_midi_file_value(unsigned kind,unsigned i){if(kind==0)return midiFile.count;if(kind==1)return midiFile.bpm;if(kind==2)return midiFile.numerator;if(kind==3)return midiFile.denominator;if(i>=midiFile.count)return 0;const auto& note=midiFile.notes[i];return kind==4?note.tick:kind==5?note.duration:kind==6?note.note:kind==7?note.velocity:note.channel;}
unsigned natura_pattern_midi_export(unsigned pattern,unsigned seed){if(pattern>=natura::seq::patternCount)return 0;return natura::seq::exportPatternMidi(engine.sequencer().patterns[pattern],midiFile,midiScratch,engine.target(natura::index(natura::Param::clock_tempo)),engine.target(natura::index(natura::Param::clock_swing)),engine.target(natura::index(natura::Param::clock_swingdivision))>.5,engine.target(natura::index(natura::Param::seq_accent)),seed,static_cast<unsigned>(engine.target(natura::index(natura::Param::clock_numerator))),2u<<static_cast<unsigned>(engine.target(natura::index(natura::Param::clock_denominator))))?midiFile.size:0;}

double* natura_snapshot_buffer(){return editor.data.data();}
unsigned natura_snapshot_capacity(){return editor.data.size();}
char* natura_document_buffer(){return documentBytes.data();}
unsigned natura_document_capacity(){return documentBytes.size();}
unsigned natura_document_read(unsigned size){if(size>documentBytes.size()||!natura::patch::Documents::read({documentBytes.data(),size},document,documentError))return 0;editor.staging=document.session;return documentOutput(natura::patch::Documents::write(document));}
unsigned natura_document_error(){return documentOutput(documentError);}
unsigned natura_document_write(unsigned size,unsigned project,unsigned metadataBytes){if(!editor.read(size)||metadataBytes>documentBytes.size())return 0;natura::json::Value meta;natura::json::Parser parser;if(!parser.read({documentBytes.data(),metadataBytes},meta)||!natura::patch::Documents::readMetadata(&meta,document.metadata))return 0;document.session=editor.staging;document.project=project!=0;document.demo=true;if(!document.project){const auto old=document.session.mappingScope,next=natura::patch::scopeId(document.metadata.id);for(auto& m:document.session.mappings)if(m.scope==old)m.scope=next;else m={};document.session.mappingScope=next;}editor.staging=document.session;return documentOutput(natura::patch::Documents::write(document));}
unsigned natura_tuning_import(unsigned size,unsigned payloadBytes){
  if(!editor.read(size)||payloadBytes>documentBytes.size())return 0;
  natura::json::Value payload;natura::json::Parser parser;
  if(!parser.read({documentBytes.data(),payloadBytes},payload)||payload.type!=natura::json::Value::Object){documentError="Invalid tuning request.";return 0;}
  auto next=editor.staging.tuning;bool supplied=false;
  for(bool scale:{true,false})if(const auto* file=payload.get(scale?"scale":"mapping")){
    supplied=true;if(file->type!=natura::json::Value::String){documentError="Invalid tuning file.";return 0;}
    if(scale?!natura::tuning::readScale(file->text,next,documentError):!natura::tuning::readMapping(file->text,next,documentError))return 0;
  }
  if(!supplied){documentError="Choose a Scala or KBM file.";return 0;}
  editor.staging.tuning=next;return 1;
}
int natura_tuning_apply(unsigned size,unsigned reset){return editor.read(size)&&engine.applyTuning(reset?natura::tuning::State{}:editor.staging.tuning,reset!=0);}
int natura_mts_apply(unsigned size){natura::tuning::State state;return natura::tuning::externalState(editor.data.data(),size,state)&&engine.applyTuning(state,false,true);}
const double* natura_tuning_info(){
  static std::array<double,10> info;const auto& t=engine.tuningState();unsigned mapped=0;for(bool used:t.table.mapped)mapped+=used;
  info={double(t.scaleLoaded),double(t.mappingLoaded),double(t.scale.count),double(t.mapping.count),double(t.mapping.first),double(t.mapping.last),double(t.mapping.reference),t.mapping.frequency,double(mapped),double(t.table.external)};return info.data();
}
int natura_sound_identity(unsigned scope){return engine.setSoundScope(scope);}
int natura_document_apply(unsigned size,unsigned project,unsigned withPattern,unsigned stamp){return editor.read(size)&&engine.applyPrepared(editor.staging,project!=0,withPattern!=0,stamp);}
int natura_sound_base(unsigned size){if(!editor.read(size))return 0;natura::selection::flattenSound(editor.staging,sounds.base);editor.staging=sounds.base;return 1;}
int natura_sound_second(unsigned size){if(!editor.read(size))return 0;natura::selection::flattenSound(editor.staging,sounds.second);return 1;}
int natura_sound_parent(unsigned slot,unsigned size){return editor.read(size)&&sounds.parent(slot,editor.staging);}
int natura_sound_candidate(unsigned kind,unsigned kept,double amount,unsigned locks,unsigned perParameter,unsigned seed){
  std::array<unsigned,2> parents{};
  if(!sounds.candidate(editor.staging,kind,kept,amount,locks,perParameter!=0,seed,&parents))return 0;
  // Keep bit zero as success. For subsequent generations, pack two 3-bit kept slots.
  return int(1u|(parents[0]<<1)|(parents[1]<<4));
}
int natura_sound_fitness(unsigned rate){return sounds.fitness.begin(engine,editor.staging,rate);}
unsigned natura_sound_render(){return sounds.fitness.render(engine);}
double natura_sound_value(unsigned kind){return sounds.fitness.value(kind);}
int natura_sound_match(double rms){return sounds.fitness.match(editor.staging,rms);}
int natura_sound_matched(double rms){return sounds.fitness.matched(rms);}
int natura_evolve_parent(unsigned size,unsigned slot){if(slot>1||!editor.read(size))return 0;if(slot)sounds.second=editor.staging;else sounds.base=editor.staging;return 1;}
int natura_evolve_enable(unsigned enabled,unsigned stamp){return engine.enableEvolve(sounds.base,sounds.second,enabled!=0,stamp);}
unsigned natura_snapshot_export(){return editor.snapshot(engine);}
int natura_snapshot_import(unsigned size){return editor.read(size)&&engine.restoreSession(editor.staging);}
int natura_pattern_apply(unsigned size,unsigned pattern){return editor.read(size)&&editor.applyPattern(engine,pattern);}
int natura_pattern_midi_import(unsigned bytes,unsigned pattern){if(pattern>=natura::seq::patternCount||bytes>midiFile.bytes.size()||!midiFile.read({midiFile.bytes.data(),bytes}))return 0;auto candidate=engine.sequencer().patterns[pattern];if(!midiFile.toPattern(candidate))return 0;engine.beginEdit();engine.sequencer().patterns[pattern]=candidate;engine.sequenceCommand(2,pattern,static_cast<unsigned>(natura::seq::PatternField::length),0,candidate.length(),0,0);engine.endEdit();return 1;}
unsigned natura_song_midi_export(unsigned seed){return editor.midi.write(engine.song(),engine.sequencer().patterns,midiScratch,engine.baseTarget(natura::index(natura::Param::clock_tempo)),engine.baseTarget(natura::index(natura::Param::clock_swing)),engine.baseTarget(natura::index(natura::Param::clock_swingdivision))>.5,engine.baseTarget(natura::index(natura::Param::seq_accent)),seed,static_cast<unsigned>(engine.baseTarget(natura::index(natura::Param::clock_numerator))),2u<<static_cast<unsigned>(engine.baseTarget(natura::index(natura::Param::clock_denominator))))?editor.midi.bytes.size():0;}
const std::uint8_t* natura_song_midi_buffer(){return editor.midi.bytes.data();}
int natura_export_begin(unsigned song,unsigned bars,unsigned rate){return editor.exporter.begin(engine,song!=0,bars,rate);}
unsigned natura_export_render(unsigned frames){return editor.exporter.render(engine,frames);}
double natura_export_value(unsigned kind){return kind==0?editor.exporter.done():kind==1?editor.exporter.frames():kind==2?editor.exporter.contentFrames():editor.exporter.truncated();}
std::uint8_t* natura_wav_buffer(){return editor.wav.data();}
unsigned natura_wav_header(unsigned rate,double frames){return std::isfinite(frames)&&frames>=0&&frames==std::trunc(frames)&&natura::io::wavHeader(editor.wav.data(),rate,static_cast<std::uint64_t>(frames))?44:0;}
unsigned natura_wav_block(unsigned frames,unsigned input){return frames<=natura::Engine::maxBlock?natura::io::wavBlock(editor.wav.data(),input?engine.inputLeft():engine.left(),input?engine.inputRight():engine.right(),frames):0;}
int natura_candidate_base(unsigned size){if(!editor.read(size))return 0;editor.base=editor.staging;return 1;}
int natura_candidate_parent(unsigned slot,unsigned size){if(slot>=8||!editor.read(size))return 0;editor.parents[slot]=editor.staging.patterns[editor.staging.pattern];return 1;}
int natura_candidate_make(unsigned kind,unsigned a,unsigned b,double amount,unsigned locks,unsigned seed){return editor.candidate(kind,a,b,amount,locks,seed);}
unsigned natura_candidate_export(){return natura::SessionCodec::write(editor.staging,editor.data.data(),editor.data.size());}
int natura_fitness_begin(unsigned rate){return editor.fitnessBegin(engine,rate);}
unsigned natura_fitness_render(){return editor.fitnessRender(engine);}
double natura_fitness_value(unsigned kind){return editor.fitness(kind);}
int natura_candidate_match(double rms){return editor.match(rms);}
int natura_candidate_matched(double rms){return editor.matched(rms);}

const double* natura_telemetry(){return telemetry.data();}
unsigned natura_telemetry_count(){return telemetry.size();}
void natura_update_telemetry(){
  for(unsigned bank=0;bank<4;bank++)telemetry[timingOffset+12+bank]=engine.heldMask(bank);
  telemetry[soundOffset]=engine.soundStamp();telemetry[soundOffset+1]=engine.evolveAmount();
  telemetry[1]=engine.peak();telemetry[2]=engine.rms();
  for(unsigned i=0;i<32;i++){telemetry[4+i]=engine.left()[i*4];telemetry[48+i]=engine.voiceLevel(i);}
  telemetry[36]=engine.note();telemetry[37]=engine.voiceLevel();telemetry[38]=engine.eventErrors();telemetry[39]=engine.patch();
  telemetry[40]=engine.activeVoices();telemetry[41]=static_cast<double>(engine.steals());telemetry[42]=engine.keyboardOctave();telemetry[43]=engine.keyboardVelocity();
  for(unsigned i=0;i<natura::parameters.size();i++){telemetry[80+i]=engine.target(i);telemetry[liveOffset+i]=engine.modulationValue(i);}
  for(unsigned i=0;i<natura::mod::sourceCount;i++)telemetry[sourceOffset+i]=engine.modulationSource(i);
  telemetry[stateOffset]=engine.stateRevision();telemetry[stateOffset+1]=engine.midiLearn().revision();telemetry[stateOffset+2]=engine.midiLearn().armed();
  const auto& clock=engine.transportClock();const auto& seq=engine.sequencer();
  telemetry[timingOffset]=clock.running();telemetry[timingOffset+1]=clock.beat();telemetry[timingOffset+2]=seq.selected();telemetry[timingOffset+3]=seq.queued();telemetry[timingOffset+4]=seq.step();telemetry[timingOffset+5]=engine.sequenceRevision();telemetry[timingOffset+6]=seq.lanePosition(0);telemetry[timingOffset+7]=seq.lanePosition(1);telemetry[timingOffset+8]=clock.tempo();telemetry[timingOffset+9]=clock.lockedTempo();telemetry[timingOffset+10]=engine.countingIn();telemetry[timingOffset+11]=engine.arpeggiator().chordCount();
}
}

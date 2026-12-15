#pragma once
#include "voice/VoiceBank.h"
#include "mod/MidiLearn.h"
#include "seq/Arpeggiator.h"
#include "fx/Rack.h"
#include "fx/Output.h"
#include "Session.h"
#include "seq/Editor.h"
#include "seq/Recorder.h"
#include <array>
#include <cstddef>
#include <cstdint>
namespace natura {
inline constexpr std::array<const char*,18> keyboardCodes {"KeyA","KeyW","KeyS","KeyE","KeyD","KeyF","KeyT","KeyG","KeyY","KeyH","KeyU","KeyJ","KeyK","KeyZ","KeyX","KeyC","KeyV","NaturaHold"};
class Engine {
public:
  static constexpr std::size_t maxBlock=4096;
  bool prepare(double sampleRate,unsigned oversampling=4) noexcept;
  bool setParameter(unsigned index,float value) noexcept;
  double parameter(unsigned i)const noexcept {return i<parameters.size()?values_[i]:0;}
  double baseTarget(unsigned i)const noexcept {return i<parameters.size()?baseTargets_[i]:0;}
  double target(unsigned i)const noexcept {
    if(i>=parameters.size())return 0;
    if(i==index(Param::clock_tempo)&&targets_[index(Param::clock_source)]<.5)for(unsigned j=eventCount_;j;j--)if(events_[j-1].kind==Kind::Tempo)return events_[j-1].one*.1;
    return pendingPatch_!=~0u&&queuedOverrides_[i]?queuedValues_[i]:targets_[i];
  }
  void setPower(bool enabled) noexcept;
  void setSeed(std::uint32_t seed) noexcept;
  bool noteOn(unsigned note,unsigned velocity,unsigned offset=0,unsigned channel=16) noexcept;
  bool noteOff(unsigned note,unsigned offset=0,unsigned channel=16) noexcept;
  bool midi(unsigned status,unsigned one,unsigned two,unsigned offset=0) noexcept;
  bool midiTimestamp(unsigned status,unsigned one,unsigned two,double stampMs,double performanceMs,double contextSeconds) noexcept;
  void setHostFrame(double frame) noexcept {hostFrame_=frame-static_cast<double>(clock_);hostFrameSet_=true;}
  bool keyboard(unsigned key,bool down) noexcept;
  int keyboardOctave()const noexcept {return keyboardOctave_;}
  unsigned keyboardVelocity()const noexcept {return keyboardVelocity_;}
  void allNotesOff(bool hard=true) noexcept;
  bool loadBasicPatch(unsigned patch) noexcept;
  bool holdFixture() noexcept;
  bool playDemo() noexcept;
  bool render(std::size_t frames) noexcept;
  const float* left()const noexcept {return output_[0].data();}
  const float* right()const noexcept {return output_[1].data();}
  float* inputLeft()noexcept {return input_[0].data();}
  float* inputRight()noexcept {return input_[1].data();}
  float peak()const noexcept {return peak_;}
  float rms()const noexcept {return rms_;}
  unsigned note()const noexcept {return bank_.note();}
  float voiceLevel()const noexcept {return static_cast<float>(bank_.level());}
  double pitch()const noexcept {return bank_.pitch();}
  double voiceFrequency(unsigned i)const noexcept { return bank_.voiceFrequency(i); }
  unsigned activeVoices()const noexcept {return bank_.activeVoices();}
  float voiceLevel(unsigned i)const noexcept {return static_cast<float>(bank_.voiceLevel(i));}
  std::uint32_t heldMask(unsigned bank)const noexcept {return bank_.heldMask(bank);}
  std::uint64_t steals()const noexcept {return bank_.steals();}
  double preLimiterPeak()const noexcept {return std::max(bank_.preLimiterPeak(),fxOutput_.peak());}
  unsigned patch()const noexcept {return patch_;}
  unsigned eventErrors()const noexcept {return eventErrors_;}
  double expressionBend(unsigned channel)const noexcept {return channel<expressions_.size()?expressions_[channel].note.bend+expressions_[channel].global.bend:0;}
  bool setRoute(unsigned slot,unsigned source,unsigned destination,unsigned via,unsigned curve)noexcept;
  bool assignModulation(unsigned source,unsigned destination)noexcept;
  bool setMacroTarget(unsigned macro,unsigned slot,unsigned destination,double low,double high)noexcept;
  bool assignMacro(unsigned macro,unsigned destination)noexcept;
  bool setMacroLabel(unsigned macro,const char* text,unsigned bytes)noexcept;
  const mod::Plan& modulation()const noexcept{return pendingPlan_;}
  unsigned stateRevision()const noexcept{return stateRevision_;}
  double modulationValue(unsigned i)const noexcept{return bank_.modulationValue(i,values_);}
  double modulationSource(unsigned i)const noexcept{return bank_.modulationSource(i);}
  double modulationRange(unsigned i,bool high)const noexcept;
  bool learn(unsigned parameter,bool perPatch,bool omni,double low=0,double high=1)noexcept;
  void cancelLearn()noexcept {learn_.cancel();++stateRevision_;}
  bool removeMapping(unsigned slot)noexcept {const auto ok=learn_.remove(slot);if(ok)++stateRevision_;return ok;}
  bool setMappingRange(unsigned slot,double low,double high)noexcept {const auto ok=learn_.range(slot,low,high);if(ok)++stateRevision_;return ok;}
  const mod::MidiLearn& midiLearn()const noexcept{return learn_;}
  unsigned exportMappings(char* output,unsigned capacity)const noexcept{return learn_.write(output,capacity);}
  bool importMappings(std::string_view text)noexcept;
  enum class Transport {Play,Stop,Restart,Continue,Tap};
  bool transport(Transport command,unsigned offset=0)noexcept;
  const seq::Clock& transportClock()const noexcept{return transportClock_;}
  seq::Sequencer& sequencer()noexcept{return sequencer_;}
  const seq::Sequencer& sequencer()const noexcept{return sequencer_;}
  bool selectPattern(unsigned pattern,unsigned boundary)noexcept;
  bool loadSequence(unsigned fixture)noexcept;
  bool loadSongFixture()noexcept;
  bool loadEffectFixture(unsigned fixture)noexcept;
  bool captureChord()noexcept{const bool ok=arp_.capture();if(ok)++sequenceRevision_;return ok;}
  const seq::Arpeggiator& arpeggiator()const noexcept{return arp_;}
  bool countingIn()const noexcept{return transportClock_.running()&&!transportClock_.reached(sequenceStartBeat_);}
  bool setStepEntry(unsigned step,bool enabled)noexcept {if(step>=seq::stepCount)return false;entryStep_=step;stepEntry_=enabled;return true;}
  struct MidiOut {std::uint64_t frame{};unsigned status{},one{},two{};};
  bool popMidiOut(MidiOut& event)noexcept;
  double midiHostOffset()const noexcept{return hostFrame_;}
  bool sequenceCommand(unsigned op,unsigned a,unsigned b,unsigned c,double d,double e,double f)noexcept;
  unsigned sequenceRevision()const noexcept{return sequenceRevision_+sequencer_.revision()+recorder_.errors;}
  const fx::Rack& effects()const noexcept{return effects_;}
  bool moveEffect(unsigned from,unsigned to)noexcept {beginEdit();const bool ok=effects_.move(from,to);if(ok)++stateRevision_;endEdit();return ok;}
  bool stepEntry()const noexcept{return stepEntry_;}unsigned entryStep()const noexcept{return entryStep_;}
  void captureSession(Session& into)const noexcept;
  bool restoreSession(const Session& from)noexcept;
  bool applyTuning(const tuning::State& state,bool reset=false,bool live=false)noexcept;
  const tuning::State& tuningState()const noexcept{return tuning_;}
  bool applyPrepared(const Session& from,bool project,bool withPattern,unsigned stamp=0)noexcept;
  bool enableEvolve(const Session& a,const Session& b,bool enabled,unsigned stamp=0)noexcept;
  unsigned soundStamp()const noexcept{return soundStamp_;}
  double evolveAmount()const noexcept {
    if(!morph_.active)return -1;
    constexpr auto i=index(Param::selection_evolve);
    return morphAmount_>=0?morphAmount_:mod::normalized(i,targets_[i]);
  }
  bool setSoundScope(unsigned scope)noexcept;
  void beginEdit()noexcept{history_.begin(soundStamp_,[&](Session& s){captureSession(s);});}
  void endEdit()noexcept{const auto undo=history_.undoCount(),redo=history_.redoCount();history_.end(soundStamp_,[&](Session& s){captureSession(s);});if(undo!=history_.undoCount()||redo!=history_.redoCount())++sequenceRevision_;}
  bool undo()noexcept;bool redo()noexcept;
  unsigned undoCount()const noexcept{return history_.undoCount();}unsigned redoCount()const noexcept{return history_.redoCount();}
  const seq::Song& song()const noexcept{return song_;}const seq::SongPlayer& songPlayer()const noexcept{return songPlayer_;}
  bool songMode()const noexcept{return songMode_;}const seq::Recorder& recorder()const noexcept{return recorder_;}
  bool requiresExternalInput()const noexcept{return selection::requiresExternal(baseTargets_,morph_);}
private:
  enum class Kind {Note,Midi,Transport,Tempo};
  struct Event {std::uint64_t frame;Kind kind;unsigned status,one,two;double pulseTimestamp{-1};};
  struct Channel {
    unsigned bend{8192},pressure{},slide{64},volume{127},expression{127},pan{64},wheel{};
    unsigned rpnMsb{127},rpnLsb{127},dataMsb{},dataLsb{};double bendRange{-1};
    bool pedal{},wheelSeen{};
  };
  bool enqueue(Event event) noexcept;
  bool enqueueClock(Event event)noexcept;
  void forecastMidi()noexcept;
  void dispatch(const Event& event) noexcept;
  void controller(unsigned channel,unsigned cc,unsigned value) noexcept;
  void configureZones() noexcept;
  int manager(unsigned channel)const noexcept;
  void updateExpressions() noexcept;
  unsigned velocity(unsigned value)const noexcept;
  void tickParameters() noexcept;
  bool setEffectiveParameter(unsigned index,double value)noexcept;
  void changeTuning(const tuning::State& state)noexcept;
  void transition(const Topology& topology) noexcept;
  bool scheduleDemo() noexcept;
  void applyPatch(unsigned patch,bool queued)noexcept;
  void performNote(unsigned note,unsigned velocity,unsigned channel,unsigned releaseVelocity=64)noexcept;
  void timing()noexcept;
  void sequenceEvent(seq::Event event)noexcept;
  void arpEvent(seq::Event event)noexcept;
  void runTransport(Transport command)noexcept;
  void midiOut(unsigned status,unsigned one=0,unsigned two=0,std::uint64_t frame=~std::uint64_t{})noexcept;
  Values values_{},targets_{},baseTargets_{},steps_{},oldValues_{};
  std::uint64_t valueEpoch_{1},oldValueEpoch_{1};
  std::array<std::uint32_t,parameters.size()> remaining_{};
  std::array<unsigned,parameters.size()> changing_{};
  unsigned changingCount_{};
  VoiceBank bank_{},oldBank_{};
  tuning::State tuning_{};
  std::array<Channel,16> channels_{};
  std::array<Performance,VoiceBank::channels> expressions_{},oldExpressions_{};
  std::array<Event,256> events_{};
  std::array<int,13> keys_{};
  unsigned eventCount_{},eventErrors_{},lastPriority_{},patch_{},pendingPatch_{~0u};
  unsigned lowerMembers_{},upperMembers_{},keyboardVelocity_{100};int keyboardOctave_{3};
  bool panelHold_{},expressionDirty_{true},hostFrameSet_{},looping_{},topologyDirty_{true},zoneLastUpper_{},zoneDirty_{true},priorityDirty_{true};
  std::uint64_t clock_{},nextDemo_{};double hostFrame_{};
  std::array<std::array<float,maxBlock>,2> output_{},input_{};
  double sampleRate_{48000},phase_{},power_{},powerStep_{},powerTarget_{};
  unsigned powerFrames_{},crossfade_{},crossfadeLength_{480};
  float peak_{},rms_{};
  mod::Plan pendingPlan_{};bool planDirty_{};
  unsigned stateRevision_{};
  mod::MidiLearn learn_{},learnStaging_{};
  Values queuedValues_{};std::array<bool,parameters.size()> queuedOverrides_{};
  fx::Rack effects_{};fx::Output fxOutput_{};fx::Ramp fxBlend_{};
  seq::Clock transportClock_{};seq::Sequencer sequencer_{};seq::Arpeggiator arp_{};
  std::array<MidiOut,256> midiOutput_{};unsigned midiOutputRead_{},midiOutputWrite_{};
  std::array<std::array<bool,128>,VoiceBank::channels> transposeHeld_{};
  std::array<double,seq::laneCount> laneValues_{};
  double transportTempo_{-1},sequenceStartBeat_{},nextClick_{},clickPhase_{},clickEnvelope_{},clickFrequency_{1000};
  std::uint64_t nextClockPulse_{},lastTap_{~std::uint64_t{}};std::array<std::uint64_t,4> taps_{};unsigned tapCount_{},entryStep_{};
  bool sequenceEnabled_{},arpEnabled_{},stepEntry_{},clockSend_{};
  std::array<unsigned,seq::lockCount> activeLocks_{};std::array<double,seq::lockCount> activeLockValues_{};unsigned activeLockCount_{};
  unsigned sequenceRevision_{},lastInputRoute_{};
  seq::Clock forecastClock_{};std::uint64_t forecastFrame_{},forecastPulse_{},lastScheduledStart_{};
  std::array<Event,256> forecastEvents_{};unsigned forecastEventCount_{};bool forecasting_{},applyingTempo_{};
  seq::Editor editor_{};seq::Recorder recorder_{};seq::Song song_{};seq::SongPlayer songPlayer_{};
  History history_{};unsigned seed_{1};bool songMode_{},restoring_{},recordTake_{},pendingPatchEdit_{};
  unsigned mappingScope_{1},soundStamp_{};
  Session prepared_{};
  selection::Morph morph_{};mod::Plan morphPlan_{};Values morphValues_{},morphArpValues_{};std::uint64_t morphEpoch_{},morphOutputEpoch_{1};double morphAmount_{-1};bool morphSide_{};
  void updateMorph()noexcept;
  void bakeMorph()noexcept;
  bool morphControl(unsigned parameter)const noexcept;
  void syncMorphRoute(unsigned slot)noexcept;
  void syncMorphMacro(unsigned macro,unsigned slot)noexcept;
  const Values& soundValues()const noexcept{return morph_.active?morphValues_:values_;}
  double soundTarget(unsigned parameter)const noexcept{return morph_.active&&selection::morphParameter(parameter)?morphValues_[parameter]:targets_[parameter];}
  std::uint64_t lockEditSteps_{};unsigned lockEditPattern_{};
};
}

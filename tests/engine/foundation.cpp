#include "Engine.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <new>
#include <vector>
namespace { bool trackAllocation = false; std::size_t allocations = 0; }
void* operator new(std::size_t size) {
  if (trackAllocation) ++allocations;
  if (void* p = std::malloc(size ? size : 1)) return p;
  std::abort();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
std::vector<float> render(unsigned rate, unsigned block, unsigned frames) {
  natura::Engine engine; CHECK(engine.prepare(rate)); engine.setParameter(natura::index(natura::Param::test_enabled),1); engine.setPower(true);
  std::vector<float> result(frames);
  for (unsigned i = 0; i < frames;) { const auto n = std::min(block, frames - i); CHECK(engine.render(n)); std::copy_n(engine.left(), n, result.data() + i); i += n; }
  return result;
}
TEST_CASE("Power defaults to silence and ramps cleanly") {
  natura::Engine engine; REQUIRE(engine.prepare(48000));
  REQUIRE(engine.setParameter(natura::index(natura::Param::test_enabled),1));
  REQUIRE(engine.render(128)); REQUIRE(engine.peak() == 0);
  engine.setPower(true); REQUIRE(engine.render(4096));
  REQUIRE(engine.peak() == Catch::Approx(natura::parameters[1].initial).margin(0.0001));
  for (unsigned i = 1; i < 4096; i++) REQUIRE(std::abs(engine.left()[i] - engine.left()[i - 1]) < 0.006);
  engine.setPower(false); REQUIRE(engine.render(4096));
  for (unsigned i = 480; i < 4096; i++) REQUIRE(engine.left()[i] == 0);
}
TEST_CASE("Deterministic samples are independent of block size and rate is valid") {
  for (unsigned rate : {44100u, 48000u, 96000u, 192000u}) {
    const auto baseline = render(rate, 128, rate);
    for (unsigned block : {1u, 17u, 64u, 512u, 4096u}) REQUIRE(render(rate, block, rate) == baseline);
    unsigned crossings = 0;
    for (unsigned i = rate / 10; i < rate; i++) if (baseline[i - 1] < 0 && baseline[i] >= 0) ++crossings;
    REQUIRE(crossings >= 197); REQUIRE(crossings <= 199);
    for (auto sample : baseline) REQUIRE(std::isfinite(sample));
  }
}
TEST_CASE("No allocation in parameter, power or render operations") {
  natura::Engine engine; REQUIRE(engine.prepare(192000));
  trackAllocation = true;
  engine.setPower(true);
  bool accepted = engine.loadSequence(3);
  accepted &= engine.setParameter(natura::index(natura::Param::clock_send),1);accepted &= engine.transport(natura::Engine::Transport::Restart);
  accepted &= engine.setParameter(0, 880);
  accepted &= engine.noteOn(48,100);
  accepted &= engine.loadBasicPatch(3);
  for(const auto parameter:natura::fx::enabledParameters)accepted &= engine.setParameter(parameter,1);
  engine.setParameter(natura::index(natura::Param::voice_mode),2);
  engine.setParameter(natura::index(natura::Param::unison_enabled),1);
  engine.setParameter(natura::index(natura::Param::unison_count),4);
  engine.setParameter(natura::index(natura::Param::filter2_routing),2);
  accepted &= engine.assignModulation(static_cast<unsigned>(natura::mod::Source::Lfo1),natura::index(natura::Param::filter_cutoff));
  accepted &= engine.assignMacro(0,natura::index(natura::Param::filter_drive));
  accepted &= engine.learn(natura::index(natura::Param::filter_emphasis),false,true);engine.midi(0xb0,20,64);
  engine.midi(0xb0,64,127);engine.midi(0x91,60,100);engine.keyboard(0,true);
  for (int i = 0; i < 1024; i++) { accepted &= engine.render(128); if(i==256)engine.setParameter(natura::index(natura::Param::quality_mode),2);
    if(i==512){accepted &= engine.noteOff(48);engine.midi(0xb0,64,0);engine.keyboard(0,false);}
    if(i==384){accepted &= engine.moveEffect(0,4);accepted &= engine.setParameter(natura::index(natura::Param::fx_reverb_mode),2);}
    if(i==640){accepted &= engine.setParameter(natura::index(natura::Param::fx_delay_mode),2);accepted &= engine.setParameter(natura::index(natura::Param::fx_bypass),1);}
    if(i==900)accepted &= engine.loadEffectFixture(9);
    if(i==768){engine.setParameter(natura::index(natura::Param::voice_mode),3);engine.setParameter(natura::index(natura::Param::fx_bypass),0);} }
  accepted &= engine.keyboard(17,true);accepted &= engine.keyboard(17,false);
  for(unsigned bank=0;bank<4;bank++)static_cast<void>(engine.heldMask(bank));
  engine.beginEdit();accepted &= engine.sequenceCommand(26,0,0,48,0,0,0);engine.endEdit();
  accepted &= engine.undo();accepted &= engine.redo();
  static natura::Session prepared;engine.captureSession(prepared);accepted &= engine.applyPrepared(prepared,false,false);accepted &= engine.undo();
  static natura::Session morphParent;morphParent=prepared;morphParent.values[natura::index(natura::Param::filter_mode)]=3;accepted &= engine.enableEvolve(prepared,morphParent,true);accepted &= engine.setParameter(natura::index(natura::Param::selection_evolve),natura::parameters[natura::index(natura::Param::selection_evolve)].maximum);accepted &= engine.render(1024);accepted &= engine.setParameter(natura::index(natura::Param::selection_evolve),0);accepted &= engine.render(1024);accepted &= engine.enableEvolve(prepared,morphParent,false);
  accepted &= engine.sequenceCommand(15,0,0,4,0,0,0);accepted &= engine.sequenceCommand(16,0,4,0,0,0,0);
  accepted &= engine.sequenceCommand(17,0,3,0,8,100,42);
  accepted &= engine.loadSongFixture();accepted &= engine.sequenceCommand(14,1,0,0,100,0,0);accepted &= engine.transport(natura::Engine::Transport::Restart);
  accepted &= engine.noteOn(65,101);accepted &= engine.render(4096);accepted &= engine.noteOff(65);accepted &= engine.render(128);accepted &= engine.sequenceCommand(14,0,0,0,100,0,0);
  accepted &= engine.render(4096);natura::tuning::State tuning;tuning.scaleLoaded=true;tuning.scale.cents[1]=110;accepted &= tuning.rebuild();accepted &= engine.applyTuning(tuning);accepted &= engine.render(4096);accepted &= engine.applyTuning({},true);accepted &= engine.undo();accepted &= engine.redo();
  accepted &= engine.render(4096);tuning={};tuning.table.external=true;
  for(unsigned c=0;c<16;c++)for(unsigned n=0;n<128;n++){tuning.table.channelPitch[c][n]=n+c*.01;tuning.table.channelMapped[c][n]=n!=61;}
  const bool externalApplied=engine.applyTuning(tuning,false,true);accepted &= engine.noteOn(69,100,0,3);accepted &= engine.render(4096);accepted &= engine.noteOff(69,0,3);accepted &= engine.render(4096);
  trackAllocation = false;
  REQUIRE(accepted);REQUIRE(externalApplied); REQUIRE(allocations == 0);REQUIRE(engine.eventErrors()==0);
}
TEST_CASE("Invalid inputs cannot contaminate the output") {
  natura::Engine engine;
  REQUIRE_FALSE(engine.prepare(0)); REQUIRE_FALSE(engine.prepare(INFINITY));
  REQUIRE(engine.prepare(48000));
  REQUIRE_FALSE(engine.setParameter(static_cast<unsigned>(natura::parameters.size()), 1)); REQUIRE_FALSE(engine.setParameter(0, NAN));
  REQUIRE_FALSE(engine.render(4097)); REQUIRE(engine.render(0)); REQUIRE(engine.rms() == 0);
  REQUIRE(engine.setParameter(1, 999)); engine.setPower(true); REQUIRE(engine.render(4096));
  REQUIRE(engine.peak() <= 1);
}

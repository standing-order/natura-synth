#pragma once
#include "Modules.h"
#include <memory>
namespace natura::fx {
class Rack {
public:
  bool prepare(double rate)noexcept;
  void setSeed(std::uint32_t seed)noexcept;
  void invalidate()noexcept {dirty_=true;}
  bool move(unsigned from,unsigned to)noexcept;
  void defaultOrder()noexcept {const std::array<unsigned,moduleCount> order{0,1,2,3,4,5,6};if(desiredOrder_!=order){desiredOrder_=order;dirty_=true;++revision_;}}
  const std::array<unsigned,moduleCount>& order()const noexcept{return desiredOrder_;}
  bool transitioning()const noexcept{return transition_>0;}
  unsigned revision()const noexcept{return revision_;}
  bool requiresAudio(const Controls& targets)noexcept;
  double desiredWeight(const Controls& targets)const noexcept;
  Stereo frame(Stereo input,const Controls& controls,const Controls& targets,double bpm)noexcept;
  void idle()noexcept {++frame_;}
  void reset()noexcept;
  void panic()noexcept {panic_=fadeFrames_;}
  std::size_t storageBytes()const noexcept{return sizeof(Storage);}
private:
  struct State {
    Drive drive{};Ensemble ensemble{};Phaser phaser{};Delay delay{};Reverb reverb{};Eq eq{};Comp comp{};
    std::array<Ramp,moduleCount> active{};
    std::array<bool,moduleCount> processing{},tail{};
    std::array<std::uint64_t,moduleCount> origin{};
    std::array<unsigned,moduleCount> quiet{};
    std::array<unsigned,moduleCount> order{0,1,2,3,4,5,6};
    std::array<unsigned,6> modes{};
    Controls cached{},lastControls{},lastTargets{};
    Ramp global{};double bpm{-1};unsigned counter{};bool initialized{},live{};
  };
  Stereo process(State& state,Stereo input,const Controls& controls,const Controls& targets,double bpm,bool old)noexcept;
  std::array<unsigned,6> modes(const Controls& targets)const noexcept;
  void configure(State& state,const Controls& p,double bpm)noexcept;
  std::unique_ptr<Storage> storage_{};
  State state_{},old_{};std::array<unsigned,moduleCount> desiredOrder_{0,1,2,3,4,5,6};
  double rate_{48000};unsigned fadeFrames_{480},transition_{},revision_{},panic_{};std::uint64_t frame_{},snapshot_{};std::uint32_t seed_{1};
  bool dirty_{true},requested_{};
};
}

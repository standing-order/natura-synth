#pragma once
#include <array>
#include <cstdint>
namespace natura {
inline std::uint32_t randomStep(std::uint32_t& state) noexcept { state^=state<<13;state^=state>>17;state^=state<<5;return state; }
inline std::uint32_t voiceSeed(std::uint32_t seed,unsigned index) noexcept {
  auto value=(seed?seed:1)^(0x9e3779b9u*(index+1));value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;value^=value>>16;return value?value:1;
}
struct Genes {
  std::array<double,3> tuning{};
  double filter{},attack{},decay{},release{},gain{},asymmetry{};
  void seed(std::uint32_t global,unsigned index) noexcept {
    auto state=voiceSeed(global,index);
    const auto next=[&](){return static_cast<double>(randomStep(state))/2147483648.0-1;};
    for(auto& value:tuning){value=next();}
    filter=next();attack=next();decay=next();release=next();gain=next();asymmetry=next();
  }
};
}

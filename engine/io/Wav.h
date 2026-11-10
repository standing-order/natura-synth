#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace natura::io {
inline bool wavHeader(std::uint8_t* output,unsigned rate,std::uint64_t frames)noexcept {
  if(frames>(0xffffffffull-36)/6)return false;
  const auto put=[&](unsigned at,std::uint32_t value,unsigned count){for(unsigned i=0;i<count;i++)output[at+i]=static_cast<std::uint8_t>(value>>(i*8));};
  constexpr std::array<std::uint8_t,44> header{'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,0,0,0,0,0,0,0,0,6,0,24,0,'d','a','t','a',0,0,0,0};
  std::copy(header.begin(),header.end(),output);put(4,static_cast<unsigned>(frames*6+36),4);put(24,rate,4);put(28,rate*6,4);put(40,static_cast<unsigned>(frames*6),4);return true;
}
inline unsigned wavBlock(std::uint8_t* output,const float* left,const float* right,unsigned frames)noexcept {
  unsigned at=0;for(unsigned i=0;i<frames;i++)for(const auto* channel:{left,right}){const double sample=std::isfinite(channel[i])?std::clamp<double>(channel[i],-1,1):0;const auto pcm=static_cast<std::int32_t>(std::llround(sample*8388607));for(unsigned b=0;b<3;b++)output[at++]=static_cast<std::uint8_t>(static_cast<std::uint32_t>(pcm)>>(b*8));}return at;
}
}

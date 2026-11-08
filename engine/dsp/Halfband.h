#pragma once
#include "Math.h"
#include <array>
#include <limits>
namespace natura::dsp {
class Halfband {
public:
  static constexpr std::array<double,6> even {
    0.007716626918123071, 0.08744775030801923, 0.2886179771344961,
    0.5453783237190883, 0.7716175898216582, 0.9513032883224761
  };
  static constexpr std::array<double,6> odd {
    0.033932439325449835, 0.17424909506870856, 0.4168983383585449,
    0.66486765633947, 0.8662151435020947, 0.9962862234558318
  };
  void reset() noexcept {
#if defined(__clang__) || defined(__GNUC__)
    for(auto& state:state_)state=Pair{0,0};
#else
    a_.fill(0); b_.fill(0);
#endif
    lastOdd_=0;
  }
  double pair(double first, double second) noexcept {
    const auto value=branches(first,second);
    const double result=0.5*(value[0]+lastOdd_);lastOdd_=value[1];return result;
  }
  std::array<double,2> branches(double first,double second) noexcept {
#if defined(__clang__) || defined(__GNUC__)
    Pair value{first,second};
    const Pair tiny{1e-25,1e-25};
    const Pair maximum{std::numeric_limits<double>::max(),std::numeric_limits<double>::max()};
    for(unsigned i=0;i<6;i++){
      const Pair coefficient{even[i],odd[i]};
      const Pair output=coefficient*value+state_[i];
      const Pair next=value-coefficient*output;
      const auto valid=((next>tiny)|(next<-tiny)) & (next<maximum) & (next>-maximum);
      state_[i]=std::bit_cast<Pair>(std::bit_cast<Bits>(next)&std::bit_cast<Bits>(valid));
      value=output;
    }
    return {value[0],value[1]};
#else
    for (unsigned i = 0; i < 6; i++) {
      const double y = even[i]*first+a_[i]; a_[i] = flush(first-even[i]*y); first = y;
      const double z = odd[i]*second+b_[i]; b_[i] = flush(second-odd[i]*z); second = z;
    }
    return {first,second};
#endif
  }
private:
#if defined(__clang__) || defined(__GNUC__)
  typedef double Pair __attribute__((vector_size(16)));
  typedef std::uint64_t Bits __attribute__((vector_size(16)));
  Pair state_[6]{};
#else
  std::array<double,6> a_{},b_{};
#endif
  double lastOdd_{};
};
class Decimator {
public:
  void reset() noexcept { for (auto& stage : stages_) stage.reset(); }
  double tick(const std::array<double,8>& input, unsigned factor) noexcept {
    std::array<double,8> values = input;
    unsigned count = factor;
    unsigned stage = 0;
    while (count > 1) {
      for (unsigned i = 0; i < count/2; i++) values[i] = stages_[stage].pair(values[i*2], values[i*2+1]);
      count /= 2; ++stage;
    }
    return values[0];
  }
private:
  std::array<Halfband,3> stages_{};
};
class Interpolator {
public:
  void reset() noexcept { for(auto& stage:stages_)stage.reset(); }
  std::array<double,8> tick(double input,unsigned factor) noexcept {
    std::array<double,8> values{};values[0]=input;
    unsigned count=1,stage=0;
    while(count<factor){
      std::array<double,8> next{};
      for(unsigned i=0;i<count;i++){const auto pair=stages_[stage].branches(values[i],values[i]);next[i*2]=pair[0];next[i*2+1]=pair[1];}
      values=next;count*=2;++stage;
    }
    return values;
  }
private:
  std::array<Halfband,3> stages_{};
};
}

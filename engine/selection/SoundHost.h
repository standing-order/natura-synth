#pragma once
#include "SoundGenome.h"
#include "SoundFitness.h"
namespace natura::selection {
class SoundHost {
public:
  Session base{},second{},scratch{};SoundFitness fitness{};
  bool parent(unsigned i,const Session& value){if(i>=8)return false;if(!parents_)parents_.reset(new(std::nothrow) Session[8]);if(!parents_)return false;parents_[i]=value;return true;}
  bool candidate(Session& out,unsigned kind,unsigned kept,double amount,unsigned locks,bool perParameter,unsigned seed,std::array<unsigned,2>* parentIndices=nullptr){
    if(kind>2||locks>=64||locks==63||amount<amountMinimum||amount>amountMaximum)return false;std::uint32_t random=seed?seed:1;
    const Session* a=&base,*b=&second;
    std::array<unsigned,2> chosen{};
    if(kind==2){
      if(!parents_||!kept||kept>255)return false;
      std::array<unsigned,8> selected{};unsigned n=0;
      for(unsigned i=0;i<8;i++)if(kept&(1u<<i))selected[n++]=i;
      chosen[0]=selected[randomStep(random)%n];
      chosen[1]=selected[randomStep(random)%n];
      a=&parents_[chosen[0]];b=&parents_[chosen[1]];
    }
    if(kind==0)mutateSound(*a,out,amount,locks,random);else{breedSound(*a,*b,scratch,locks,perParameter,random);mutateSound(scratch,out,amount*.1,locks,random);}
    if(!SessionCodec::validate(out)||out==*a)return false;
    if(kind==2&&parentIndices)*parentIndices=chosen;
    return true;
  }
private:std::unique_ptr<Session[]> parents_{};
};
}

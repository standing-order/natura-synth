#pragma once
#include "SoundGenome.h"
#include "SoundFitness.h"
namespace natura::selection {
class SoundHost {
public:
  Session base{},second{},scratch{};SoundFitness fitness{};
  bool parent(unsigned i,const Session& value){if(i>=8)return false;if(!parents_)parents_.reset(new(std::nothrow) Session[8]);if(!parents_)return false;parents_[i]=value;return true;}
  bool candidate(Session& out,unsigned kind,unsigned kept,double amount,unsigned locks,bool perParameter,unsigned seed){
    if(kind>2||locks>=64||locks==63||amount<amountMinimum||amount>amountMaximum)return false;std::uint32_t random=seed?seed:1;
    const Session* a=&base,*b=&second;if(kind==2){if(!parents_||!kept||kept>255)return false;std::array<unsigned,8> selected{};unsigned n=0;for(unsigned i=0;i<8;i++)if(kept&(1u<<i))selected[n++]=i;a=&parents_[selected[randomStep(random)%n]];b=&parents_[selected[randomStep(random)%n]];}
    if(kind==0)mutateSound(*a,out,amount,locks,random);else{breedSound(*a,*b,scratch,locks,perParameter,random);mutateSound(scratch,out,amount*.1,locks,random);}return SessionCodec::validate(out)&&out!=*a;
  }
private:std::unique_ptr<Session[]> parents_{};
};
}

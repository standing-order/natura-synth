#pragma once
#include "Pattern.h"
namespace natura::seq {
// All edits operate on complete steps, including lanes and parameter locks.
class Editor {
public:
  bool copy(const Pattern& p,unsigned start,unsigned count)noexcept {
    if(!range(p,start,count))return false;
    clipboard_=p;start_=start;count_=count;return true;
  }
  bool paste(Pattern& p,unsigned start)const noexcept {
    if(!count_||start>=p.length()||count_>p.length()-start)return false;
    // Preserve destination slot identities by remapping compatible lock slots.
    std::array<unsigned,lockCount> slots{};slots.fill(~0u);
    auto parameters=p.lockParameters;
    for(unsigned l=0;l<lockCount;l++){
      bool used=false;for(unsigned s=0;s<count_;s++)used|=clipboard_.steps[start_+s].locked[l];
      if(!used)continue;
      const auto parameter=clipboard_.lockParameters[l];
      for(unsigned j=0;j<lockCount;j++)if(parameters[j]==parameter){slots[l]=j;break;}
      if(slots[l]==~0u)for(unsigned j=0;j<lockCount;j++)if(parameters[j]==~0u){parameters[j]=parameter;slots[l]=j;break;}
      if(slots[l]==~0u)return false;
    }
    p.lockParameters=parameters;
    for(unsigned i=0;i<count_;i++){
      auto step=clipboard_.steps[start_+i];const auto locks=step.locks;const auto enabled=step.locked;
      step.locked.fill(false);step.locks.fill(0);
      for(unsigned l=0;l<lockCount;l++)if(enabled[l]){step.locked[slots[l]]=true;step.locks[slots[l]]=locks[l];}
      for(unsigned n=0;n<step.noteCount;n++)step.notes[n]=snap(static_cast<int>(step.notes[n]),static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root)));
      step.values[static_cast<unsigned>(StepField::note)]=step.notes[0];p.steps[start+i]=step;
    }
    return true;
  }
  // Clear, shift left/right, reverse, double, scale-aware randomize.
  bool transform(Pattern& p,unsigned tool,unsigned start,unsigned count,double amount,std::uint32_t seed)noexcept {
    if(!range(p,start,count)||tool>5||!std::isfinite(amount)||amount<0||amount>100)return false;
    auto first=p.steps.begin()+start,last=first+count;
    switch(tool){
      case 0:for(auto it=first;it!=last;++it)*it=Step{};break;
      case 1:std::rotate(first,first+1,last);break;
      case 2:std::rotate(first,last-1,last);break;
      case 3:std::reverse(first,last);break;
      case 4:{const unsigned length=p.length();if(length>stepCount/2)return false;for(unsigned i=0;i<length;i++)p.steps[length+i]=p.steps[i];p.set(static_cast<unsigned>(PatternField::length),length*2);for(auto f:{PatternField::lane1Length,PatternField::lane2Length})p.set(static_cast<unsigned>(f),std::min<double>(stepCount,p.get(f)*2));break;}
      case 5:{for(auto it=first;it!=last;++it)if(random(seed)/4294967296.0<amount*.01){
        it->set(static_cast<unsigned>(StepField::on),random(seed)&1);
        for(unsigned n=0;n<it->noteCount;n++)it->notes[n]=snap(static_cast<int>(it->notes[n])+static_cast<int>(random(seed)%25)-12,static_cast<unsigned>(p.get(PatternField::scale)),static_cast<unsigned>(p.get(PatternField::root)));
        it->values[static_cast<unsigned>(StepField::note)]=it->notes[0];
        it->set(static_cast<unsigned>(StepField::velocity),32+random(seed)%96);
        it->set(static_cast<unsigned>(StepField::gate),25+random(seed)%76);
      }
      break;}
    }
    return true;
  }
private:
  static bool range(const Pattern& p,unsigned start,unsigned count)noexcept{return count&&start<p.length()&&count<=p.length()-start;}
  Pattern clipboard_{};unsigned start_{},count_{};
};
}

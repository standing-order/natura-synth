#pragma once
#include <array>
#include <cmath>
#include <vector>
namespace natura::selection {
// Original implementation of BS.1770-5 Annex 1, stereo, 48 kHz only.
// https://www.itu.int/rec/R-REC-BS.1770/en (Tables 1/2; 400 ms, 75% overlap).
class Loudness48 {
  struct Filter {double z1{},z2{};double tick(double x,double b0,double b1,double b2,double a1,double a2){const double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}};
public:
  void reset(){shelf_={};highpass_={};hops_={};blocks_.clear();blocks_.reserve(1000);hopFrames_=hop_=completed_=0;energy_=0;}
  void sample(double l,double r){double sum=0;for(unsigned ch=0;ch<2;ch++){const double a=shelf_[ch].tick(ch?r:l,1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,.73248077421585);const double b=highpass_[ch].tick(a,1,-2,1,-1.99004745483398,.99007225036621);sum+=b*b;}energy_+=sum;
    if(++hopFrames_==4800){hops_[hop_]=energy_/4800;hop_=(hop_+1)%4;hopFrames_=0;energy_=0;if(++completed_>=4){double mean=0;for(double value:hops_)mean+=value*.25;blocks_.push_back(mean);}}
  }
  double integrated()const {double sum=0;unsigned count=0;const auto level=[](double energy){return energy>0?-.691+10*std::log10(energy):-200.;};for(double e:blocks_)if(level(e)>-70){sum+=e;++count;}if(!count)return -200;const double relative=level(sum/count)-10;sum=0;count=0;for(double e:blocks_)if(level(e)>-70&&level(e)>relative){sum+=e;++count;}return count?level(sum/count):-200;}
private:std::array<Filter,2>shelf_{},highpass_{};std::array<double,4>hops_{};std::vector<double>blocks_;unsigned hopFrames_{},hop_{},completed_{};double energy_{};
};
}

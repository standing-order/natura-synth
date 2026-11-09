#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <vector>
namespace measurement {
using Complex = std::complex<double>;
// Fourth-order Butterworth high-pass, two independently derived bilinear sections.
inline double highpassPeak(const std::vector<double>& audio,double cutoff=8000,double rate=48000,std::size_t* peakIndex=nullptr) {
  std::size_t frame=0;double peak=0;std::array<std::array<double,2>,2> state{};
  const double w=2*3.14159265358979323846*cutoff/rate,c=std::cos(w),s=std::sin(w);
  const std::array<double,2> q {0.541196100146197,1.306562964876377};
  for(double sample:audio){
    for(unsigned section=0;section<2;section++){
      const double a=s/(2*q[section]),reciprocal=1/(1+a);
      const double b0=(1+c)*0.5*reciprocal,b1=-(1+c)*reciprocal,b2=b0,a1=-2*c*reciprocal,a2=(1-a)*reciprocal;
      const double out=b0*sample+state[section][0];state[section][0]=b1*sample-a1*out+state[section][1];state[section][1]=b2*sample-a2*out;sample=out;
    }
    if(std::abs(sample)>peak){peak=std::abs(sample);if(peakIndex)*peakIndex=frame;}++frame;
  }
  return peak;
}
inline std::vector<Complex> fft(std::vector<Complex> values) {
  const auto n = values.size();
  for (std::size_t i=1,j=0;i<n;i++) {
    std::size_t bit=n>>1;
    for (;j&bit;bit>>=1) j^=bit;
    j^=bit; if(i<j) std::swap(values[i],values[j]);
  }
  for (std::size_t length=2;length<=n;length<<=1) {
    const double angle=-2*3.14159265358979323846/length;
    const Complex step(std::cos(angle),std::sin(angle));
    for(std::size_t base=0;base<n;base+=length) {
      Complex w(1,0);
      for(std::size_t j=0;j<length/2;j++) {
        const auto a=values[base+j],b=values[base+j+length/2]*w;
        values[base+j]=a+b;values[base+j+length/2]=a-b;w*=step;
      }
    }
  }
  return values;
}
inline std::vector<Complex> spectrum(const std::vector<double>& input) {
  std::vector<Complex> data(input.size());
  for (std::size_t i=0;i<input.size();i++) {
    const double angle=2*3.14159265358979323846*i/input.size();
    const double window=0.35875-0.48829*std::cos(angle)+0.14128*std::cos(2*angle)-0.01168*std::cos(3*angle);
    data[i]=input[i]*window;
  }
  return fft(std::move(data));
}
inline double aliasDb(const std::vector<double>& audio, unsigned fundamentalBin, double rate=48000) {
  const auto bins=spectrum(audio);std::vector<bool> harmonic(audio.size()/2,false);
  for(unsigned h=fundamentalBin;h<harmonic.size();h+=fundamentalBin)
    for(int offset=-5;offset<=5;offset++) if(static_cast<int>(h)+offset>=0 && h+offset<harmonic.size()) harmonic[h+offset]=true;
  double alias=0;
  for(unsigned i=6;i<20000*audio.size()/rate;i++) if(!harmonic[i]) alias=std::max(alias,std::abs(bins[i]));
  return 20*std::log10(std::max(alias,1e-30)/std::abs(bins[fundamentalBin]));
}
}

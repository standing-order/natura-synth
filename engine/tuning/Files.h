#pragma once
#include "Tuning.h"
#include <charconv>
#include <string>
#include <string_view>
#include <cstdlib>
#if defined(__APPLE__)
#include <xlocale.h>
#elif defined(__linux__) || defined(_WIN32)
#include <locale.h>
#endif
namespace natura::tuning {
class Lines {
public:
  explicit Lines(std::string_view text):text_(text){if(text_.starts_with("\xef\xbb\xbf"))text_.remove_prefix(3);}
  bool next(std::string_view& line,bool blank=false)noexcept {
    while(!text_.empty()){
      auto at=text_.find('\n');line=trim(text_.substr(0,at));text_=at==text_.npos?std::string_view{}:text_.substr(at+1);
      if(line.starts_with('!'))continue;
      if(!line.empty()||blank)return true;
    }return false;
  }
  static std::string_view trim(std::string_view s)noexcept {while(!s.empty()&&(s.front()==' '||s.front()=='\t'||s.front()=='\r'))s.remove_prefix(1);while(!s.empty()&&(s.back()==' '||s.back()=='\t'||s.back()=='\r'))s.remove_suffix(1);return s;}
private:std::string_view text_;
};
inline std::string_view token(std::string_view s)noexcept{return s.substr(0,s.find_first_of(" \t!"));}
template<class T>inline bool integer(std::string_view s,T& value)noexcept {s=token(s);if(s.starts_with('+'))s.remove_prefix(1);const auto r=std::from_chars(s.data(),s.data()+s.size(),value);return r.ec==std::errc{}&&r.ptr==s.data()+s.size();}
// File boundary only: fixed C locale on native hosts and standalone WASM.
inline bool decimal(std::string_view s,double& value) {
  s=token(s);if(s.empty()||s.size()>128)return false;
  for(char c:s)if((c<'0'||c>'9')&&c!='+'&&c!='-'&&c!='.'&&c!='e'&&c!='E')return false;
  const std::string input(s);char* end=nullptr;
#if defined(_WIN32)
  static _locale_t locale=_create_locale(LC_NUMERIC,"C");if(!locale)return false;value=_strtod_l(input.c_str(),&end,locale);
#elif defined(__APPLE__) || defined(__linux__)
  static locale_t locale=newlocale(LC_NUMERIC_MASK,"C",nullptr);if(!locale)return false;value=strtod_l(input.c_str(),&end,locale);
#else
  value=std::strtod(input.c_str(),&end);
#endif
  return end==input.c_str()+input.size()&&end!=input.c_str()&&std::isfinite(value);
}
inline bool pitch(std::string_view line,double& cents) {
  const auto s=token(line);if(s.empty())return false;
  std::size_t at=(s.front()=='+'||s.front()=='-')?1:0;const auto first=at;
  while(at<s.size()&&s[at]>='0'&&s[at]<='9')++at;
  if(at<s.size()&&s[at]=='.'){
    ++at;while(at<s.size()&&s[at]>='0'&&s[at]<='9')++at;
    if(at<s.size()&&(s[at]=='e'||s[at]=='E')){auto end=at+1;if(end<s.size()&&(s[end]=='+'||s[end]=='-'))++end;const auto digits=end;while(end<s.size()&&s[end]>='0'&&s[end]<='9')++end;if(end>digits)at=end;}
    return decimal(s.substr(0,at),cents)&&std::abs(cents)<=96000;
  }
  if(at==first)return false;
  std::uint64_t numerator=0,denominator=1;if(!integer(s.substr(0,at),numerator)||!numerator)return false;
  if(at<s.size()&&s[at]=='/'){
    const auto begin=++at;if(at<s.size()&&s[at]=='+')++at;while(at<s.size()&&s[at]>='0'&&s[at]<='9')++at;
    if(!integer(s.substr(begin,at-begin),denominator)||!denominator||s.find('/',at)!=s.npos)return false;
  }
  // Scala permits trailing pitch labels, including labels without whitespace.
  cents=1200*dsp::log2(static_cast<double>(numerator)/static_cast<double>(denominator));return std::isfinite(cents)&&std::abs(cents)<=96000;
}
inline bool fileValid(std::string_view text)noexcept{return text.size()<=maximumFileBytes&&text.find('\0')==text.npos;}
inline bool readScale(std::string_view text,State& target,std::string& error){
  const auto fail=[&](std::string_view s){error=s;return false;};if(!fileValid(text))return fail("Choose a Scala file within 64 KiB without NUL bytes.");
  Lines lines(text);std::string_view line;Scale scale{};scale.cents.fill(0);
  if(!lines.next(line,true)||!lines.next(line)||!integer(line,scale.count)||scale.count>maximumDegrees)return fail("Scala file needs a description and 0–1024 scale degrees.");
  for(unsigned i=1;i<=scale.count;i++)if(!lines.next(line)||!pitch(line,scale.cents[i]))return fail("Invalid or missing Scala cents/ratio entry.");
  if(lines.next(line))return fail("Scala file contains more pitches than its declared count.");
  auto next=target;next.table={};next.scale=scale;next.scaleLoaded=true;
  // A new scale starts with linear mapping. Import its KBM afterward or together.
  next.mapping={};next.mappingLoaded=false;
  if(!next.rebuild())return fail("This Scala scale cannot form a valid tuning.");
  target=next;error.clear();return true;
}
inline bool readMapping(std::string_view text,State& target,std::string& error){
  const auto fail=[&](std::string_view s){error=s;return false;};if(!fileValid(text))return fail("Choose a KBM file within 64 KiB without NUL bytes.");
  Lines lines(text);std::string_view line;Mapping map{};
  for(auto* field:{&map.count,&map.first,&map.last,&map.middle,&map.reference})if(!lines.next(line)||!integer(line,*field))return fail("Invalid KBM map size or MIDI note field.");
  if(map.count>maximumMap||!lines.next(line)||!decimal(line,map.frequency)||!lines.next(line)||!integer(line,map.octave))return fail("Invalid KBM reference frequency or formal octave.");
  for(unsigned i=0;i<map.count;i++){map.degrees[i]=unmapped;if(!lines.next(line))continue;const auto t=token(line);if(t!="x"&&t!="X"&&!integer(t,map.degrees[i]))return fail("KBM entries must be scale degrees or x.");}
  if(lines.next(line))return fail("KBM file contains more entries than its map size.");
  auto next=target;next.table={};next.mapping=map;next.mappingLoaded=true;if(!next.rebuild())return fail("Invalid KBM range, reference key or tuning values.");target=next;error.clear();return true;
}
}

#pragma once
#include <charconv>
#include <cmath>
#include <string>
#include <string_view>
#include <cstdlib>
#if defined(__APPLE__) || defined(__linux__) || defined(_WIN32)
#include <locale.h>
#endif
#include <utility>
#include <vector>
namespace natura::json {
// File/worker boundary only. The real-time engine never calls this parser.
struct Value {
  enum Type {Null,Boolean,Number,String,Array,Object} type{Null};
  double number{};std::string text;std::vector<Value> array;std::vector<std::pair<std::string,Value>> object;
  Value()=default;explicit Value(double n):type(Number),number(n){}explicit Value(bool b):type(Boolean),number(b){}
  explicit Value(std::string_view s):type(String),text(s){}
  static Value list(){Value v;v.type=Array;return v;}static Value map(){Value v;v.type=Object;return v;}
  const Value* get(std::string_view key)const {for(const auto& p:object)if(p.first==key)return &p.second;return nullptr;}
  void set(std::string_view key,Value value){for(auto& p:object)if(p.first==key){p.second=std::move(value);return;}object.emplace_back(key,std::move(value));}
};
inline bool utf8(std::string_view s){
  for(std::size_t i=0;i<s.size();){const auto c=static_cast<unsigned char>(s[i++]);if(c<128)continue;unsigned n=0,cp=0,min=0;
    if(c>=0xc2&&c<=0xdf){n=1;cp=c&31;min=128;}else if(c>=0xe0&&c<=0xef){n=2;cp=c&15;min=2048;}else if(c>=0xf0&&c<=0xf4){n=3;cp=c&7;min=65536;}else return false;
    if(i+n>s.size())return false;while(n--){const auto b=static_cast<unsigned char>(s[i++]);if((b&192)!=128)return false;cp=(cp<<6)|(b&63);}if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return false;
  }return true;
}
class Parser {
public:
  static constexpr std::size_t maximumBytes=2*1024*1024;
  bool read(std::string_view text,Value& value){input_=text;at_=nodes_=0;return text.size()<=maximumBytes&&utf8(text)&&parse(value,0)&&space()&&at_==text.size();}
private:
  bool space(){while(at_<input_.size()&&(input_[at_]==' '||input_[at_]=='\n'||input_[at_]=='\r'||input_[at_]=='\t'))++at_;return true;}
  bool take(char c){space();if(at_==input_.size()||input_[at_]!=c)return false;++at_;return true;}
  bool hex(unsigned& n){n=0;for(unsigned i=0;i<4;i++){if(at_==input_.size())return false;const char c=input_[at_++];unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;if(d==16)return false;n=n*16+d;}return true;}
  bool string(std::string& out){
    if(!take('"'))return false;out.clear();while(at_<input_.size()){const auto c=static_cast<unsigned char>(input_[at_++]);if(c=='"')return true;if(c<32)return false;if(c!='\\'){out+=static_cast<char>(c);continue;}if(at_==input_.size())return false;
      const char e=input_[at_++];if(e=='"'||e=='\\'||e=='/')out+=e;else if(e=='b')out+='\b';else if(e=='f')out+='\f';else if(e=='n')out+='\n';else if(e=='r')out+='\r';else if(e=='t')out+='\t';else if(e=='u'){
        unsigned cp;if(!hex(cp))return false;if(cp>=0xd800&&cp<=0xdbff){if(at_+2>input_.size()||input_.substr(at_,2)!="\\u")return false;at_+=2;unsigned low;if(!hex(low)||low<0xdc00||low>0xdfff)return false;cp=0x10000+((cp-0xd800)<<10)+low-0xdc00;}else if(cp>=0xdc00&&cp<=0xdfff)return false;
        if(cp<128)out+=static_cast<char>(cp);else if(cp<2048){out+=static_cast<char>(192|(cp>>6));out+=static_cast<char>(128|(cp&63));}else if(cp<65536){out+=static_cast<char>(224|(cp>>12));out+=static_cast<char>(128|((cp>>6)&63));out+=static_cast<char>(128|(cp&63));}else{out+=static_cast<char>(240|(cp>>18));out+=static_cast<char>(128|((cp>>12)&63));out+=static_cast<char>(128|((cp>>6)&63));out+=static_cast<char>(128|(cp&63));}
      }else return false;
    }return false;
  }
  bool parse(Value& v,unsigned depth){
    space();if(depth>48||++nodes_>250000||at_==input_.size())return false;const char c=input_[at_];
    if(c=='"'){v.type=Value::String;return string(v.text);}if(c=='['){++at_;v=Value::list();space();if(take(']'))return true;do{v.array.emplace_back();if(!parse(v.array.back(),depth+1))return false;if(take(']'))return true;}while(take(','));return false;}
    if(c=='{'){++at_;v=Value::map();if(take('}'))return true;do{std::string key;if(!string(key)||v.get(key)||!take(':'))return false;Value item;if(!parse(item,depth+1))return false;v.object.emplace_back(std::move(key),std::move(item));if(take('}'))return true;}while(take(','));return false;}
    for(const auto literal:{std::string_view("null"),std::string_view("true"),std::string_view("false")})if(input_.substr(at_,literal.size())==literal){at_+=literal.size();v=literal=="null"?Value{}:Value(literal=="true");return true;}
    const auto start=at_;if(c=='-')++at_;if(at_==input_.size())return false;if(input_[at_]=='0')++at_;else{if(input_[at_]<'1'||input_[at_]>'9')return false;while(at_<input_.size()&&input_[at_]>='0'&&input_[at_]<='9')++at_;}
    if(at_<input_.size()&&input_[at_]=='.'){++at_;const auto first=at_;while(at_<input_.size()&&input_[at_]>='0'&&input_[at_]<='9')++at_;if(first==at_)return false;}
    if(at_<input_.size()&&(input_[at_]=='e'||input_[at_]=='E')){++at_;if(at_<input_.size()&&(input_[at_]=='+'||input_[at_]=='-'))++at_;const auto first=at_;while(at_<input_.size()&&input_[at_]>='0'&&input_[at_]<'9'+1)++at_;if(first==at_)return false;}
    const std::string token(input_.substr(start,at_-start));char* end=nullptr;double n=0;
#if defined(_WIN32)
    static _locale_t numericLocale=_create_locale(LC_NUMERIC,"C");if(!numericLocale)return false;n=_strtod_l(token.c_str(),&end,numericLocale);
#elif defined(__APPLE__) || defined(__linux__)
    static locale_t numericLocale=newlocale(LC_NUMERIC_MASK,"C",nullptr);if(!numericLocale)return false;n=strtod_l(token.c_str(),&end,numericLocale);
#else
    // Standalone WASM's libc has the fixed C numeric locale.
    n=std::strtod(token.c_str(),&end);
#endif
    if(end!=token.c_str()+token.size()||!std::isfinite(n))return false;v=Value(n);return true;
  }
  std::string_view input_;std::size_t at_{},nodes_{};
};
inline void quote(std::string& out,std::string_view text){out+='"';constexpr char hex[]="0123456789abcdef";for(unsigned char c:text){if(c=='"'||c=='\\'){out+='\\';out+=static_cast<char>(c);}else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}else out+=static_cast<char>(c);}out+='"';}
inline bool append(std::string& out,const Value& v){
  if(out.size()>Parser::maximumBytes)return false;
  switch(v.type){case Value::Null:out+="null";break;case Value::Boolean:out+=v.number?"true":"false";break;case Value::Number:{if(!std::isfinite(v.number))return false;char b[32];const auto r=std::to_chars(b,b+sizeof b,v.number);if(r.ec!=std::errc{})return false;out.append(b,r.ptr);break;}case Value::String:if(!utf8(v.text))return false;quote(out,v.text);break;
    case Value::Array:out+='[';for(std::size_t i=0;i<v.array.size();i++){if(i)out+=',';if(!append(out,v.array[i]))return false;}out+=']';break;
    case Value::Object:out+='{';for(std::size_t i=0;i<v.object.size();i++){if(i)out+=',';quote(out,v.object[i].first);out+=':';if(!append(out,v.object[i].second))return false;}out+='}';break;
  }return out.size()<=Parser::maximumBytes;
}
inline std::string write(const Value& v){std::string out;return append(out,v)?out:std::string{};}
}

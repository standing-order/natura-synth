#pragma once
#include "Json.h"
#include "../SessionCodec.h"
#include "State.h"
namespace natura::patch {
struct Metadata {
  std::string id,name{"Untitled"},author{"DJ Natural Selection"},category{"Bass"},description,createdAt;
  std::vector<std::string> tags,parentIds;unsigned rating{};bool favorite{},needsListeningReview{true};
  // Optional display identity. An empty string keeps legacy documents byte-for-byte unchanged.
  std::string organism;
  bool operator==(const Metadata&)const=default;
};
struct Document {Session session{};Metadata metadata{};bool project{},demo{true};};
class Documents {
  using V=json::Value;
public:
  static constexpr unsigned schemaVersion=3;
  static void initialize(Document& d){for(unsigned i=0;i<parameters.size();i++)d.session.values[i]=parameters[i].initial;for(unsigned i=0;i<fx::moduleCount;i++)d.session.effects[i]=i;d.session.plan.compile();}
  static std::string write(const Document& d){
    V root=V::map();root.set("format",V(d.project?std::string_view("naturaproj"):std::string_view("natura")));root.set("schemaVersion",V(d.session.tuning.table.external?3.:d.session.tuning.standard()?1.:2.));root.set("parameterSchemaVersion",V(double(parameterSchemaVersion)));root.set("metadata",metadata(d.metadata));
    V p=V::map();for(unsigned i=0;i<parameters.size();i++){V value=V::map();value.set("value",V(d.session.values[i]));value.set("unit",V(parameterUnits[i]));p.set(parameters[i].id,std::move(value));}root.set("parameters",std::move(p));root.set("modMatrix",plan(d.session.plan));root.set("effects",numbers(d.session.effects));root.set("seed",V(double(d.session.seed)));root.set("basicPatch",V(double(d.session.patch)));
    root.set("hasDemo",V(d.demo));root.set("selectedPattern",V(double(d.session.pattern)));root.set("chord",numbers(d.session.chord));root.set("chordCount",V(double(d.session.chordCount)));
    if(!d.session.tuning.standard())root.set("tuning",tuningJson(d.session.tuning));
    root.set("midiScope",V(double(d.session.mappingScope)));
    V morph;if(d.session.morph.active){morph=V::map();morph.set("a",soundJson(d.session.morph.a));morph.set("b",soundJson(d.session.morph.b));}root.set("evolveParents",std::move(morph));
    V patterns=V::list();if(d.project)for(const auto& pattern:d.session.patterns)patterns.array.push_back(patternJson(pattern));else patterns.array.push_back(patternJson(d.session.patterns[d.session.pattern]));root.set("patterns",std::move(patterns));
    if(d.project){V song=V::map();song.set("count",V(double(d.session.song.count)));song.set("loop",V(d.session.song.loop));song.set("mode",V(d.session.songMode));V entries=V::list();for(const auto& e:d.session.song.entries){V a=V::list();a.array={V(double(e.pattern)),V(double(e.repeats)),V(double(e.transpose))};entries.array.push_back(std::move(a));}song.set("entries",std::move(entries));root.set("song",std::move(song));}
    V maps=V::list();for(const auto& m:d.session.mappings){V map=V::list();map.array={V(m.parameter<parameters.size()?parameters[m.parameter].id:std::string_view{}),V(double(m.cc)),V(double(m.channel)),V(double(m.scope)),V(m.low),V(m.high)};maps.array.push_back(std::move(map));}root.set("midiMappings",std::move(maps));return json::write(root);
  }
  // Parse into caller-owned staging. Only publish it after this returns true.
  static bool read(std::string_view text,Document& d,std::string& error){
    const auto fail=[&](std::string_view message){error=message;return false;};V root;json::Parser parser;if(!parser.read(text,root)||root.type!=V::Object)return fail("Invalid JSON, duplicate key, UTF-8 or file size.");
    unsigned version=0;if(!integer(root.get("schemaVersion"),version)||version>schemaVersion)return fail("Unsupported file schema version.");
    if(version==0&&!migrate0(root))return fail("Invalid version 0 file.");
    const auto* format=root.get("format");if(!format||format->type!=V::String||(format->text!="natura"&&format->text!="naturaproj"))return fail("Choose a .natura preset or .naturaproj project.");
    std::destroy_at(&d);std::construct_at(&d);initialize(d);d.project=format->text=="naturaproj";unsigned paramVersion=parameterSchemaVersion;if(!integer(root.get("parameterSchemaVersion"),paramVersion)||paramVersion<1||paramVersion>parameterSchemaVersion)return fail("Unsupported parameter schema version.");
    if(!readMetadata(root.get("metadata"),d.metadata))return fail("Invalid preset metadata.");const auto* p=root.get("parameters");if(!p||p->type!=V::Object)return fail("Missing parameters.");
    if(paramVersion==parameterSchemaVersion&&p->object.size()!=parameters.size())return fail("Incomplete current parameter set.");
    for(const auto& item:p->object){const unsigned i=find(item.first);if(i>=parameters.size())return fail("Unknown parameter ID.");const V* value=item.second.get("value"),*unit=item.second.get("unit");if(!value||value->type!=V::Number||!unit||unit->type!=V::String||unit->text!=parameterUnits[i]||value->number<parameters[i].minimum||value->number>parameters[i].maximum)return fail("Invalid parameter value or unit.");d.session.values[i]=value->number;}
    if(!readPlan(root.get("modMatrix"),d.session.plan)||!readNumbers(root.get("effects"),d.session.effects)||!integer(root.get("seed"),d.session.seed)||!integer(root.get("basicPatch"),d.session.patch)||!integer(root.get("selectedPattern"),d.session.pattern)||d.session.pattern>=seq::patternCount||!boolean(root.get("hasDemo"),d.demo)||!readNumbers(root.get("chord"),d.session.chord)||!integer(root.get("chordCount"),d.session.chordCount))return fail("Invalid sound state.");
    const auto* patterns=root.get("patterns");if(!patterns||patterns->type!=V::Array||patterns->array.size()!=(d.project?seq::patternCount:1))return fail("Invalid pattern bank.");for(unsigned i=0;i<patterns->array.size();i++)if(!readPattern(patterns->array[i],d.session.patterns[d.project?i:d.session.pattern]))return fail("Invalid demo or project pattern.");
    if(d.project){const auto* song=root.get("song");if(!song||!integer(song->get("count"),d.session.song.count)||!boolean(song->get("loop"),d.session.song.loop)||!boolean(song->get("mode"),d.session.songMode))return fail("Invalid song.");const auto* entries=song->get("entries");if(!entries||entries->type!=V::Array||entries->array.size()!=seq::songEntries)return fail("Invalid song entries.");for(unsigned i=0;i<seq::songEntries;i++){std::array<int,3> a{};if(!readNumbers(&entries->array[i],a)||a[0]<0||a[1]<0)return fail("Invalid song entry.");d.session.song.entries[i]={unsigned(a[0]),unsigned(a[1]),a[2]};}}
    const auto* maps=root.get("midiMappings");if(!maps||maps->type!=V::Array||maps->array.size()!=mod::learnMappings)return fail("Invalid MIDI mappings.");for(unsigned i=0;i<mod::learnMappings;i++){const auto& a=maps->array[i];auto& m=d.session.mappings[i];if(a.type!=V::Array||a.array.size()!=6||!destination(&a.array[0],m.parameter)||!integer(&a.array[1],m.cc)||!integer(&a.array[2],m.channel)||!integer(&a.array[3],m.scope)||a.array[4].type!=V::Number||a.array[5].type!=V::Number)return fail("Invalid MIDI mapping.");m.low=a.array[4].number;m.high=a.array[5].number;}
    if(const auto* morph=root.get("evolveParents");morph&&morph->type!=V::Null){d.session.morph.active=true;if(!readSound(morph->get("a"),d.session.morph.a)||!readSound(morph->get("b"),d.session.morph.b))return fail("Invalid Evolve parents.");}
    if(const auto* scope=root.get("midiScope");scope&&!integer(scope,d.session.mappingScope))return fail("Invalid MIDI scope.");
    if(version>=2){if(!readTuning(root.get("tuning"),d.session.tuning)||(d.session.tuning.table.external&&version<3))return fail("Invalid tuning state.");}else if(root.get("tuning"))return fail("Tuning requires file schema version 2.");
    if(!SessionCodec::validate(d.session))return fail("State is outside the engine's supported ranges.");error.clear();return true;
  }
  static unsigned find(std::string_view id){for(unsigned i=0;i<parameters.size();i++)if(parameters[i].id==id)return i;return parameters.size();}
  static bool readMetadata(const V* v,Metadata& m){
    if(!v||v->type!=V::Object)return false;for(auto pair:{std::pair{"id",&m.id},{"name",&m.name},{"author",&m.author},{"category",&m.category},{"description",&m.description},{"createdAt",&m.createdAt}}){const auto* s=v->get(pair.first);if(!s||s->type!=V::String||s->text.size()>2048||s->text.find('\0')!=std::string::npos)return false;*pair.second=s->text;}
    if(m.name.empty()||m.name.size()>128||m.id.size()>128||!integer(v->get("rating"),m.rating)||m.rating>5||!boolean(v->get("favorite"),m.favorite)||!boolean(v->get("needsListeningReview"),m.needsListeningReview))return false;
    constexpr std::array<std::string_view,11> categories{"Bass","Lead","Pad","Keys","Pluck","Brass","Strings","Sequence","Percussion","FX","Drone"};bool category=false;for(auto c:categories)category|=m.category==c;if(!category)return false;
    for(auto pair:{std::pair{"tags",&m.tags},{"parentIds",&m.parentIds}}){const auto* a=v->get(pair.first);if(!a||a->type!=V::Array||a->array.size()>16)return false;pair.second->clear();for(const auto& s:a->array){if(s.type!=V::String||s.text.empty()||s.text.size()>128)return false;pair.second->push_back(s.text);}}
    m.organism.clear();
    if(const auto* id=v->get("organism");id&&id->type==V::String&&validOrganism(id->text))m.organism=id->text;
    return true;
  }
  static V metadata(const Metadata& m){V v=V::map();for(const auto& pair:{std::pair{"id",&m.id},{"name",&m.name},{"author",&m.author},{"category",&m.category},{"description",&m.description},{"createdAt",&m.createdAt}})v.set(pair.first,V(*pair.second));for(const auto& pair:{std::pair{"tags",&m.tags},{"parentIds",&m.parentIds}}){V a=V::list();for(const auto& s:*pair.second)a.array.emplace_back(std::string_view(s));v.set(pair.first,std::move(a));}v.set("rating",V(double(m.rating)));v.set("favorite",V(m.favorite));v.set("needsListeningReview",V(m.needsListeningReview));
    if(validOrganism(m.organism))v.set("organism",V(m.organism));
    return v;
  }
private:
  static bool validOrganism(std::string_view id){
    return !id.empty()&&id.size()<=128&&id.find_first_not_of("0123456789abcdef")==std::string_view::npos;
  }
  static V tuningJson(const tuning::State& t){
    if(t.table.external){V v=V::map(),data=V::map(),pitch=V::list(),mapped=V::list();pitch.array.push_back(numbers(t.table.pitch));mapped.array.push_back(numbers(t.table.mapped));for(unsigned c=0;c<16;c++){pitch.array.push_back(numbers(t.table.channelPitch[c]));mapped.array.push_back(numbers(t.table.channelMapped[c]));}data.set("pitch",std::move(pitch));data.set("mapped",std::move(mapped));v.set("mtsEsp",std::move(data));return v;}
    V v=V::map(),scale=V::list(),m=V::map(),degrees=V::list();
    v.set("scaleLoaded",V(t.scaleLoaded));v.set("mappingLoaded",V(t.mappingLoaded));
    for(unsigned i=0;i<=t.scale.count;i++)scale.array.emplace_back(t.scale.cents[i]);v.set("scale",std::move(scale));
    for(auto field:{std::pair{"count",t.mapping.count},{"first",t.mapping.first},{"last",t.mapping.last},{"middle",t.mapping.middle},{"reference",t.mapping.reference}})m.set(field.first,V(double(field.second)));
    m.set("frequency",V(t.mapping.frequency));m.set("octave",V(double(t.mapping.octave)));
    for(unsigned i=0;i<t.mapping.count;i++)degrees.array.push_back(t.mapping.degrees[i]==tuning::unmapped?V{}:V(double(t.mapping.degrees[i])));
    m.set("degrees",std::move(degrees));v.set("mapping",std::move(m));return v;
  }
  static bool readTuning(const V* v,tuning::State& t){
    if(v&&v->type==V::Object)if(const auto* external=v->get("mtsEsp")){
      const auto* pitch=external->get("pitch"),*mapped=external->get("mapped");
      if(!pitch||!mapped||pitch->type!=V::Array||mapped->type!=V::Array||pitch->array.size()!=17||mapped->array.size()!=17||v->object.size()!=1)return false;
      t={};t.table.external=true;if(!readNumbers(&pitch->array[0],t.table.pitch)||!readNumbers(&mapped->array[0],t.table.mapped))return false;
      for(unsigned c=0;c<16;c++)if(!readNumbers(&pitch->array[c+1],t.table.channelPitch[c])||!readNumbers(&mapped->array[c+1],t.table.channelMapped[c]))return false;
      return t.rebuild();
    }
    if(!v||v->type!=V::Object||!boolean(v->get("scaleLoaded"),t.scaleLoaded)||!boolean(v->get("mappingLoaded"),t.mappingLoaded))return false;
    const auto* scale=v->get("scale"),*m=v->get("mapping");if(!scale||scale->type!=V::Array||scale->array.empty()||scale->array.size()>tuning::maximumDegrees+1||!m)return false;
    t.scale.cents.fill(0);t.scale.count=scale->array.size()-1;
    for(unsigned i=0;i<scale->array.size();i++){if(scale->array[i].type!=V::Number)return false;t.scale.cents[i]=scale->array[i].number;}
    auto& map=t.mapping;
    if(!integer(m->get("count"),map.count)||map.count>tuning::maximumMap||!integer(m->get("first"),map.first)||!integer(m->get("last"),map.last)||!integer(m->get("middle"),map.middle)||!integer(m->get("reference"),map.reference)||!integer(m->get("octave"),map.octave))return false;
    const auto* f=m->get("frequency"),*degrees=m->get("degrees");if(!f||f->type!=V::Number||!degrees||degrees->type!=V::Array||degrees->array.size()!=map.count)return false;map.frequency=f->number;
    map.degrees.fill(0);for(unsigned i=0;i<map.count;i++){if(degrees->array[i].type==V::Null)map.degrees[i]=tuning::unmapped;else if(!integer(&degrees->array[i],map.degrees[i]))return false;}
    return t.rebuild();
  }
  static V soundJson(const selection::Sound& s){V v=V::map(),params=V::map();for(unsigned i=0;i<parameters.size();i++)params.set(parameters[i].id,V(s.values[i]));v.set("parameters",std::move(params));v.set("modMatrix",plan(s.plan));v.set("effects",numbers(s.effects));return v;}
  static bool readSound(const V* v,selection::Sound& s){if(!v)return false;const auto* params=v->get("parameters");if(!params||params->type!=V::Object||params->object.size()!=parameters.size()||!readPlan(v->get("modMatrix"),s.plan)||!readNumbers(v->get("effects"),s.effects))return false;for(const auto& item:params->object){const unsigned i=find(item.first);if(i>=parameters.size()||item.second.type!=V::Number||item.second.number<parameters[i].minimum||item.second.number>parameters[i].maximum)return false;s.values[i]=item.second.number;}std::array<bool,fx::moduleCount> seen{};for(unsigned i=0;i<s.effects.size();i++){const auto n=s.effects[i];if(n>=fx::moduleCount||seen[n]||(i>=fx::movableCount&&n!=i))return false;seen[n]=true;}return true;}
  template<class T>static bool integer(const V* v,T& output){if(!v||v->type!=V::Number||!std::isfinite(v->number)||std::trunc(v->number)!=v->number||v->number<std::numeric_limits<T>::lowest()||v->number>std::numeric_limits<T>::max())return false;output=static_cast<T>(v->number);return true;}
  static bool boolean(const V* v,bool& b){if(!v||v->type!=V::Boolean)return false;b=v->number!=0;return true;}
  template<class T,std::size_t N>static V numbers(const std::array<T,N>& values){V v=V::list();for(auto n:values){if constexpr(std::is_same_v<T,bool>)v.array.emplace_back(n);else v.array.emplace_back(double(n));}return v;}
  template<class T,std::size_t N>static bool readNumbers(const V* v,std::array<T,N>& output){if(!v||v->type!=V::Array||v->array.size()!=N)return false;for(unsigned i=0;i<N;i++){if constexpr(std::is_same_v<T,bool>){if(!boolean(&v->array[i],output[i]))return false;}else if constexpr(std::is_integral_v<T>){if(!integer(&v->array[i],output[i]))return false;}else{if(v->array[i].type!=V::Number)return false;output[i]=v->array[i].number;}}return true;}
  static V id(unsigned parameter){return V(parameter<parameters.size()?parameters[parameter].id:std::string_view{});}
  static bool destination(const V* v,unsigned& p){if(!v||v->type!=V::String)return false;p=v->text.empty()?unsigned(parameters.size()):find(v->text);return v->text.empty()||p<parameters.size();}
  static V plan(const mod::Plan& p){V v=V::map(),routes=V::list(),macros=V::list(),labels=V::list();for(const auto& r:p.routes){V a=V::list();a.array={V(double(r.source)),id(r.destination),V(double(r.via)),V(double(r.curve))};routes.array.push_back(std::move(a));}for(unsigned m=0;m<mod::macroCount;m++){V targets=V::list();for(const auto& t:p.macros[m]){V a=V::list();a.array={id(t.destination),V(t.low),V(t.high),V(t.anchor)};targets.array.push_back(std::move(a));}macros.array.push_back(std::move(targets));labels.array.emplace_back(std::string_view(p.labels[m].data()));}v.set("routes",std::move(routes));v.set("macros",std::move(macros));v.set("labels",std::move(labels));return v;}
  static bool readPlan(const V* v,mod::Plan& p){if(!v)return false;const auto* routes=v->get("routes"),*macros=v->get("macros"),*labels=v->get("labels");if(!routes||routes->type!=V::Array||routes->array.size()!=mod::slots||!macros||macros->type!=V::Array||macros->array.size()!=mod::macroCount||!labels||labels->type!=V::Array||labels->array.size()!=mod::macroCount)return false;for(unsigned i=0;i<mod::slots;i++){const auto& a=routes->array[i];auto& r=p.routes[i];if(a.type!=V::Array||a.array.size()!=4||!integer(&a.array[0],r.source)||!destination(&a.array[1],r.destination)||!integer(&a.array[2],r.via)||!integer(&a.array[3],r.curve))return false;}for(unsigned m=0;m<mod::macroCount;m++){const auto& a=macros->array[m];if(a.type!=V::Array||a.array.size()!=mod::macroTargets||labels->array[m].type!=V::String||!p.label(m,labels->array[m].text.data(),labels->array[m].text.size()))return false;for(unsigned i=0;i<mod::macroTargets;i++){const auto& b=a.array[i];auto& t=p.macros[m][i];if(b.type!=V::Array||b.array.size()!=4||!destination(&b.array[0],t.destination)||b.array[1].type!=V::Number||b.array[2].type!=V::Number||b.array[3].type!=V::Number)return false;t.low=b.array[1].number;t.high=b.array[2].number;t.anchor=b.array[3].number;}}p.compile();return true;}
  static V patternJson(const seq::Pattern& p){V v=V::map();v.set("settings",numbers(p.values));V ids=V::list();for(unsigned n:p.lockParameters)ids.array.push_back(n==~0u?V(std::string_view{}):id(n));v.set("parameterIds",std::move(ids));V steps=V::list();for(const auto& s:p.steps){V st=V::map();st.set("values",numbers(s.values));st.set("notes",numbers(s.notes));st.set("noteCount",V(double(s.noteCount)));st.set("lanes",numbers(s.lanes));st.set("locks",numbers(s.locks));st.set("locked",numbers(s.locked));steps.array.push_back(std::move(st));}v.set("steps",std::move(steps));return v;}
  static bool readPattern(const V& v,seq::Pattern& p){if(!readNumbers(v.get("settings"),p.values))return false;const auto* ids=v.get("parameterIds"),*steps=v.get("steps");if(!ids||ids->type!=V::Array||ids->array.size()!=seq::lockCount||!steps||steps->type!=V::Array||steps->array.size()!=seq::stepCount)return false;for(unsigned i=0;i<seq::lockCount;i++){unsigned id=0;if(!destination(&ids->array[i],id))return false;p.lockParameters[i]=id==parameters.size()?~0u:id;}for(unsigned i=0;i<seq::stepCount;i++){auto& s=p.steps[i];const auto& st=steps->array[i];if(!readNumbers(st.get("values"),s.values)||!readNumbers(st.get("notes"),s.notes)||!integer(st.get("noteCount"),s.noteCount)||!readNumbers(st.get("lanes"),s.lanes)||!readNumbers(st.get("locks"),s.locks)||!readNumbers(st.get("locked"),s.locked))return false;}return true;}
  static bool migrate0(V& root){const auto* old=root.get("values");if(!old||old->type!=V::Object)return false;V params=V::map();for(const auto& item:old->object){const auto i=find(item.first);if(i>=parameters.size()||item.second.type!=V::Number)return false;V v=V::map();v.set("value",item.second);v.set("unit",V(parameterUnits[i]));params.set(item.first,std::move(v));}root.set("parameters",std::move(params));root.set("schemaVersion",V(1.));root.set("parameterSchemaVersion",V(1.));return true;}
};
// A preset replaces sound only. Clock, running pattern and global mappings
// remain owned by the project; its demo is loaded only on explicit request.
inline void mergePreset(Session& live,const Document& preset,bool withPattern){
  mergeSound(live,preset.session,withPattern&&preset.demo);
}
}

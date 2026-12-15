// SPDX-License-Identifier: GPL-3.0-only
#include "text_ops.h"
#include "cli_color.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <locale>
#include <cmath>
#include <limits>
#include <set>
#include <map>
#include <cstdint>
#include <cstdlib>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
namespace {
using S=std::string;using Row=std::vector<S>;namespace fs=std::filesystem;
constexpr size_t CAP=1048576, FIELD_CAP=4096;
[[noreturn]] void fail(const S&s){throw std::runtime_error(s);}
size_t col(const S&s,bool zero=false){if(s.empty()||s.size()>5||s.find_first_not_of("0123456789")!=S::npos)fail("Invalid column: "+s);auto n=std::stoul(s);if(n>FIELD_CAP||(!zero&&!n))fail("Column outside range");return n;}
std::vector<size_t> columns(const S&s){std::vector<size_t> v;size_t p=0;while(true){auto e=s.find(',',p);v.push_back(col(s.substr(p,e==S::npos?e:e-p)));if(e==S::npos)break;p=e+1;}return v;}
struct Rule{size_t field;S pattern;bool glob=false,invert=false;};
struct Replace{size_t field;S old,value;};
struct Config{S input="-",output="-",kind="lines",format="text";bool header=false,fold=false;std::vector<size_t> select;std::set<size_t> ints;std::vector<Rule> filters;std::vector<Replace> changes;size_t lon=0,lat=0;};
void parse(Config&c,const std::vector<S>&a,bool plan=false);
void loadPlan(Config&c,const S&p){std::ifstream f(fs::u8path(p),std::ios::binary);if(!f)fail("Cannot open plan");S raw;char ch;while(f.get(ch)){if(raw.size()>=65536)fail("Plan too large");raw+=ch;}if(f.bad())fail("Cannot read plan");if(raw.compare(0,3,"\xef\xbb\xbf")==0)raw.erase(0,3);tltext::scalars(raw);std::istringstream in(raw);S line;while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty()||line[0]=='#')continue;std::vector<S> args;size_t pos=0;while(true){size_t e=line.find('\t',pos);args.push_back(line.substr(pos,e==S::npos?e:e-pos));if(e==S::npos)break;pos=e+1;}parse(c,args,true);}}
void parse(Config&c,const std::vector<S>&a,bool plan){
 for(size_t i=0;i<a.size();i++){auto k=tlcvn::option(a[i]);auto next=[&](){if(++i==a.size())fail("Missing argument for "+k);return a[i];};
 if(k=="--input"){if(plan)fail("Input path not allowed in plan");c.input=next();}
 else if(k=="--output"){if(plan)fail("Output path not allowed in plan");c.output=next();}
 else if(k=="--plan"){if(plan)fail("Nested plan not allowed");loadPlan(c,next());}
 else if(k=="--from")c.kind=tlcvn::canonical(next(),tlcvn::cli);else if(k=="--format")c.format=tlcvn::canonical(next(),tlcvn::cli);else if(k=="--header")c.header=true;else if(k=="--ignore-case")c.fold=true;
 else if(k=="--select")c.select=columns(next());
 else if(k=="--int"){for(auto n:columns(next()))c.ints.insert(n);}
 else if(k=="--where"||k=="--exclude"||k=="--glob"){auto n=col(next(),true);auto s=next();tltext::scalars(s);c.filters.push_back({n,s,k=="--glob",k=="--exclude"});}
 else if(k=="--replace"){auto n=col(next());auto old=next(),v=next();if(old.empty())fail("Empty replacement");tltext::scalars(old);tltext::scalars(v);c.changes.push_back({n,old,v});}
 else if(k=="--geo"){c.lon=col(next());c.lat=col(next());}
 else fail("Unknown stream option: "+k);
 }
}
struct Reader{
 std::istream&in;S kind;uint64_t nr=0;S prefix;size_t offset=0;
 int get(){return offset<prefix.size()?(unsigned char)prefix[offset++]:in.get();}
 int peek(){return offset<prefix.size()?(unsigned char)prefix[offset]:in.peek();}
 bool next(Row&r,S&raw){r.clear();raw.clear();S f;bool any=false,quoted=false,after=false,first=true;
 auto field=[&](){if(r.size()>=FIELD_CAP)fail("Too many fields");r.push_back(f);f.clear();after=false;first=true;};
 while(true){int ch=get();if(ch==EOF){if(in.bad())fail("Read error");if(quoted)fail("Unclosed CSV quote");if(!any)return false;break;}any=true;char c=(char)ch;
 if(!quoted&&(c=='\n'||c=='\r')){if(c=='\r'&&peek()=='\n')get();break;}
 if(raw.size()>=CAP)fail("Record exceeds 1 MiB");raw+=c;
 if(kind=="lines"){f+=c;continue;}
 if(kind=="tsv"){if(c=='\t')field();else f+=c;continue;}
 if(quoted){if(c=='"'){if(peek()=='"'){get();if(raw.size()>=CAP)fail("Record exceeds limit");raw+='"';f+='"';}else{quoted=false;after=true;}}else f+=c;}
 else if(c==',')field();else if(after)fail("Invalid character after CSV quote");else if(c=='"'){if(!first)fail("Unexpected CSV quote");quoted=true;first=false;}else{f+=c;first=false;}
 }
 field();++nr;tltext::scalars(raw);return true;}
};
S json(const S&s){S o="\"";const char*h="0123456789abcdef";for(uint32_t c:tltext::scalars(s)){switch(c){case '"':o+="\\\"";break;case '\\':o+="\\\\";break;case '\n':o+="\\n";break;case '\r':o+="\\r";break;case '\t':o+="\\t";break;default:if(c<32||(c>=127&&c<=159)||c==0x2028||c==0x2029||c==0xfeff){o+="\\u";o+=h[(c>>12)&15];o+=h[(c>>8)&15];o+=h[(c>>4)&15];o+=h[c&15];}else tltext::append(o,c);}}return o+'"';}
S escaped(const S&s){S o;for(char c:s){if(c=='\\')o+="\\\\";else if(c=='\t')o+="\\t";else if(c=='\r')o+="\\r";else if(c=='\n')o+="\\n";else o+=c;}return o;}
S md(const S&s){S o;for(unsigned char c:s){switch(c){case '&':o+="&amp;";break;case '<':o+="&lt;";break;case '>':o+="&gt;";break;case '|':o+="&#124;";break;case '\\':o+="&#92;";break;case '*':o+="&#42;";break;case '_':o+="&#95;";break;case '\x60':o+="&#96;";break;case '[':o+="&#91;";break;case ']':o+="&#93;";break;case '\n':o+="<br>";break;case '\r':o+="&#13;";break;case '\t':o+="&#9;";break;default:if(c<32)o+="&#"+std::to_string(c)+";";else o+=(char)c;}}return o;}
int64_t integer(const S&s){if(s.empty()||s.size()>20)fail("Invalid integer field");size_t pos=s[0]=='-'?1:0;if(pos==s.size()||s.find_first_not_of("0123456789",pos)!=S::npos)fail("Invalid integer field");size_t end=0;int64_t v;try{v=std::stoll(s,&end,10);}catch(...){fail("Integer field overflow");}if(end!=s.size())fail("Invalid integer field");return v;}
S coordinate(const S&s,double max){if(s.empty()||s.size()>80||s.find_first_not_of("0123456789-+.eE")!=S::npos)fail("Invalid coordinate");std::istringstream in(s);in.imbue(std::locale::classic());double v;in>>std::noskipws>>v;if(!in||in.peek()!=EOF||!std::isfinite(v)||v< -max||v>max)fail("Coordinate outside WGS84 range");std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17)<<v;return o.str();}
void head(std::ostream&o,unsigned major,uint64_t n){auto put=[&](uint64_t v){o.put((char)(v&255));};if(n<24){put((major<<5)|n);return;}unsigned bytes=n<=255?1:n<=65535?2:n<=0xffffffffULL?4:8;put((major<<5)|(bytes==1?24:bytes==2?25:bytes==4?26:27));for(unsigned i=bytes;i>0;i--)put(n>>(8*(i-1)));}
void ctext(std::ostream&o,const S&s){head(o,3,s.size());o.write(s.data(),(std::streamsize)s.size());}
void cint(std::ostream&o,int64_t n){if(n>=0)head(o,0,(uint64_t)n);else head(o,1,(uint64_t)(-(n+1)));}
struct Writer{
 std::ostream&o;Config&c;Row names;std::vector<size_t> picks;bool first=true;
 void setup(const Row&schema){names=schema;picks=c.select;if(picks.empty())for(size_t i=1;i<=names.size();i++)picks.push_back(i);std::set<size_t> seen;for(auto n:picks){if(n>names.size()||!seen.insert(n).second)fail("Invalid or duplicate selected column");}for(auto n:c.ints)if(n>names.size())fail("Integer column outside schema");for(auto&f:c.filters){if(f.field>names.size())fail("Filter column outside schema");if(f.glob&&tltext::scalars(f.pattern).size()>256)fail("Glob pattern exceeds limit");}for(auto&x:c.changes)if(x.field>names.size())fail("Replace column outside schema");if(c.lon>names.size()||c.lat>names.size())fail("Geo column outside schema");
 if(c.format=="json")o<<"[";else if(c.format=="geojson")o<<"{\"type\":\"FeatureCollection\",\"features\":[";else if(c.format=="cbor")o.put((char)0x9f);else if(c.format=="markdown"&&!picks.empty()){o<<"|";for(auto n:picks)o<<" "<<md(names[n-1])<<" |";o<<"\n|";for(auto n:picks){(void)n;o<<" --- |";}o<<"\n";}}
 void item(const Row&r){auto value=[&](size_t n){return c.ints.count(n)?std::to_string(integer(r[n-1])):json(r[n-1]);};
 if(c.format=="text"){for(size_t i=0;i<picks.size();i++){if(i)o<<'\t';o<<escaped(r[picks[i]-1]);}o<<'\n';}
 else if(c.format=="markdown"){o<<"|";for(auto n:picks)o<<" "<<md(r[n-1])<<" |";o<<"\n";}
 else if(c.format=="cbor"){head(o,5,picks.size());for(auto n:picks){ctext(o,names[n-1]);if(c.ints.count(n))cint(o,integer(r[n-1]));else ctext(o,r[n-1]);}}
 else {if(c.format=="yaml")o<<"- ";else if(!first)o<<",\n";
 if(c.format=="geojson"){auto x=coordinate(r[c.lon-1],180),y=coordinate(r[c.lat-1],90);o<<"{\"type\":\"Feature\",\"geometry\":{\"type\":\"Point\",\"coordinates\":["<<x<<","<<y<<"]},\"properties\":";}
 o<<"{";for(size_t i=0;i<picks.size();i++){auto n=picks[i];if(i)o<<",";o<<json(names[n-1])<<":"<<value(n);}o<<"}";if(c.format=="geojson")o<<"}";if(c.format=="yaml")o<<"\n";}
 first=false;if(!o)fail("Output write failed");}
 void finish(){if(c.format=="json")o<<"]\n";else if(c.format=="geojson")o<<"]}\n";else if(c.format=="cbor")o.put((char)0xff);else if(c.format=="yaml"&&first)o<<"[]\n";o.flush();if(!o)fail("Output write failed");}
};
void process(Config&c,std::istream&in,std::ostream&out){
 Reader reader{in,c.kind};Writer writer{out,c};Row row,schema;S raw;
 // BOM handled before CSV parser (including a quoted first field).
 if(in.peek()==0xef){char b[3];in.read(b,3);auto count=in.gcount();if(in.bad())fail("Read error");if(count!=3||S(b,3)!="\xef\xbb\xbf")reader.prefix.assign(b,(size_t)count);}
 bool have=reader.next(row,raw);if(have){if(c.header){schema=row;std::set<S> names;for(auto&s:schema)if(s.empty()||!names.insert(s).second)fail("Empty or duplicate header");have=reader.next(row,raw);}else for(size_t i=0;i<row.size();i++)schema.push_back("col"+std::to_string(i+1));}
 else {if(c.header)fail("Missing header");size_t n=c.kind=="lines"?1:0;for(auto i:c.select)n=std::max(n,i);for(auto i:c.ints)n=std::max(n,i);for(auto&f:c.filters)n=std::max(n,f.field);for(auto&x:c.changes)n=std::max(n,x.field);n=std::max(n,std::max(c.lon,c.lat));for(size_t i=1;i<=n;i++)schema.push_back("col"+std::to_string(i));}
 writer.setup(schema);
 while(have){try{if(row.size()!=schema.size())fail("Inconsistent record width");bool keep=true;for(auto&f:c.filters){if(f.field>row.size())fail("Filter column outside schema");S s=f.field?row[f.field-1]:raw,p=f.pattern;if(c.fold){s=tltext::lower(s);p=tltext::lower(p);}bool m=f.glob?tltext::glob(s,p):s.find(p)!=S::npos;if(m==f.invert){keep=false;break;}}
 if(keep){size_t total=0;for(auto&v:row)total+=v.size();for(auto&x:c.changes){auto&v=row[x.field-1];total-=v.size();v=tltext::replace(v,x.old,x.value,CAP-total);total+=v.size();}writer.item(row);}}
 catch(const std::exception&e){fail("Record "+std::to_string(reader.nr)+": "+e.what());}have=reader.next(row,raw);}
 writer.finish();
}
}
int stream_cli(const std::vector<std::string>&args){
 Config c;try{
 #ifdef _WIN32
 _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
 #endif
 parse(c,args);if(c.kind!="lines"&&c.kind!="csv"&&c.kind!="tsv")fail("Input format: lines/csv/tsv");if(c.format!="text"&&c.format!="json"&&c.format!="geojson"&&c.format!="markdown"&&c.format!="yaml"&&c.format!="cbor")fail("Unknown output format");if(c.format=="geojson"&&(!c.lon||!c.lat||c.lon==c.lat))fail("GeoJSON needs --geo longitude-column latitude-column");
 std::ifstream file;std::istream*in=&std::cin;if(c.input!="-"){file.open(fs::u8path(c.input),std::ios::binary);if(!file)fail("Cannot open input");in=&file;}
 if(c.output=="-"){process(c,*in,std::cout);}
 else {auto p=fs::u8path(c.output);if(fs::exists(p)||fs::is_symlink(p))fail("Output exists; refusing overwrite");std::ofstream out(p,std::ios::binary);if(!out)fail("Cannot create output");try{process(c,*in,out);out.close();if(!out)fail("Output close failed");}catch(...){out.close();std::error_code ec;fs::remove(p,ec);throw;}}
 return 0;
 }catch(const std::exception&e){tlcolor::error(e.what());return 1;}
}

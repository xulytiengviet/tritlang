// SPDX-License-Identifier: GPL-3.0-only
#include "trit_native.h"
#include "text_ops.h"
#include "cvnss_aliases.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <memory>
#include <chrono>
#include <array>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>
namespace trit {
using I=int64_t;using Str=std::string;using Vec=std::vector<I>;namespace fs=std::filesystem;
constexpr I MAX=std::numeric_limits<I>::max();
constexpr size_t LIMIT=1048576, FILE_LIMIT=32*LIMIT;
[[noreturn]] void fail(const Str&m){throw std::runtime_error(m);}
I checked(I n){if(n==-MAX-1)fail("Integer overflow");return n;}
I add(I a,I b){if((b>0&&a>MAX-b)||(b<0&&a< -MAX-b))fail("Integer overflow");return a+b;}
I mul(I a,I b){I x=a<0?-a:a,y=b<0?-b:b;if(y&&x>MAX/y)fail("Integer overflow");return a*b;}
I mod(I a,I m){I z=a%m;return z<0?z+m:z;}
I parse_int(const Str&s){size_t p=0;I n;try{n=std::stoll(s,&p,10);}catch(...){fail("Invalid integer");}if(p!=s.size())fail("Invalid integer");return checked(n);}
std::vector<uint32_t> codepoints(const Str&s){
    std::vector<uint32_t> v;
    for(size_t i=0;i<s.size();){uint32_t c=(unsigned char)s[i++],n=0,min=0;
        if(c<128){}else if(c>=0xc2&&c<=0xdf){c&=31;n=1;min=128;}else if(c>=0xe0&&c<=0xef){c&=15;n=2;min=2048;}else if(c>=0xf0&&c<=0xf4){c&=7;n=3;min=65536;}else fail("Invalid UTF-8");
        if(i+n>s.size())fail("Truncated UTF-8");
        for(uint32_t j=0;j<n;j++){uint32_t b=(unsigned char)s[i++];if((b&192)!=128)fail("Invalid UTF-8 continuation");c=(c<<6)|(b&63);}
        if(c<min||c>0x10ffff||(c>=0xd800&&c<=0xdfff))fail("Invalid Unicode scalar");
        v.push_back(c);
    }return v;
}
void utf8_append(Str&s,uint32_t c){if(c<128)s+=(char)c;else if(c<2048){s+=(char)(0xc0|(c>>6));s+=(char)(0x80|(c&63));}else if(c<65536){s+=(char)(0xe0|(c>>12));s+=(char)(0x80|((c>>6)&63));s+=(char)(0x80|(c&63));}else{s+=(char)(0xf0|(c>>18));s+=(char)(0x80|((c>>12)&63));s+=(char)(0x80|((c>>6)&63));s+=(char)(0x80|(c&63));}}
Str lower(const Str&s){
    static const auto up=codepoints(u8"ÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬĐÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴ");
    static const auto lo=codepoints(u8"àáảãạăằắẳẵặâầấẩẫậđèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵ");
    Str r;for(auto c:codepoints(s)){if(c>='A'&&c<='Z')c+=32;else{auto i=std::find(up.begin(),up.end(),c);if(i!=up.end())c=lo[(size_t)(i-up.begin())];}utf8_append(r,c);}return r;
}
bool space(uint32_t c){return c==9||c==10||c==11||c==12||c==13||c==32||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000;}
std::vector<Str> words(const Str&s){std::vector<Str> v;Str w;for(auto c:codepoints(s)){if(space(c)){if(!w.empty()){v.push_back(w);w.clear();}}else utf8_append(w,c);}if(!w.empty())v.push_back(w);return v;}
struct Record{Str raw;std::vector<Str> fields;};
using Counts=std::map<Str,I>;
using Counter=std::shared_ptr<Counts>;
using V=std::variant<I,Str,Vec,Record,Counter>;
I num(const V&v){if(auto p=std::get_if<I>(&v))return *p;fail("Expected integer");}
const Str& str(const V&v){if(auto p=std::get_if<Str>(&v))return *p;fail("Expected text");}
const Vec& vec(const V&v){if(auto p=std::get_if<Vec>(&v))return *p;fail("Expected integer vector");}
const Record& rec(const V&v){if(auto p=std::get_if<Record>(&v))return *p;fail("Expected record");}
Counter counter(const V&v){if(auto p=std::get_if<Counter>(&v))return *p;fail("Expected counter");}
Str fmt(const V&v){if(auto p=std::get_if<Counter>(&v))return "<counter "+std::to_string((*p)->size())+">";if(auto p=std::get_if<I>(&v))return std::to_string(*p);if(auto p=std::get_if<Str>(&v))return *p;if(auto p=std::get_if<Record>(&v))return p->raw;Str s="[";for(auto i:vec(v)){if(s.size()>1)s+=", ";s+=std::to_string(i);}return s+"]";}
Str digits(I n){if(!n)return "0";Str s;while(n){I r=n%3;n/=3;if(r==2){r=-1;++n;}else if(r==-2){r=1;--n;}s+=(r==1?'+':r==-1?'-':'0');}std::reverse(s.begin(),s.end());return s;}
I bt(const Str&s){if(s.empty()||s.size()>41)fail("Invalid trit literal");I n=0;for(char c:s){if(c!='-'&&c!='0'&&c!='+')fail("Invalid trit");I d=c=='+'?1:c=='-'?-1:0;
    // avoid transient overflow for boundary values, using quotient and remainder
    if(n>MAX/3||n< -MAX/3)fail("Integer overflow");
    n=add(n*3,d);
}return n;}
Str morse(const Str&s){static const Str alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";static const std::vector<Str> codes=words(".- -... -.-. -.. . ..-. --. .... .. .--- -.- .-.. -- -. --- .--. --.- .-. ... - ..- ...- .-- -..- -.-- --.. ----- .---- ..--- ...-- ....- ..... -.... --... ---.. ----.");Str result,token;bool gap=false;
    auto flush=[&](){if(token.empty())return;auto i=std::find(codes.begin(),codes.end(),token);if(i==codes.end())fail("Invalid Morse");if(gap&&!result.empty())result+=' ';result+=alphabet[(size_t)(i-codes.begin())];token.clear();gap=false;};
    size_t spaces=0;for(char c:s){if(c==' '||c=='\t'){flush();if(++spaces>=2)gap=true;}else if(c=='/'){flush();gap=true;spaces=0;}else{spaces=0;token+=c;}}flush();return result;}
struct Tok{Str k,s;size_t line;};
std::vector<Tok> lex(const Str&s){
    if(s.size()>LIMIT)fail("Source too large");codepoints(s);std::vector<Tok> t;size_t p=0,line=1;
    auto ident=[](unsigned char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_';};
    auto digit=[](unsigned char c){return c>='0'&&c<='9';};
    while(p<s.size()){unsigned char c=s[p];if(std::isspace(c)){if(c=='\n')line++;p++;continue;}if(c=='/'&&p+1<s.size()&&s[p+1]=='/'){while(p<s.size()&&s[p]!='\n')p++;continue;}
        size_t a=p++;Str k,v;
        if(ident(c)){while(p<s.size()&&(ident(s[p])||digit(s[p])))p++;k="id";v=tlcvn::canonical(s.substr(a,p-a),tlcvn::dsl);}
        else if(digit(c)){while(p<s.size()&&digit(s[p]))p++;k="num";v=s.substr(a,p-a);}
        else if(c=='"'){k="str";bool closed=false;while(p<s.size()){char q=s[p++];if(q=='"'){closed=true;break;}if(q=='\n'||q=='\r')fail("Newline in string");if(q=='\\'){if(p==s.size())fail("Invalid escape");q=s[p++];switch(q){case 'n':q='\n';break;case 'r':q='\r';break;case 't':q='\t';break;case '\\':case '"':break;default:fail("Invalid escape");}}v+=q;}if(!closed)fail("Unterminated string");}
        else {v=Str(1,(char)c);if(p<s.size()&&((Str("=!<>").find((char)c)!=Str::npos&&s[p]=='=')||(c=='&'&&s[p]=='&')||(c=='|'&&s[p]=='|')))v+=s[p++];if(Str("+-*/%<>=!;(),{}@").find((char)c)==Str::npos&&v!="&&"&&v!="||")fail("Invalid character at line "+std::to_string(line));k=v;}
        t.push_back({k,v,line});if(t.size()>32768)fail("Token limit");
    }t.push_back({"eof","",line});return t;
}
struct E{Str k,s;std::vector<E> a;};
struct S{Str k,name;std::vector<Str> params;std::vector<E> a;std::vector<S> body,other;size_t line=0;};
struct Parser{
    std::vector<Tok> t;size_t p=0;unsigned depth=0;
    Tok peek(){return t.at(p);}bool is(const Str&s){return peek().k==s||(peek().k=="id"&&peek().s==s);}
    bool eat(const Str&s){if(!is(s))return false;p++;return true;}
    Tok take(const Str&s){auto a=peek();if(!eat(s))fail("Line "+std::to_string(a.line)+": expected "+s+", got "+a.s);return a;}
    struct Guard{unsigned& d;explicit Guard(unsigned&x):d(x){if(++d>96)fail("Parse nesting limit");}~Guard(){--d;}};
    int prec(const Str&s){if(s=="||")return 1;if(s=="&&")return 2;if(s=="=="||s=="!=")return 3;if(s=="<"||s==">"||s=="<="||s==">=")return 4;if(s=="+"||s=="-")return 5;if(s=="*"||s=="/"||s=="%")return 6;return 0;}
    E atom(){Guard g(depth);auto a=peek();if(eat("-")||eat("+")||eat("!"))return {"un",a.s,{atom()}};if(eat("@")){bool base27=eat("@");auto d=take("str");return {"call",base27?"pack":"bt",{{"str",d.s,{}}}};}if(eat("(")){auto x=expr();take(")");return x;}if(a.k=="num"||a.k=="str"){p++;return{a.k,a.s,{}};}if(a.k=="id"){p++;if(eat("(")){E x{"call",a.s,{}};if(!is(")"))do{x.a.push_back(expr());}while(eat(","));take(")");return x;}return{"var",a.s,{}};}fail("Line "+std::to_string(a.line)+": expected expression");}
    E expr(int min=1){Guard g(depth);auto a=atom();unsigned chain=0;while(prec(peek().k)>=min){if(++chain>128)fail("Expression chain limit");auto op=t[p++].k;auto b=expr(prec(op)+1);a=E{"bin",op,{std::move(a),std::move(b)}};}return a;}
    std::vector<S> block(){Guard g(depth);take("{");std::vector<S> b;while(!eat("}")){if(is("eof"))fail("Unterminated block");b.push_back(stmt(false));}return b;}
    S stmt(bool top){Guard g(depth);S s;s.line=peek().line;
        if(eat("fn")){if(!top)fail("Function must be top-level");s.k="fn";s.name=take("id").s;take("(");if(!is(")"))do{auto n=take("id").s;if(std::find(s.params.begin(),s.params.end(),n)!=s.params.end())fail("Duplicate parameter");s.params.push_back(n);}while(eat(","));take(")");s.body=block();}
        else if(eat("let")){s.k="let";s.name=take("id").s;take("=");s.a.push_back(expr());take(";");}
        else if(eat("if")){s.k="if";take("(");s.a.push_back(expr());take(")");s.body=block();if(eat("else"))s.other=block();}
        else if(eat("while")){s.k="while";take("(");s.a.push_back(expr());take(")");s.body=block();}
        else if(eat("for")){s.k="for";s.name=take("id").s;take("in");take("range");take("(");s.a.push_back(expr());take(",");s.a.push_back(expr());take(")");s.body=block();}
        else if(eat("scan")){s.k="scan";s.name=take("id").s;take("in");auto mode=take("id").s;if(mode!="lines"&&mode!="csv")fail("Expected lines or csv");s.params={mode};take("(");s.a.push_back(expr());take(")");s.body=block();}
        else if(eat("return")){s.k="return";s.a.push_back(expr());take(";");}
        else if(eat("print")){s.k="print";s.a.push_back(expr());take(";");}
        else if(eat("<")){s.k="legacy";s.a.push_back(expr(5));take(">");take(";");}
        else if(peek().k=="id"&&t.at(p+1).k=="="){s.k="set";s.name=take("id").s;take("=");s.a.push_back(expr());take(";");}
        else{s.k="eval";s.a.push_back(expr());take(";");}return s;
    }
    std::vector<S> parse(){std::vector<S> s;while(!is("eof"))s.push_back(stmt(true));return s;}
};
#include "compiler_vm.h"
#include "scalar_ir.h"
struct Ret{V v;};
struct Runtime{
    fs::path root;bool allow=false;size_t steps=0,readbytes=0,written=0,callDepth=0,counterEntries=0,counterKeyBytes=0;Str output;
    std::vector<std::map<Str,V>> scopes{1};std::map<Str,const S*> functions;
    explicit Runtime(const char*r){if(r&&*r){root=fs::canonical(fs::u8path(r));if(!fs::is_directory(root))fail("Root is not directory");allow=true;}}
    void tick(){if(++steps>1000000)fail("Execution budget exceeded");}
    fs::path path(const Str&s){if(!allow)fail("File access disabled; use --root");if(s.empty()||s.find('\0')!=Str::npos)fail("Invalid path");auto p=fs::u8path(s);if(p.is_absolute()||p.has_root_name())fail("Relative path required");for(auto& c:p)if(c=="..")fail("Parent traversal forbidden");
        auto resolved=fs::weakly_canonical(root/p);auto a=root.begin(),b=resolved.begin();for(;a!=root.end();++a,++b)if(b==resolved.end()||*a!=*b)fail("Path outside root");if(resolved==root)fail("Expected file");return resolved;}
    int get(std::istream&in){int c=in.get();if(c!=EOF&&++readbytes>FILE_LIMIT)fail("File read budget");return c;}
    bool nextLine(std::istream&in,Record&r){r={};int c;bool any=false;while((c=get(in))!=EOF){any=true;if(c=='\n')break;r.raw+=(char)c;if(r.raw.size()>LIMIT)fail("Record too large");}if(in.bad())fail("Read failed");if(!any)return false;if(!r.raw.empty()&&r.raw.back()=='\r')r.raw.pop_back();r.fields=words(r.raw);return true;}
    bool nextCsv(std::istream&in,Record&r){
        r={};Str f;bool any=false,quoted=false,after=false,atStart=true;int c;
        auto push=[&](){codepoints(f);r.fields.push_back(f);f.clear();atStart=true;after=false;};
        while((c=get(in))!=EOF){any=true;if(!quoted&&(c=='\n'||c=='\r')){if(c=='\r'&&in.peek()=='\n')get(in);push();return true;}
            r.raw+=(char)c;if(r.raw.size()>LIMIT)fail("Record too large");
            if(quoted){if(c=='"'){if(in.peek()=='"'){get(in);r.raw+='"';f+='"';}else{quoted=false;after=true;}}else f+=(char)c;}
            else if(c==','){push();}
            else if(after)fail("Unexpected character after CSV quote");
            else if(c=='"'){if(!atStart)fail("Unexpected CSV quote");quoted=true;atStart=false;}
            else{f+=(char)c;atStart=false;}
        }
        if(in.bad())fail("Read failed");if(quoted)fail("Unterminated CSV quote");if(!any)return false;push();return true;
    }
    V lookup(const Str&s){auto i=scopes.back().find(s);if(i!=scopes.back().end())return i->second;auto j=scopes.front().find(s);if(j!=scopes.front().end())return j->second;fail("Unknown variable: "+s);}
    void bind(const Str&s,V v,bool existing){auto& m=scopes.back();if(existing&&!m.count(s))fail("Assignment to undeclared local: "+s);m[s]=std::move(v);}
    void print(const V&v){auto s=fmt(v);if(s.size()+1>LIMIT-output.size())fail("Output limit");output+=s+'\n';}
    V eval(const E&e){tick();if(e.k=="num")return parse_int(e.s);if(e.k=="str")return e.s;if(e.k=="var")return lookup(e.s);if(e.k=="un"){auto x=num(eval(e.a[0]));return e.s=="-"?-x:e.s=="+"?x:I(!x);}
        if(e.k=="bin"){auto a=eval(e.a[0]);if(e.s=="&&")return I(num(a)&&num(eval(e.a[1])));if(e.s=="||")return I(num(a)||num(eval(e.a[1])));auto b=eval(e.a[1]);
            if(e.s=="=="||e.s=="!="){bool same=false;if(a.index()==b.index()){if(a.index()==0)same=num(a)==num(b);else if(a.index()==1)same=str(a)==str(b);else if(a.index()==2)same=vec(a)==vec(b);}return I(e.s=="=="?same:!same);}
            if(e.s=="+"&&a.index()==1&&b.index()==1){if(str(a).size()+str(b).size()>LIMIT)fail("String limit");return str(a)+str(b);}
            I x=num(a),y=num(b);if(e.s=="+")return add(x,y);if(e.s=="-")return add(x,-y);if(e.s=="*")return mul(x,y);if(e.s=="/"||e.s=="%"){if(!y)fail("Division by zero");return e.s=="/"?x/y:x%y;}if(e.s=="<")return I(x<y);if(e.s==">")return I(x>y);if(e.s=="<=")return I(x<=y);if(e.s==">=")return I(x>=y);fail("Unknown operator");}
        std::vector<V> a;for(auto& q:e.a)a.push_back(eval(q));return invoke(e.s,a);
    }
    V invoke(const Str&n,const std::vector<V>&a){
        auto argc=[&](size_t k){if(a.size()!=k)fail("Wrong argument count: "+n);};
        auto N=[&](size_t i){return num(a.at(i));};auto T=[&](size_t i)->const Str&{return str(a.at(i));};
        if(n=="text"||n=="str"){argc(1);return fmt(a[0]);}if(n=="num"){argc(1);return parse_int(T(0));}
        if(n=="lower"){argc(1);return lower(T(0));}if(n=="length"){argc(1);return I(codepoints(T(0)).size());}
        if(n=="wordcount"){argc(1);return I(words(T(0)).size());}
        if(n=="contains"){argc(2);return I(T(0).find(T(1))!=Str::npos);}
        if(n=="replace"){argc(3);return tltext::replace(T(0),T(1),T(2));}
        if(n=="glob"){argc(2);return I(tltext::glob(T(0),T(1)));}
        if(n=="starts"){argc(2);return I(T(0).compare(0,T(1).size(),T(1))==0);}
        if(n=="counter"){argc(0);return std::make_shared<Counts>();}
        if(n=="inc"){if(a.size()!=2&&a.size()!=3)fail("inc(counter,key[,delta])");auto m=counter(a[0]);auto&k=T(1);auto i=m->find(k);I delta=a.size()==3?N(2):1;if(i==m->end()){if(counterEntries>=65536||k.size()>8*LIMIT-counterKeyBytes)fail("Counter budget");++counterEntries;counterKeyBytes+=k.size();i=m->emplace(k,0).first;}i->second=add(i->second,delta);return i->second;}
        if(n=="get"){argc(2);auto m=counter(a[0]);auto i=m->find(T(1));return i==m->end()?I(0):i->second;}
        if(n=="size"){argc(1);return I(counter(a[0])->size());}
        if(n=="report"){argc(1);Str s;for(auto&kv:*counter(a[0])){tick();Str key;for(char c:kv.first){if(c=='\\')key+="\\\\";else if(c=='\t')key+="\\t";else if(c=='\n')key+="\\n";else if(c=='\r')key+="\\r";else key+=c;}auto line=key+"\t"+std::to_string(kv.second)+"\n";if(line.size()>LIMIT-s.size())fail("Report limit");s+=line;}return s;}
        if(n=="raw"){argc(1);return rec(a[0]).raw;}if(n=="nf"){argc(1);return I(rec(a[0]).fields.size());}
        if(n=="field"){argc(2);auto&r=rec(a[0]);I i=N(1);if(i==0)return r.raw;if(i<1||(uint64_t)i>r.fields.size())fail("Field out of range");return r.fields[(size_t)i-1];}
        if(n=="read"){argc(1);auto p=path(T(0));if(!fs::is_regular_file(p))fail("Not a regular file");std::ifstream in(p,std::ios::binary);if(!in)fail("Open failed");Str s;int c;while((c=get(in))!=EOF){s+=(char)c;if(s.size()>LIMIT)fail("read() limit");}if(in.bad())fail("Read failed");codepoints(s);return s;}
        if(n=="write"||n=="append"){argc(2);auto p=path(T(0));auto&s=T(1);if(s.size()>8*LIMIT-written)fail("File write budget");if(fs::exists(p)&&!fs::is_regular_file(p))fail("Not a regular file");std::ofstream out(p,std::ios::binary|(n=="append"?std::ios::app:std::ios::trunc));if(!out)fail("Open output failed");out.write(s.data(),(std::streamsize)s.size());out.close();if(!out)fail("Write failed");written+=s.size();return I(s.size());}
        if(n=="bt"){argc(1);return bt(T(0));}if(n=="digits"){argc(1);return digits(N(0));}if(n=="morse"){argc(1);return morse(T(0));}
        if(n=="trit"){argc(1);I x=N(0);if(x< -1||x>1)fail("Invalid trit");return x;}
        if(n=="pack"){argc(1);if(T(0).size()!=3)fail("Expected tryte");return bt(T(0))+13;}
        if(n=="unpack"){argc(1);I x=N(0);if(x<0||x>26)fail("Base27 index");auto s=digits(x-13);return Str(3-s.size(),'0')+s;}
        if(n=="ring27"||n=="ring108"){argc(1);return mod(N(0),n=="ring27"?27:108);}
        if(n=="phase"){argc(3);return mod(mod(N(0),108)+mod(N(1),108)+mod(N(2),108),108);}
        if(n=="crt"){argc(2);I x=N(0),y=N(1);if(x<0||x>3||y<0||y>26)fail("CRT domain");return mod(81*x+28*y,108);}
        if(n=="activate"){argc(1);I x=N(0);return I((x>0)-(x<0));}
        if(n=="vec"){if(a.size()>4096)fail("Vector limit");Vec v;for(auto&x:a)v.push_back(num(x));return v;}
        if(n=="at"){argc(2);auto&v=vec(a[0]);I i=N(1);if(i<0||(uint64_t)i>=v.size())fail("Vector index");return v[(size_t)i];}
        if(n=="rotate"){argc(2);auto v=vec(a[0]);if(!v.empty())std::rotate(v.begin(),v.begin()+mod(N(1),(I)v.size()),v.end());return v;}
        if(n=="dot"||n=="linear"){argc(n=="dot"?2:3);auto&w=vec(a[0]);auto&x=vec(a[1]);std::vector<int8_t> ww;std::vector<int32_t> xx;for(I i:w){if(i< -1||i>1)fail("Invalid AI weight");ww.push_back((int8_t)i);}for(I i:x){if(i<INT32_MIN||i>INT32_MAX)fail("AI activation outside int32");xx.push_back((int32_t)i);}
            if(n=="dot"){if(w.size()!=x.size())fail("Dot dimensions");I result=0;std::vector<uint8_t> packed((ww.size()+3)/4);if(tl_pack_i8(ww.data(),ww.size(),packed.data(),packed.size())||tl_dot_packed(packed.data(),packed.size(),xx.data(),xx.size(),&result))fail("Native packed dot failed");return result;}
            I rows=N(2);if(rows<1||rows>4096||x.empty()||w.size()!=(size_t)rows*x.size())fail("Linear dimensions");Vec result((size_t)rows);if(tl_dense_i8(ww.data(),xx.data(),(size_t)rows,x.size(),result.data()))fail("Native linear failed");return result;}
        auto f=functions.find(n);if(f==functions.end())fail("Unknown function: "+n);auto&s=*f->second;argc(s.params.size());if(callDepth>=32)fail("Call depth limit");++callDepth;scopes.emplace_back();for(size_t i=0;i<a.size();i++)bind(s.params[i],a[i],false);
        try{exec(s.body);}catch(const Ret&r){scopes.pop_back();--callDepth;return r.v;}catch(...){scopes.pop_back();--callDepth;throw;}scopes.pop_back();--callDepth;fail("Function missing return: "+n);
    }
    void exec(const std::vector<S>&s){for(auto&q:s){tick();try{
        if(q.k=="fn")continue;
        if(q.k=="let"||q.k=="set")bind(q.name,eval(q.a[0]),q.k=="set");
        else if(q.k=="print")print(eval(q.a[0]));
        else if(q.k=="legacy"){if(q.a[0].k=="str")print(morse(q.a[0].s));else print(eval(q.a[0]));}
        else if(q.k=="eval")eval(q.a[0]);
        else if(q.k=="return"){if(!callDepth)fail("return outside function");throw Ret{eval(q.a[0])};}
        else if(q.k=="if"){if(num(eval(q.a[0])))exec(q.body);else exec(q.other);}
        else if(q.k=="while"){while(num(eval(q.a[0]))){tick();exec(q.body);}}
        else if(q.k=="for"){I a=num(eval(q.a[0])),b=num(eval(q.a[1]));for(I i=a;i<b;i++){tick();bind(q.name,i,false);exec(q.body);}}
        else if(q.k=="scan"){auto p=path(str(eval(q.a[0])));if(!fs::is_regular_file(p))fail("Not a regular file");std::ifstream in(p,std::ios::binary);if(!in)fail("Open failed");Record row;I nr=0;while(q.params[0]=="csv"?nextCsv(in,row):nextLine(in,row)){tick();bind(q.name,row,false);bind("NR",++nr,false);bind("NF",I(row.fields.size()),false);exec(q.body);}}
        }catch(const Ret&){throw;}catch(const std::exception&e){fail("Line "+std::to_string(q.line)+": "+e.what());}}}
    Str run(const Str&source){Parser p{lex(source)};auto s=p.parse();for(auto&q:s)if(q.k=="fn"){if(functions.count(q.name))fail("Duplicate function");functions[q.name]=&q;}exec(s);return output;}
};
#include "bytecode_vm.h"
Str run(const Str&s,const char*root){auto p=Compiler{}.compile(s);verify_program(p);return VM(p,root).execute();}
}
extern "C" int tl_run_utf8(const char*source,const char*root,char*out,size_t capacity,size_t*needed){
    if(!source||!needed||(!out&&capacity))return 1;
    try{auto s=trit::run(source,root);*needed=s.size()+1;if(capacity<*needed)return 1;std::memcpy(out,s.c_str(),*needed);return 0;}
    catch(const std::exception&e){auto s=std::string(e.what());*needed=s.size()+1;if(out&&capacity){auto n=std::min(capacity-1,s.size());std::memcpy(out,s.data(),n);out[n]=0;}return 3;}catch(...){*needed=0;return 3;}
}

namespace {
int copy_text(const std::string&s,char*out,size_t cap,size_t*needed){*needed=s.size()+1;if(cap<*needed)return 1;std::memcpy(out,s.c_str(),*needed);return 0;}
int byte_error(const std::exception&e,char*out,size_t cap){if(out&&cap){auto s=std::string(e.what());auto n=std::min(cap-1,s.size());std::memcpy(out,s.data(),n);out[n]=0;}return 3;}
}
extern "C" uint32_t tl_bytecode_version(void){return 1;}
extern "C" int tl_compile_utf8(const char*source,uint8_t*out,size_t capacity,size_t*needed,char*error,size_t error_cap){
 if(!source||!needed||(!out&&capacity))return 1;*needed=0;
 try{auto b=trit::encode(trit::Compiler{}.compile(source));*needed=b.size();if(capacity<b.size())return 1;std::memcpy(out,b.data(),b.size());return 0;}catch(const std::exception&e){return byte_error(e,error,error_cap);}catch(...){return 3;}
}
extern "C" int tl_verify_bytecode(const uint8_t*data,size_t n,char*error,size_t error_cap){try{trit::decode(data,n);return 0;}catch(const std::exception&e){return byte_error(e,error,error_cap);}catch(...){return 3;}}
extern "C" int tl_disasm_bytecode(const uint8_t*data,size_t n,char*out,size_t capacity,size_t*needed){if(!needed||(!out&&capacity))return 1;*needed=0;try{return copy_text(trit::disassemble(trit::decode(data,n)),out,capacity,needed);}catch(const std::exception&e){return byte_error(e,out,capacity);}catch(...){return 3;}}
extern "C" int tl_run_bytecode(const uint8_t*data,size_t n,const char*root,char*out,size_t capacity,size_t*needed){if(!needed||(!out&&capacity))return 1;*needed=0;try{auto p=trit::decode(data,n);return copy_text(trit::VM(p,root).execute(),out,capacity,needed);}catch(const std::exception&e){return byte_error(e,out,capacity);}catch(...){return 3;}}
extern "C" int tl_run_reference_utf8(const char*source,const char*root,char*out,size_t capacity,size_t*needed){if(!source||!needed||(!out&&capacity))return 1;*needed=0;try{return copy_text(trit::Runtime(root).run(source),out,capacity,needed);}catch(const std::exception&e){return byte_error(e,out,capacity);}catch(...){return 3;}}

extern "C" int tl_codegen_bytecode(const uint8_t*data,size_t n,const char*target,uint8_t*out,size_t cap,size_t*needed,char*err,size_t errcap){
 if(!target||!needed||(!out&&cap))return 1;*needed=0;
 try{auto ir=trit::scalar_ir(trit::decode(data,n));trit::Bytes b;std::string t=target;if(t=="wasm")b=trit::emit_wasm(ir);else{auto s=t=="ir"?trit::ir_text(ir):t=="c"||t=="cpp"?trit::emit_c(ir):t=="asm"?trit::emit_asm(ir):throw std::runtime_error("Unknown target");b.assign(s.begin(),s.end());}*needed=b.size();if(cap<b.size())return 1;std::memcpy(out,b.data(),b.size());return 0;}catch(const std::exception&e){return byte_error(e,err,errcap);}catch(...){return 3;}
}
extern "C" int tl_profile_bytecode(const uint8_t*data,size_t n,uint32_t trace_limit,uint32_t break_line,char*out,size_t cap,size_t*needed){
 if(!needed||(!out&&cap)||trace_limit>4096)return 1;*needed=0;try{auto p=trit::decode(data,n);return copy_text(trit::VM(p,nullptr).profile(trace_limit,break_line),out,cap,needed);}catch(const std::exception&e){return byte_error(e,out,cap);}catch(...){return 3;}
}

struct tl_module{trit::Program program;};
extern "C" int tl_module_load(const uint8_t*data,size_t n,tl_module**out,char*error,size_t error_cap){
 if(!out)return 1;*out=nullptr;try{auto p=trit::decode(data,n);*out=new tl_module{std::move(p)};return 0;}catch(const std::exception&e){return byte_error(e,error,error_cap);}catch(...){return 3;}
}
extern "C" void tl_module_free(tl_module*m){delete m;}
extern "C" int tl_module_run(const tl_module*m,const char*root,char*out,size_t cap,size_t*needed){if(!m||!needed||(!out&&cap))return 1;*needed=0;try{return copy_text(trit::VM(m->program,root).execute(),out,cap,needed);}catch(const std::exception&e){return byte_error(e,out,cap);}catch(...){return 3;}}

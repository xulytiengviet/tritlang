// SPDX-License-Identifier: GPL-3.0-only
// Included inside namespace trit, after the AST declarations.
enum class Op:uint8_t { Int=1, Text, Load, Let, Set, Pop, Print, Unary, Binary, Bool, Jump, Jz, Jnz, Call, Ret, Halt, ForInit, ForNext, ScanInit, ScanNext };
struct Ins { Op op; uint32_t a=0,b=0,line=0; };
struct Loop { uint32_t name=0; uint8_t kind=0; }; // 0 range, 1 lines, 2 csv
struct Fn { uint32_t name=0; std::vector<uint32_t> params; std::vector<Loop> loops; std::vector<Ins> code; };
struct Program { std::vector<Str> pool; std::vector<Fn> fn; };
constexpr size_t BC_LIMIT=8*LIMIT, CODE_LIMIT=65536, STACK_LIMIT=4096;
const char* opname(Op o){switch(o){
#define TL_OP(x) case Op::x:return #x;
TL_OP(Int) TL_OP(Text) TL_OP(Load) TL_OP(Let) TL_OP(Set) TL_OP(Pop) TL_OP(Print) TL_OP(Unary) TL_OP(Binary) TL_OP(Bool) TL_OP(Jump) TL_OP(Jz) TL_OP(Jnz) TL_OP(Call) TL_OP(Ret) TL_OP(Halt) TL_OP(ForInit) TL_OP(ForNext) TL_OP(ScanInit) TL_OP(ScanNext)
#undef TL_OP
}fail("Unknown opcode");}
const std::map<Str,std::pair<unsigned,unsigned>>& builtins(){
 static const std::map<Str,std::pair<unsigned,unsigned>> m={
 {"text",{1,1}},{"str",{1,1}},{"num",{1,1}},{"lower",{1,1}},{"length",{1,1}},{"wordcount",{1,1}},{"contains",{2,2}},{"replace",{3,3}},{"glob",{2,2}},{"starts",{2,2}},{"counter",{0,0}},{"inc",{2,3}},{"get",{2,2}},{"size",{1,1}},{"report",{1,1}},{"raw",{1,1}},{"nf",{1,1}},{"field",{2,2}},{"read",{1,1}},{"write",{2,2}},{"append",{2,2}},{"bt",{1,1}},{"digits",{1,1}},{"morse",{1,1}},{"trit",{1,1}},{"pack",{1,1}},{"unpack",{1,1}},{"ring27",{1,1}},{"ring108",{1,1}},{"phase",{3,3}},{"crt",{2,2}},{"activate",{1,1}},{"vec",{0,4096}},{"at",{2,2}},{"rotate",{2,2}},{"dot",{2,2}},{"linear",{3,3}}};return m;}
bool ident_name(const Str&s){if(s.empty()||s.size()>1024)return false;auto alpha=[](unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';};if(!alpha(s[0]))return false;for(unsigned char c:s)if(!alpha(c)&&!(c>='0'&&c<='9'))return false;return true;}
struct Compiler{
 Program p;std::map<Str,uint32_t> ids;Fn*f=nullptr;uint32_t line=1;size_t count=0,bytes=0;
 uint32_t id(const Str&s){auto i=ids.find(s);if(i!=ids.end())return i->second;if(p.pool.size()>=32768||s.size()>BC_LIMIT-bytes)fail("Constant pool limit");bytes+=s.size();auto n=(uint32_t)p.pool.size();p.pool.push_back(s);ids.emplace(s,n);return n;}
 uint32_t emit(Op o,uint32_t a=0,uint32_t b=0){if(++count>CODE_LIMIT)fail("Bytecode instruction limit");f->code.push_back({o,a,b,line});return (uint32_t)f->code.size()-1;}
 uint32_t pc(){return (uint32_t)f->code.size();}
 void patch(uint32_t i,uint32_t target){f->code.at(i).a=target;}
 void expr(const E&e){
  if(e.k=="num"){parse_int(e.s);emit(Op::Int,id(e.s));}
  else if(e.k=="str")emit(Op::Text,id(e.s));
  else if(e.k=="var")emit(Op::Load,id(e.s));
  else if(e.k=="un"){expr(e.a[0]);emit(Op::Unary,id(e.s));}
  else if(e.k=="bin"){
    expr(e.a[0]);if(e.s=="&&"||e.s=="||"){auto j=emit(e.s=="&&"?Op::Jz:Op::Jnz);expr(e.a[1]);emit(Op::Bool);auto end=emit(Op::Jump);patch(j,pc());emit(Op::Int,id(e.s=="&&"?"0":"1"));patch(end,pc());}
    else{expr(e.a[1]);emit(Op::Binary,id(e.s));}
  }else if(e.k=="call"){
    if((e.s=="bt"||e.s=="pack")&&e.a.size()==1&&e.a[0].k=="str"){
      bool folded=false;I value=0;try{if(e.s=="pack"&&e.a[0].s.size()!=3)fail("Expected tryte");value=bt(e.a[0].s)+(e.s=="pack"?13:0);folded=true;}catch(const std::exception&){}
      if(folded){emit(Op::Int,id(std::to_string(value)));return;}
    }
    for(auto&q:e.a)expr(q);emit(Op::Call,id(e.s),(uint32_t)e.a.size());
  }
  else fail("Unknown AST expression");
 }
 void stmts(const std::vector<S>&ss,bool function){for(auto&s:ss){line=(uint32_t)s.line;
  if(s.k=="fn")continue;
  if(s.k=="let"||s.k=="set"){expr(s.a[0]);emit(s.k=="let"?Op::Let:Op::Set,id(s.name));}
  else if(s.k=="print"||s.k=="legacy"){if(s.k=="legacy"&&s.a[0].k=="str"){emit(Op::Text,id(morse(s.a[0].s)));}else expr(s.a[0]);emit(Op::Print);}
  else if(s.k=="eval"){expr(s.a[0]);emit(Op::Pop);}
  else if(s.k=="return"){if(!function)fail("return outside function");expr(s.a[0]);emit(Op::Ret);}
  else if(s.k=="if"){expr(s.a[0]);auto j=emit(Op::Jz);stmts(s.body,function);auto e=emit(Op::Jump);patch(j,pc());stmts(s.other,function);patch(e,pc());}
  else if(s.k=="while"){auto top=pc();expr(s.a[0]);auto j=emit(Op::Jz);stmts(s.body,function);line=(uint32_t)s.line;emit(Op::Jump,top);patch(j,pc());}
  else if(s.k=="for"||s.k=="scan"){
   if(f->loops.size()>=1024)fail("Loop slot limit");uint32_t slot=(uint32_t)f->loops.size();bool range=s.k=="for";f->loops.push_back({id(s.name),(uint8_t)(range?0:s.params[0]=="csv"?2:1)});
   for(auto&e:s.a)expr(e);emit(range?Op::ForInit:Op::ScanInit,slot);
   auto top=pc();auto next=emit(range?Op::ForNext:Op::ScanNext,0,slot);stmts(s.body,function);emit(Op::Jump,top);patch(next,pc());
  }else fail("Unknown AST statement");
 }}
 Program compile(const Str&source){Parser parser{lex(source)};auto ss=parser.parse();p.fn.reserve(256);p.fn.push_back({id("")});
  for(auto&s:ss)if(s.k=="fn"){if(p.fn.size()>=256)fail("Function limit");Fn q;q.name=id(s.name);for(auto&x:s.params)q.params.push_back(id(x));p.fn.push_back(std::move(q));}
  f=&p.fn[0];stmts(ss,false);emit(Op::Halt);
  size_t i=1;for(auto&s:ss)if(s.k=="fn"){f=&p.fn[i++];line=(uint32_t)s.line;stmts(s.body,true);emit(Op::Halt);}
  return std::move(p);
 }
};
void verify_program(const Program&p){
 if(p.fn.empty()||p.fn.size()>256||p.pool.empty()||p.pool.size()>32768)fail("Invalid module size");
 auto pool=[&](uint32_t x)->const Str&{if(x>=p.pool.size())fail("Constant index");return p.pool[x];};
 auto name=[&](uint32_t x)->const Str&{auto&s=pool(x);if(!ident_name(s))fail("Invalid identifier");return s;};
 size_t bytes=0,total=0;for(auto&s:p.pool){if(s.size()>LIMIT||s.size()>BC_LIMIT-bytes)fail("Constant size");bytes+=s.size();codepoints(s);}
 if(!pool(p.fn[0].name).empty()||!p.fn[0].params.empty())fail("Invalid entry");
 std::map<Str,size_t> funcs;
 for(size_t i=1;i<p.fn.size();i++){auto&f=p.fn[i];auto&n=name(f.name);if(!funcs.emplace(n,f.params.size()).second)fail("Duplicate function");if(f.params.size()>256)fail("Parameter limit");std::set<Str> seen;for(auto v:f.params)if(!seen.insert(name(v)).second)fail("Duplicate parameter");}
 for(size_t fi=0;fi<p.fn.size();fi++){auto&f=p.fn[fi];size_t n=f.code.size();if(!n||n>CODE_LIMIT-total||f.loops.size()>1024)fail("Code size");total+=n;
  for(auto&l:f.loops){name(l.name);if(l.kind>2)fail("Loop kind");}
  auto target=[&](uint32_t x){if(x>=n)fail("Jump target");};
  auto slot=[&](uint32_t x,bool range){if(x>=f.loops.size()||(f.loops[x].kind==0)!=range)fail("Loop slot");};
  for(auto&i:f.code){opname(i.op);switch(i.op){
   case Op::Int:parse_int(pool(i.a));break;
   case Op::Text:pool(i.a);break;
   case Op::Load:case Op::Let:case Op::Set:name(i.a);break;
   case Op::Unary:if(pool(i.a)!="+"&&pool(i.a)!="-"&&pool(i.a)!="!")fail("Unary opcode");break;
   case Op::Binary:{static const std::set<Str> ops={"+","-","*","/","%","==","!=","<",">","<=",">="};if(!ops.count(pool(i.a)))fail("Binary opcode");break;}
   case Op::Call:{auto&v=name(i.a);auto b=builtins().find(v);auto u=funcs.find(v);if(b!=builtins().end()){if(i.b<b->second.first||i.b>b->second.second)fail("Builtin arity: "+v);}else if(u==funcs.end()||i.b!=u->second)fail("Unknown function or arity: "+v);break;}
   case Op::Jump:case Op::Jz:case Op::Jnz:target(i.a);break;
   case Op::ForInit:case Op::ScanInit:slot(i.a,i.op==Op::ForInit);break;
   case Op::ForNext:case Op::ScanNext:target(i.a);slot(i.b,i.op==Op::ForNext);break;
   case Op::Ret:if(fi==0)fail("Return in entry");break;
   default:break;
  }}
  // Worklist verifies the operand stack at every reachable control-flow join.
  std::vector<int> depth(n,-1);std::vector<uint32_t> todo{0};depth[0]=0;
  auto visit=[&](uint32_t j,int d){target(j);if(depth[j]<0){depth[j]=d;todo.push_back(j);}else if(depth[j]!=d)fail("Stack height mismatch");};
  while(!todo.empty()){auto pc=todo.back();todo.pop_back();auto i=f.code[pc];int d=depth[pc],take=0,give=0;bool fall=true;
   switch(i.op){case Op::Int:case Op::Text:case Op::Load:give=1;break;case Op::Let:case Op::Set:case Op::Pop:case Op::Print:take=1;break;case Op::Unary:case Op::Bool:take=1;give=1;break;case Op::Binary:take=2;give=1;break;case Op::Call:take=(int)i.b;give=1;break;case Op::Jz:case Op::Jnz:take=1;break;case Op::ForInit:take=2;break;case Op::ScanInit:take=1;break;case Op::Ret:take=1;fall=false;break;case Op::Halt:fall=false;break;case Op::Jump:fall=false;break;default:break;}
   if(d<take)fail("Stack underflow");d=d-take+give;if(d>(int)STACK_LIMIT)fail("Stack limit");
   if((i.op==Op::Ret||i.op==Op::Halt)&&d!=0)fail("Unbalanced terminal stack");
   if(i.op==Op::Jump||i.op==Op::Jz||i.op==Op::Jnz||i.op==Op::ForNext||i.op==Op::ScanNext)visit(i.a,d);
   if(fall)visit(pc+1,d);
  }
 }
}
using Bytes=std::vector<uint8_t>;
void put32(Bytes&b,uint32_t n){for(unsigned j=0;j<4;j++)b.push_back((uint8_t)(n>>(j*8)));}
Bytes encode(const Program&p){verify_program(p);Bytes b={'T','L','B','C',1,0,0,0};
 put32(b,(uint32_t)p.pool.size());for(auto&s:p.pool){put32(b,(uint32_t)s.size());b.insert(b.end(),s.begin(),s.end());}
 put32(b,(uint32_t)p.fn.size());for(auto&f:p.fn){put32(b,f.name);put32(b,(uint32_t)f.params.size());for(auto x:f.params)put32(b,x);put32(b,(uint32_t)f.loops.size());for(auto&l:f.loops){put32(b,l.name);b.push_back(l.kind);}put32(b,(uint32_t)f.code.size());for(auto&i:f.code){b.push_back((uint8_t)i.op);put32(b,i.a);put32(b,i.b);put32(b,i.line);}}
 if(b.size()>BC_LIMIT)fail("Bytecode size limit");return b;
}
struct Decoder{const uint8_t*p;size_t n,pos=0;uint8_t u8(){if(pos==n)fail("Truncated bytecode");return p[pos++];}uint32_t u32(){uint32_t x=0;for(unsigned j=0;j<4;j++)x|=uint32_t(u8())<<(8*j);return x;}uint32_t count(uint32_t max){auto x=u32();if(x>max)fail("Bytecode count limit");return x;}Str text(){auto k=count((uint32_t)LIMIT);if(k>n-pos)fail("Truncated constant");Str s((const char*)p+pos,k);pos+=k;return s;}};
Program decode(const uint8_t*b,size_t n){if(!b||n>BC_LIMIT||n<8)fail("Invalid bytecode length");Decoder d{b,n};for(uint8_t c:Bytes{'T','L','B','C',1,0,0,0})if(d.u8()!=c)fail("Invalid TLBC magic/version");
 Program p;auto k=d.count(32768);for(uint32_t i=0;i<k;i++)p.pool.push_back(d.text());auto nf=d.count(256);size_t total=0;for(uint32_t j=0;j<nf;j++){Fn f;f.name=d.u32();auto np=d.count(256);while(np--)f.params.push_back(d.u32());auto nl=d.count(1024);while(nl--){auto name=d.u32();auto kind=d.u8();f.loops.push_back({name,kind});}auto ni=d.count((uint32_t)(CODE_LIMIT-total));total+=ni;while(ni--){auto op=(Op)d.u8();auto a=d.u32(),b=d.u32(),line=d.u32();f.code.push_back({op,a,b,line});}p.fn.push_back(std::move(f));}
 if(d.pos!=n)fail("Trailing bytecode data");verify_program(p);return p;
}
Str disassemble(const Program&p){std::ostringstream o;o<<"TLBC/1\n";for(size_t j=0;j<p.fn.size();j++){auto&f=p.fn[j];o<<"fn "<<(j?p.pool[f.name]:"<entry>")<<" args="<<f.params.size()<<" loops="<<f.loops.size()<<"\n";for(size_t pc=0;pc<f.code.size();pc++){auto&i=f.code[pc];o<<pc<<" "<<opname(i.op)<<" "<<i.a<<" "<<i.b<<" ; line "<<i.line;if(i.op==Op::Call||i.op==Op::Load||i.op==Op::Let||i.op==Op::Set||i.op==Op::Unary||i.op==Op::Binary||i.op==Op::Int)o<<" ["<<p.pool[i.a]<<"]";o<<"\n";if((size_t)o.tellp()>LIMIT)fail("Disassembly size limit");}}return o.str();}

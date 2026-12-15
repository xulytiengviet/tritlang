// SPDX-License-Identifier: GPL-3.0-only
// Included inside namespace trit after host services (Runtime).
struct VM:Runtime{
 const Program&p;std::map<Str,size_t> functions_bc;
 struct State{bool ready=false;I cur=0,end=0,nr=0;std::unique_ptr<std::ifstream> in;};
 explicit VM(const Program&program,const char*root):Runtime(root),p(program){for(size_t i=1;i<p.fn.size();i++)functions_bc.emplace(p.pool[p.fn[i].name],i);}
 V binary(const Str&op,const V&a,const V&b){
  if(op=="=="||op=="!="){bool same=false;if(a.index()==b.index()){if(a.index()==0)same=num(a)==num(b);else if(a.index()==1)same=str(a)==str(b);else if(a.index()==2)same=vec(a)==vec(b);}return I(op=="=="?same:!same);}
  if(op=="+"&&a.index()==1&&b.index()==1){if(str(a).size()+str(b).size()>LIMIT)fail("String limit");return str(a)+str(b);}
  I x=num(a),y=num(b);if(op=="+")return add(x,y);if(op=="-")return add(x,-y);if(op=="*")return mul(x,y);if(op=="/"||op=="%"){if(!y)fail("Division by zero");return op=="/"?x/y:x%y;}if(op=="<")return I(x<y);if(op==">")return I(x>y);if(op=="<=")return I(x<=y);if(op==">=")return I(x>=y);fail("Unknown operator");
 }
 V frame(size_t fi,const std::vector<V>&args){
  if(callDepth>=32)fail("Call depth limit");auto&f=p.fn.at(fi);if(args.size()!=f.params.size())fail("Function arity");
  struct FrameGuard{VM&v;bool local;FrameGuard(VM&x,bool l):v(x),local(l){if(local){v.scopes.emplace_back();++v.callDepth;}}~FrameGuard(){if(local){v.scopes.pop_back();--v.callDepth;}}}guard(*this,fi!=0);
  for(size_t j=0;j<args.size();j++)bind(p.pool[f.params[j]],args[j],false);
  std::vector<V> stack;std::vector<State> loops(f.loops.size());size_t pc=0;
  auto pop=[&](){if(stack.empty())fail("Stack underflow");V v=std::move(stack.back());stack.pop_back();return v;};
  auto push=[&](V v){if(stack.size()>=STACK_LIMIT)fail("Stack limit");stack.push_back(std::move(v));};
  while(pc<f.code.size()){auto i=f.code[pc++];try{tick();switch(i.op){
   case Op::Int:push(parse_int(p.pool[i.a]));break;
   case Op::Text:push(p.pool[i.a]);break;
   case Op::Load:push(lookup(p.pool[i.a]));break;
   case Op::Let:case Op::Set:bind(p.pool[i.a],pop(),i.op==Op::Set);break;
   case Op::Pop:pop();break;
   case Op::Print:print(pop());break;
   case Op::Unary:{auto x=num(pop());auto&op=p.pool[i.a];push(op=="-"?-x:op=="+"?x:I(!x));break;}
   case Op::Binary:{auto b=pop(),a=pop();push(binary(p.pool[i.a],a,b));break;}
   case Op::Bool:push(I(num(pop())!=0));break;
   case Op::Jump:pc=i.a;break;
   case Op::Jz:if(!num(pop()))pc=i.a;break;
   case Op::Jnz:if(num(pop()))pc=i.a;break;
   case Op::Call:{std::vector<V> a(i.b);for(size_t j=a.size();j>0;j--)a[j-1]=pop();auto&n=p.pool[i.a];if(builtins().count(n))push(invoke(n,a));else push(frame(functions_bc.at(n),a));break;}
   case Op::Ret:return pop();
   case Op::Halt:if(fi)fail("Function missing return: "+p.pool[f.name]);return I(0);
   case Op::ForInit:{auto&l=loops[i.a];l.end=num(pop());l.cur=num(pop());l.ready=true;break;}
   case Op::ForNext:{auto&l=loops[i.b];if(!l.ready)fail("Uninitialized range");if(l.cur>=l.end){l.ready=false;pc=i.a;}else{bind(p.pool[f.loops[i.b].name],l.cur,false);++l.cur;}break;}
   case Op::ScanInit:{auto&l=loops[i.a];auto v=pop();auto file=path(str(v));if(!fs::is_regular_file(file))fail("Not a regular file");l.in=std::make_unique<std::ifstream>(file,std::ios::binary);if(!*l.in)fail("Open failed");l.ready=true;l.nr=0;break;}
   case Op::ScanNext:{auto&l=loops[i.b];if(!l.ready||!l.in)fail("Uninitialized scan");Record row;auto&meta=f.loops[i.b];if(!(meta.kind==2?nextCsv(*l.in,row):nextLine(*l.in,row))){l.in.reset();l.ready=false;pc=i.a;}else{bind("NR",++l.nr,false);bind("NF",I(row.fields.size()),false);bind(p.pool[meta.name],std::move(row),false);}break;}
  }}catch(const std::exception&e){fail("Line "+std::to_string(i.line)+" [VM "+opname(i.op)+"]: "+e.what());}}
  fail("VM fell off function");
 }
 Str execute(){frame(0,{});return output;}
};

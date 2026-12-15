// SPDX-License-Identifier: GPL-3.0-only
// Scalar typed SSA subset. All values are symmetric i32, computed in i64.
struct SSAValue{Str op;int a=-1,b=-1;I value=0;};
struct ScalarIR{size_t params=0;std::vector<SSAValue> nodes;int result=-1;};
constexpr I AOT_MAX=2147483647;
ScalarIR scalar_ir(const Program&p){
 if(p.fn.size()!=2||p.fn[0].code.size()!=1||p.fn[0].code[0].op!=Op::Halt)fail("AOT requires exactly one function and no entry statements");
 auto&f=p.fn[1];if(f.params.size()>4||!f.loops.empty())fail("AOT supports 0..4 scalar parameters and no loops");
 ScalarIR ir;ir.params=f.params.size();std::vector<int> stack;
 auto push=[&](SSAValue v){if(ir.nodes.size()>=4096)fail("SSA value limit");stack.push_back((int)ir.nodes.size());ir.nodes.push_back(std::move(v));};
 auto pop=[&](){if(stack.empty())fail("SSA stack underflow");int n=stack.back();stack.pop_back();return n;};
 bool returned=false;
 for(auto&i:f.code){if(returned){if(i.op!=Op::Halt)fail("AOT unreachable code");continue;}
  if(i.op==Op::Int){I v=parse_int(p.pool[i.a]);if(v< -AOT_MAX||v>AOT_MAX)fail("AOT constant outside i32");push({"const",-1,-1,v});}
  else if(i.op==Op::Load){auto it=std::find(f.params.begin(),f.params.end(),i.a);if(it==f.params.end())fail("AOT only parameter loads");push({"param",-1,-1,(I)(it-f.params.begin())});}
  else if(i.op==Op::Unary){auto x=pop();auto op=p.pool[i.a];if(op=="+")stack.push_back(x);else if(op=="-")push({"neg",x});else fail("AOT unary subset");}
  else if(i.op==Op::Binary){auto op=p.pool[i.a];if(op!="+"&&op!="-"&&op!="*")fail("AOT binary subset");auto y=pop(),x=pop();push({op,x,y});}
  else if(i.op==Op::Ret){ir.result=pop();if(!stack.empty())fail("SSA terminal stack");returned=true;}
  else fail("AOT unsupported opcode: "+Str(opname(i.op)));
 }
 if(!returned)fail("AOT missing return");
 // Fold only total, in-range constant expressions. Retain overflowing expressions,
 // because each original checked operation is observable via the error sentinel.
 for(auto&v:ir.nodes){if(v.a<0)continue;auto&a=ir.nodes[v.a];if(a.op!="const")continue;I n=0;if(v.op=="neg")n=-a.value;else{auto&b=ir.nodes[v.b];if(b.op!="const")continue;n=v.op=="+"?a.value+b.value:v.op=="-"?a.value-b.value:a.value*b.value;}if(n>=-AOT_MAX&&n<=AOT_MAX)v={"const",-1,-1,n};}
 return ir;
}
Str ir_text(const ScalarIR&ir){std::ostringstream o;o<<"TSSA/1 checked-i32\n";for(size_t j=0;j<ir.nodes.size();j++){auto&v=ir.nodes[j];o<<"%"<<j<<" : i32 = "<<v.op;if(v.op=="const"||v.op=="param")o<<" "<<v.value;else{o<<" %"<<v.a;if(v.b>=0)o<<", %"<<v.b;}o<<"\n";}o<<"return %"<<ir.result<<"\n";return o.str();}
Str emit_c(const ScalarIR&ir){std::ostringstream o;o<<"/* TritLang TSSA/1: INT64_MIN = arithmetic/domain error. */\n#include <stdint.h>\n#ifdef __cplusplus\nextern \"C\"\n#endif\nint64_t tl_aot(";if(!ir.params)o<<"void";for(size_t i=0;i<ir.params;i++){if(i)o<<",";o<<"int32_t p"<<i;}o<<") {\n";for(size_t i=0;i<ir.params;i++)o<<"if(p"<<i<<" == INT32_MIN) return INT64_MIN;\n";for(size_t j=0;j<ir.nodes.size();j++){auto&v=ir.nodes[j];o<<"int64_t v"<<j<<" = ";if(v.op=="const")o<<v.value;else if(v.op=="param")o<<"p"<<v.value;else if(v.op=="neg")o<<"-v"<<v.a;else o<<"v"<<v.a<<v.op<<"v"<<v.b;o<<";\nif(v"<<j<<" < -2147483647LL || v"<<j<<" > 2147483647LL) return INT64_MIN;\n";}o<<"return v"<<ir.result<<";\n}\n";return o.str();}
Str emit_asm(const ScalarIR&ir){std::ostringstream o;const char*regs[]={"%edi","%esi","%edx","%ecx"};auto mem=[](size_t j){return std::to_string(-8*(int)(j+1))+"(%rbp)";};size_t slots=ir.nodes.size()+ir.params;
 o<<".text\n.globl tl_aot\n.type tl_aot,@function\ntl_aot:\n pushq %rbp\n movq %rsp,%rbp\n subq $"<<((slots*8+15)/16*16)<<",%rsp\n";
 for(size_t j=0;j<ir.params;j++)o<<" movslq "<<regs[j]<<",%rax\n cmpq $-2147483648,%rax\n je .Lerr\n movq %rax,"<<mem(ir.nodes.size()+j)<<"\n";
 for(size_t j=0;j<ir.nodes.size();j++){auto&v=ir.nodes[j];if(v.op=="const")o<<" movq $"<<v.value<<",%rax\n";else if(v.op=="param")o<<" movq "<<mem(ir.nodes.size()+(size_t)v.value)<<",%rax\n";else{o<<" movq "<<mem(v.a)<<",%rax\n";if(v.op=="neg")o<<" negq %rax\n";else o<<" "<<(v.op=="+"?"addq":v.op=="-"?"subq":"imulq")<<" "<<mem(v.b)<<",%rax\n";}o<<" cmpq $2147483647,%rax\n jg .Lerr\n cmpq $-2147483647,%rax\n jl .Lerr\n movq %rax,"<<mem(j)<<"\n";}
 o<<" movq "<<mem(ir.result)<<",%rax\n leave\n ret\n.Lerr:\n movabsq $-9223372036854775808,%rax\n leave\n ret\n.size tl_aot,.-tl_aot\n.section .note.GNU-stack,\"\",@progbits\n";return o.str();
}
void uleb(Bytes&b,uint32_t n){do{auto c=(uint8_t)(n&127);n>>=7;b.push_back(c|(n?128:0));}while(n);}
void sleb(Bytes&b,I n){while(true){uint8_t c=(uint8_t)(uint64_t(n)&127);I next=n/128;if(n<0&&n%128) --next;bool end=(next==0&&!(c&64))||(next==-1&&(c&64));b.push_back(c|(end?0:128));if(end)break;n=next;}}
void wasm_section(Bytes&b,uint8_t id,const Bytes&s){b.push_back(id);uleb(b,(uint32_t)s.size());b.insert(b.end(),s.begin(),s.end());}
Bytes emit_wasm(const ScalarIR&ir){
 Bytes module={0,97,115,109,1,0,0,0},type={1,0x60};uleb(type,(uint32_t)ir.params);for(size_t i=0;i<ir.params;i++)type.push_back(0x7f);type.push_back(1);type.push_back(0x7e);wasm_section(module,1,type);wasm_section(module,3,{1,0});wasm_section(module,7,{1,6,'t','l','_','a','o','t',0,0});
 Bytes code;uleb(code,1);uleb(code,(uint32_t)ir.nodes.size());code.push_back(0x7e);
 auto get=[&](uint32_t i){code.push_back(0x20);uleb(code,i);};auto put=[&](uint32_t i){code.push_back(0x21);uleb(code,i);};auto con=[&](I n){code.push_back(0x42);sleb(code,n);};
 auto reject=[&](){code.push_back(0x04);code.push_back(0x40);con(std::numeric_limits<I>::min());code.push_back(0x0f);code.push_back(0x0b);};
 for(uint32_t j=0;j<ir.params;j++){get(j);code.push_back(0xac);con(-2147483648LL);code.push_back(0x51);reject();}
 for(size_t j=0;j<ir.nodes.size();j++){auto&v=ir.nodes[j];uint32_t id=(uint32_t)(ir.params+j);
  if(v.op=="const")con(v.value);else if(v.op=="param"){get((uint32_t)v.value);code.push_back(0xac);}else if(v.op=="neg"){con(0);get((uint32_t)(ir.params+v.a));code.push_back(0x7d);}else{get((uint32_t)(ir.params+v.a));get((uint32_t)(ir.params+v.b));code.push_back(v.op=="+"?0x7c:v.op=="-"?0x7d:0x7e);}
  put(id);get(id);con(AOT_MAX);code.push_back(0x55);reject();get(id);con(-AOT_MAX);code.push_back(0x53);reject();
 }
 get((uint32_t)(ir.params+ir.result));code.push_back(0x0b);Bytes body={1};uleb(body,(uint32_t)code.size());body.insert(body.end(),code.begin(),code.end());wasm_section(module,10,body);return module;
}

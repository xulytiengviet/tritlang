// SPDX-License-Identifier: GPL-3.0-only
#include "trit_native.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
namespace fs=std::filesystem;
int checks=0;
void eq(bool ok,const char*m){if(!ok)throw std::runtime_error(m);++checks;}
std::string run(const char*s,const std::string&root="",bool bad=false){std::vector<char>b(1048577);size_t n=0;int rc=tl_run_utf8(s,root.empty()?nullptr:root.c_str(),b.data(),b.size(),&n);if(bad){eq(rc!=0,"expected reject");return{};}if(rc)throw std::runtime_error(b.data());return std::string(b.data(),n-1);}
int main(){try{
    eq(tl_abi_version()==1,"ABI");eq(tl_bytecode_version()==1,"bytecode ABI");int8_t w[]={1,0,-1};int32_t x[]={5,3,2};int64_t z=0;eq(tl_dot_i8(w,x,3,&z)==0&&z==3,"C dot");
    int8_t m[]={1,0,-1,-1,1,0};int64_t y[2];eq(tl_dense_i8(m,x,2,3,y)==0&&y[0]==3&&y[1]==-2,"C dense");w[0]=2;eq(tl_dot_i8(w,x,3,&z)==2,"invalid weight");
    {int8_t w[]={-1,0,1,1,-1};int32_t x[]={4,7,3,9,2};uint8_t p[2];int64_t z=0;eq(tl_pack_i8(w,5,p,2)==0&&p[0]==164&&p[1]==0,"packed ABI");eq(tl_dot_packed(p,2,x,5,&z)==0&&z==6,"packed dot");p[1]=4;eq(tl_dot_packed(p,2,x,5,&z)==2,"packed padding");}
    {const char* source="fn f(n){if(n<=1){return 1;}return n*f(n-1);} print f(6);";std::vector<char> b(1048577);size_t n=0;eq(tl_run_reference_utf8(source,nullptr,b.data(),b.size(),&n)==0&&run(source)==std::string(b.data(),n-1),"AST VM parity");}
    for(int i=-20;i<=20;i++){auto source="let n="+std::to_string(i)+"; let s=0; for j in range(0,8){if(j%2){s=s+n*j;}else{s=s-j;}} print s; print n!=0&&100/n>0;";std::vector<char> b(1048577);size_t n=0;eq(tl_run_reference_utf8(source.c_str(),nullptr,b.data(),b.size(),&n)==0&&run(source.c_str())==std::string(b.data(),n-1),"AST VM differential");}
    {std::vector<int8_t>w(259);std::vector<int32_t>x(259);for(size_t i=0;i<w.size();i++){w[i]=(int8_t)(i%3)-1;x[i]=i%2?INT32_MIN:INT32_MAX;}for(size_t n=0;n<=w.size();n++){int64_t a=0,b=0;eq(tl_dot_i8(w.data(),x.data(),n,&a)==0&&tl_dot_simd(w.data(),x.data(),n,&b)==0&&a==b,"SIMD parity");}w[0]=2;eq(tl_dot_simd(w.data(),x.data(),w.size(),&z)==2,"SIMD invalid trit");}
    {uint8_t model[]={'T','L','M','1',2,0,0,0,3,0,0,0,6,24};uint32_t r=0,c=0;int32_t input[]={5,3,2,1,2,3};int64_t out[4];eq(tl_model_shape(model,sizeof(model),&r,&c)==0&&r==2&&c==3,"model shape");eq(tl_model_infer(model,sizeof(model),input,6,2,out,4)==0&&out[0]==3&&out[1]==-2&&out[2]==-2&&out[3]==1,"model batch");model[12]=3;eq(tl_model_shape(model,sizeof(model),&r,&c)==2,"invalid model trit");}
    {const char* s="let x=1; print x+41;";size_t n=0;char error[1024]={};eq(tl_compile_utf8(s,nullptr,0,&n,error,sizeof(error))==1&&n>0,"compile query");std::vector<uint8_t>b(n);eq(tl_compile_utf8(s,b.data(),b.size(),&n,error,sizeof(error))==0,"compile bytes");tl_module*m=nullptr;eq(tl_module_load(b.data(),b.size(),&m,error,sizeof(error))==0&&m,"module load");for(int j=0;j<3;j++){size_t out=0;eq(tl_module_run(m,nullptr,error,sizeof(error),&out)==0&&std::string(error)=="42\n","module reuse");}tl_module_free(m);}
    eq(run("fn f(x){if(x<=1){return 1;}return x*f(x-1);} print f(5);")=="120\n","recursion");
    eq(run("let s=0; for i in range(0,10){s=s+i;} while(s<50){s=s+1;} print s;")=="50\n","loops");
    eq(run(u8"print lower(\"ĐẮK LẮK, TIẾNG VIỆT\"); print length(\"Việt\"); print wordcount(\"xin chào Việt Nam\");")==u8"đắk lắk, tiếng việt\n4\n4\n","Vietnamese");
    eq(run("print 2+3*4; print -7/2; print 0&&1/0; print 1||1/0;")=="14\n-3\n0\n1\n","arithmetic");
    eq(run(u8"let m=counter(); inc(m,\"Bến Tre\"); inc(m,\"Bến Tre\",2); inc(m,\"An Giang\"); print get(m,\"Bến Tre\"); print size(m); print report(m);")==u8"3\n2\nAn Giang\t1\nBến Tre\t3\n\n","AWK counter");
    eq(run(u8"print replace(\"Việt Nam Việt Nam\",\"Việt Nam\",\"VN\"); print glob(\"Việt Nam\",\"Vi?t*\");")==u8"VN VN\n1\n","stream DSL builtins");
    eq(run(u8"haml f(x){traz x* @\"+-\";} dath s=0; laph i trogp zays(1,6){s=s+i;} xadb f(s); xadb @\"+-0\"; xadb @@\"+-0\"; xadb +1; xadb thuzk(\"TIẾNG VIỆT\");")==u8"30\n6\n19\n1\ntiếng việt\n","CVNSS aliases and literals");
    run("xadb @@\"+\";","",true);run("xadb @\"xyz\";","",true);
    eq(run("print linear(vec(1,0,-1,-1,1,0),vec(5,3,2),2); print activate(-8);")=="[3, -2]\n-1\n","AI DSL");
    eq(run("<\".... . .-.. .-.. ---\">; <bt(\"+-0\")>; print crt(2,5); print rotate(vec(1,2,3),-1);")=="HELLO\n6\n86\n[3, 1, 2]\n","legacy subset");
    for(int i=-1000;i<=1000;i++){auto s="print bt(digits("+std::to_string(i)+"));";eq(run(s.c_str())==std::to_string(i)+"\n","balanced round trip");}
    for(int i=0;i<27;i++){auto s="print pack(unpack("+std::to_string(i)+"));";eq(run(s.c_str())==std::to_string(i)+"\n","tryte round trip");}
    for(int a=0;a<4;a++)for(int b=0;b<27;b++){auto s="print crt("+std::to_string(a)+","+std::to_string(b)+");";int v=std::stoi(run(s.c_str()));eq(v%4==a&&v%27==b,"CRT");}
    for(auto s:{"print 9223372036854775807+1;","print 9223372036854775807*2;","print 1/0;","print x;","return 1;","print dot(vec(2),vec(1));","print dot(vec(1),vec());","while(1){}","fn f(){return f();} print f();","print bt(\"?\");","print read(\"x\");"})run(s,"",true);
    auto root=fs::current_path()/"trit-test-data";fs::create_directories(root);
    {std::ofstream f(root/"sample.csv",std::ios::binary);f<<u8"ten,diem\r\n\"Nguyễn, An\",8\r\n\"Trần \"\"B\"\"\",10\r\n\"đa\n dòng\",4\r\n";}
    {std::ofstream f(root/"words.txt",std::ios::binary);f<<u8"Xin chào\nViệt Nam\n";}
    {std::ofstream f(root/"bad.csv");f<<"\"oops";}
    auto p=root.u8string();
    eq(run("let total=0; scan r in csv(\"sample.csv\"){if(NR>1){total=total+num(field(r,2));}} print total;",p)=="22\n","CSV aggregation");
    eq(run(u8"scan r in csv(\"sample.csv\"){if(NR==2){print field(r,1);}if(NR==3){print field(r,1);}if(NR==4){print field(r,1);}}",p)==u8"Nguyễn, An\nTrần \"B\"\nđa\n dòng\n","quoted CSV");
    eq(run("scan r in lines(\"words.txt\"){print NF; print field(r,1);}",p)==u8"2\nXin\n2\nViệt\n","line fields");
    eq(run(u8"write(\"out.txt\",\"Tiếng Việt\"); append(\"out.txt\",\"\\n\"); print read(\"out.txt\");",p)==u8"Tiếng Việt\n\n","file write read");
    run("scan r in csv(\"bad.csv\"){}",p,true);run("read(\"../escape\");",p,true);
    fs::remove_all(root);
    std::cout<<"PASS "<<checks<<" native assertions\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}

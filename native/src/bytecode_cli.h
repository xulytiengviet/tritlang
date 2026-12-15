// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trit_native.h"
#include "cli_color.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
namespace tlbc_cli{
inline std::vector<uint8_t> read(const std::string&path,size_t cap){std::ifstream in(std::filesystem::u8path(path),std::ios::binary);if(!in)throw std::runtime_error("Cannot open input");std::vector<uint8_t>b;char c;while(in.get(c)){if(b.size()>=cap)throw std::runtime_error("Input size limit");b.push_back((uint8_t)c);}if(in.bad())throw std::runtime_error("Read failed");return b;}
inline int execute(const std::vector<std::string>&a){try{
 auto cmd=a[1];
 if(cmd=="codegen"){if(a.size()!=5)throw std::runtime_error("codegen FILE ir|c|cpp|asm|wasm OUTPUT");auto b=read(a[2],8*1048576);std::vector<char> err(4096);size_t n=0;int rc=tl_codegen_bytecode(b.data(),b.size(),a[3].c_str(),nullptr,0,&n,err.data(),err.size());if(rc!=1||!n||n>8*1048576)throw std::runtime_error(err[0]?err.data():"Codegen failed");std::vector<uint8_t> out(n);if(tl_codegen_bytecode(b.data(),b.size(),a[3].c_str(),out.data(),out.size(),&n,err.data(),err.size()))throw std::runtime_error(err[0]?err.data():"Codegen failed");auto path=std::filesystem::u8path(a[4]);if(std::filesystem::exists(path)||std::filesystem::is_symlink(path))throw std::runtime_error("Output exists");std::ofstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Cannot create output");f.write((const char*)out.data(),(std::streamsize)n);f.close();if(!f){std::error_code ec;std::filesystem::remove(path,ec);throw std::runtime_error("Write failed");}return 0;}
 if(cmd=="profile"||cmd=="trace"){if(a.size()<3||a.size()>4||(cmd=="profile"&&a.size()!=3))throw std::runtime_error("profile FILE | trace FILE [break-line]");uint32_t line=0;if(a.size()==4){size_t p=0;auto x=std::stoul(a[3],&p);if(!x||x>UINT32_MAX||p!=a[3].size())throw std::runtime_error("Invalid breakpoint");line=(uint32_t)x;}auto b=read(a[2],8*1048576);std::vector<char> out(1048577);size_t n=0;if(tl_profile_bytecode(b.data(),b.size(),cmd=="trace"?4096:0,line,out.data(),out.size(),&n))throw std::runtime_error(out[0]?out.data():"Profile failed");std::cout.write(out.data(),(std::streamsize)n-1);return 0;}
 bool compile=cmd=="compile",run=cmd=="exec",verify=cmd=="verify",disasm=cmd=="disasm";
 if((compile&&a.size()!=4)||(!compile&&!run&&a.size()!=3)||(run&&a.size()!=3&&a.size()!=5))throw std::runtime_error("compile SOURCE OUTPUT | verify FILE | disasm FILE | exec FILE [--root DIR]");
 std::vector<char> error(1048577);size_t needed=0;
 if(compile){auto b=read(a[2],1048576);if(b.size()>=3&&b[0]==0xef&&b[1]==0xbb&&b[2]==0xbf)b.erase(b.begin(),b.begin()+3);for(auto c:b)if(!c)throw std::runtime_error("NUL in source");b.push_back(0);std::vector<uint8_t> out(8*1048576);auto rc=tl_compile_utf8((const char*)b.data(),out.data(),out.size(),&needed,error.data(),error.size());if(rc)throw std::runtime_error(error[0]?error.data():"Compile failed");auto path=std::filesystem::u8path(a[3]);if(std::filesystem::exists(path)||std::filesystem::is_symlink(path))throw std::runtime_error("Output exists");std::ofstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Cannot create bytecode");f.write((const char*)out.data(),(std::streamsize)needed);f.close();if(!f){std::error_code ec;std::filesystem::remove(path,ec);throw std::runtime_error("Write failed");}return 0;}
 auto b=read(a[2],8*1048576);if(verify){if(tl_verify_bytecode(b.data(),b.size(),error.data(),error.size()))throw std::runtime_error(error[0]?error.data():"Verification failed");std::cout<<"PASS TLBC/1\n";return 0;}
 if(run&&a.size()==5&&tlcvn::option(a[3])!="--root")throw std::runtime_error("Expected --root");
 int rc=run?tl_run_bytecode(b.data(),b.size(),a.size()==5?a[4].c_str():nullptr,error.data(),error.size(),&needed):tl_disasm_bytecode(b.data(),b.size(),error.data(),error.size(),&needed);
 if(rc)throw std::runtime_error(error[0]?error.data():"Bytecode execution failed");std::cout.write(error.data(),(std::streamsize)(needed-1));return std::cout?0:1;
 }catch(const std::exception&e){tlcolor::error(e.what());return 1;}}
}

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
 auto cmd=a[1];bool compile=cmd=="compile",run=cmd=="exec",verify=cmd=="verify",disasm=cmd=="disasm";
 if((compile&&a.size()!=4)||(!compile&&!run&&a.size()!=3)||(run&&a.size()!=3&&a.size()!=5))throw std::runtime_error("compile SOURCE OUTPUT | verify FILE | disasm FILE | exec FILE [--root DIR]");
 std::vector<char> error(1048577);size_t needed=0;
 if(compile){auto b=read(a[2],1048576);if(b.size()>=3&&b[0]==0xef&&b[1]==0xbb&&b[2]==0xbf)b.erase(b.begin(),b.begin()+3);for(auto c:b)if(!c)throw std::runtime_error("NUL in source");b.push_back(0);std::vector<uint8_t> out(8*1048576);auto rc=tl_compile_utf8((const char*)b.data(),out.data(),out.size(),&needed,error.data(),error.size());if(rc)throw std::runtime_error(error[0]?error.data():"Compile failed");auto path=std::filesystem::u8path(a[3]);if(std::filesystem::exists(path)||std::filesystem::is_symlink(path))throw std::runtime_error("Output exists");std::ofstream f(path,std::ios::binary);if(!f)throw std::runtime_error("Cannot create bytecode");f.write((const char*)out.data(),(std::streamsize)needed);f.close();if(!f){std::error_code ec;std::filesystem::remove(path,ec);throw std::runtime_error("Write failed");}return 0;}
 auto b=read(a[2],8*1048576);if(verify){if(tl_verify_bytecode(b.data(),b.size(),error.data(),error.size()))throw std::runtime_error(error[0]?error.data():"Verification failed");std::cout<<"PASS TLBC/1\n";return 0;}
 if(run&&a.size()==5&&tlcvn::option(a[3])!="--root")throw std::runtime_error("Expected --root");
 int rc=run?tl_run_bytecode(b.data(),b.size(),a.size()==5?a[4].c_str():nullptr,error.data(),error.size(),&needed):tl_disasm_bytecode(b.data(),b.size(),error.data(),error.size(),&needed);
 if(rc)throw std::runtime_error(error[0]?error.data():"Bytecode execution failed");std::cout.write(error.data(),(std::streamsize)(needed-1));return std::cout?0:1;
 }catch(const std::exception&e){tlcolor::error(e.what());return 1;}}
}

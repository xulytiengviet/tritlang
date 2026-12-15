// SPDX-License-Identifier: GPL-3.0-only
#include "trit_native.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif
int stream_cli(const std::vector<std::string>&args);
int execute(const std::vector<std::string>&a){
    if(a.size()>=2&&a[1]=="stream")return stream_cli(std::vector<std::string>(a.begin()+2,a.end()));
    if(a.size()==2&&(a[1]=="--help"||a[1]=="-h")){std::cout<<"tritnative program.trit [--root directory]\ntritnative stream --from lines|csv|tsv --input PATH --format text|json|geojson|markdown|yaml|cbor --output PATH [--header] [--where COL TEXT] [--exclude COL TEXT] [--glob COL PATTERN] [--replace COL OLD NEW] [--select 1,2] [--int 3] [--geo LON LAT] [--plan PATH]\n";return 0;}
    if(a.size()!=2&&a.size()!=4){std::cerr<<"usage: tritnative program.trit [--root directory]\n";return 2;}
    if(a.size()==4&&a[2]!="--root"){std::cerr<<"expected --root\n";return 2;}
    std::ifstream f(std::filesystem::u8path(a[1]),std::ios::binary);if(!f){std::cerr<<"Cannot open source\n";return 2;}
    std::string s;char c;while(f.get(c)){if(s.size()>=1048576){std::cerr<<"Source too large\n";return 2;}s+=c;}if(f.bad()||s.find('\0')!=std::string::npos){std::cerr<<"Invalid source\n";return 2;}
    if(s.compare(0,3,"\xef\xbb\xbf")==0)s.erase(0,3);
    std::vector<char> output(1048577);size_t needed=0;int rc=tl_run_utf8(s.c_str(),a.size()==4?a[3].c_str():nullptr,output.data(),output.size(),&needed);
    if(rc==0)std::cout.write(output.data(),(std::streamsize)(needed-1));else std::cerr<<output.data()<<"\n";return rc?1:0;
}
#ifdef _WIN32
int wmain(int argc,wchar_t**argv){SetConsoleOutputCP(CP_UTF8);std::vector<std::string>a;for(int i=0;i<argc;i++){int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,argv[i],-1,nullptr,0,nullptr,nullptr);if(n<=0)return 2;std::string s((size_t)n,'\0');if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,argv[i],-1,s.data(),n,nullptr,nullptr))return 2;s.pop_back();a.push_back(s);}return execute(a);}
#else
int main(int argc,char**argv){return execute(std::vector<std::string>(argv,argv+argc));}
#endif

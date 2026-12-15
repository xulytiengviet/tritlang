// SPDX-License-Identifier: GPL-3.0-only
#include "trit_native.h"
#include "cli_color.h"
#include "bytecode_cli.h"
#include "model_cli.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#endif
int stream_cli(const std::vector<std::string>&args);
int execute(std::vector<std::string>a){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    if(a.size()>=2&&tlcvn::option(a[1])=="--color"){
        if(a.size()<3){tlcolor::error(u8"Thiếu chế độ màu");return 2;}
        tlcolor::mode=tlcvn::canonical(a[2],tlcvn::cli);
        if(tlcolor::mode!="auto"&&tlcolor::mode!="always"&&tlcolor::mode!="never"){tlcolor::error(u8"Màu: tuh_dogf/luly/kogy");return 2;}
        a.erase(a.begin()+1,a.begin()+3);
    }
    if(a.size()>=2&&(a[1]=="luzd"||a[1]=="hilf_mas"||a[1]=="bily_zikr"||a[1]=="civq_tra"||a[1]=="jaiz_mas"||a[1]=="thuch_thi"))a[1]=tlcvn::canonical(a[1],tlcvn::cli);
    if(a.size()>=2&&a[1].rfind("--",0)==0)a[1]=tlcvn::option(a[1]);
    if(a.size()==4&&a[1]!="stream")a[2]=tlcvn::option(a[2]);
    if(a.size()==2&&(a[1]=="--help"||a[1]=="-h")){
        const std::string help=u8"TritLang -0+ | CVNSS4.0 | TLBC/1\ntritnative bily_zikr tepf.trit tepf.tlbc\ntritnative civq_tra tepf.tlbc\ntritnative jaiz_mas tepf.tlbc\ntritnative thuch_thi tepf.tlbc [--gocb_tepf thuo_mucr]\ntritnative codegen tepf.tlbc ir|c|cpp|asm|wasm tepf_ra\ntritnative profile tepf.tlbc | trace tepf.tlbc [dong]\ntritnative model tepf.tlm [1,2,3]\ntritnative tepf.trit [--gocb_tepf thuo_mucr]\ntritnative hilf_mas tepf.trit\ntritnative luzd --ciwq zogl|bagz|bagz_tab --wuld tepf --zagr vano_banz|json|geojson|markdown|yaml|cbor --dikj tepf\n  --tiwy_ded --chonr cotf chujg --lojr cotf chujg --maug cotf maug\n  --boz_hoa --thay cotf cus moix --cotf_chonr 1,2 --sob_wyly 3 --toar_dof cihp_dof vis_dof --cikr_banz tepf\n  --maul tuh_dogf|luly|kogy (đặt ngay sau tritnative)\n";
        tlcolor::show(std::cout,help,tlcolor::enabled());return 0;
    }
    if(a.size()>=2&&(a[1]=="compile"||a[1]=="verify"||a[1]=="disasm"||a[1]=="exec"||a[1]=="codegen"||a[1]=="profile"||a[1]=="trace"))return tlbc_cli::execute(a);
    if(a.size()>=2&&a[1]=="model")return tlmodel_cli::execute(a);
    bool show=a.size()==3&&a[1]=="show";
    if(show)a.erase(a.begin()+1);
    if(a.size()>=2&&a[1]=="stream")return stream_cli(std::vector<std::string>(a.begin()+2,a.end()));
    if(a.size()!=2&&a.size()!=4){tlcolor::error("tritnative --troh_jup");return 2;}
    if(a.size()==4&&a[2]!="--root"){tlcolor::error(u8"Cần --gocb_tepf (hoặc --root)");return 2;}
    std::ifstream f(std::filesystem::u8path(a[1]),std::ios::binary);if(!f){tlcolor::error(u8"Không mở được tệp mã");return 2;}
    std::string s;char c;while(f.get(c)){if(s.size()>=1048576){tlcolor::error(u8"Tệp mã quá lớn");return 2;}s+=c;}if(f.bad()||s.find('\0')!=std::string::npos){tlcolor::error(u8"Tệp mã không hợp lệ");return 2;}
    if(s.compare(0,3,"\xef\xbb\xbf")==0)s.erase(0,3);
    if(show){tlcolor::show(std::cout,s,tlcolor::enabled());return std::cout?0:1;}
    std::vector<char> output(1048577);size_t needed=0;int rc=tl_run_utf8(s.c_str(),a.size()==4?a[3].c_str():nullptr,output.data(),output.size(),&needed);
    if(rc==0)std::cout.write(output.data(),(std::streamsize)(needed-1));else tlcolor::error(output.data());return rc?1:0;
}
#ifdef _WIN32
int wmain(int argc,wchar_t**argv){SetConsoleOutputCP(CP_UTF8);std::vector<std::string>a;for(int i=0;i<argc;i++){int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,argv[i],-1,nullptr,0,nullptr,nullptr);if(n<=0)return 2;std::string s((size_t)n,'\0');if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,argv[i],-1,s.data(),n,nullptr,nullptr))return 2;s.pop_back();a.push_back(s);}return execute(a);}
#else
int main(int argc,char**argv){return execute(std::vector<std::string>(argv,argv+argc));}
#endif

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cvnss_aliases.h"
#include <iostream>
#include <string>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif
namespace tlcolor {
inline std::string mode="auto";
inline bool enabled(bool error=false){
 if(mode=="never")return false;
 if(mode=="auto"&&std::getenv("NO_COLOR"))return false;
#ifdef _WIN32
 HANDLE h=GetStdHandle(error?STD_ERROR_HANDLE:STD_OUTPUT_HANDLE);DWORD m=0;
 if(GetConsoleMode(h,&m)){if(!SetConsoleMode(h,m|ENABLE_VIRTUAL_TERMINAL_PROCESSING))return false;return true;}
 return mode=="always";
#else
 return mode=="always"||isatty(error?STDERR_FILENO:STDOUT_FILENO);
#endif
}
inline std::string safe(const std::string&s){std::string o;const char*hex="0123456789ABCDEF";for(unsigned char c:s){if((c<32&&c!='\n'&&c!='\t')||c==127){o+="\\x";o+=hex[c>>4];o+=hex[c&15];}else o+=(char)c;}return o;}
inline void emit(std::ostream&o,const std::string&s,int code,bool use){if(use)o<<"\x1b["<<code<<"m";o<<safe(s);if(use)o<<"\x1b[0m";}
inline void error(const std::string&s){emit(std::cerr,u8"Lỗi: "+s,91,enabled(true));std::cerr<<"\n";}
inline bool alpha(unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
inline bool digit(unsigned char c){return c>='0'&&c<='9';}
inline void show(std::ostream&o,const std::string&s,bool use){
 size_t p=0;
 while(p<s.size()){size_t start=p;unsigned char c=s[p++];
  if(c=='/'&&p<s.size()&&s[p]=='/'){while(p<s.size()&&s[p]!='\n')p++;emit(o,s.substr(start,p-start),97,use);}
  else if(c=='"'){while(p<s.size()){char q=s[p++];if(q=='\\'&&p<s.size())p++;else if(q=='"')break;}
    std::string v=s.substr(start,p-start);bool trits=v.size()>2&&v.back()=='"'&&v.substr(1,v.size()-2).find_first_not_of("-0+")==std::string::npos;
    emit(o,"\"",93,use);if(v.size()>1){bool closed=v.back()=='"';emit(o,v.substr(1,v.size()-1-(closed?1:0)),trits?93:97,use);if(closed)emit(o,"\"",93,use);}}
  else if(alpha(c)){while(p<s.size()&&(alpha(s[p])||digit(s[p])))p++;auto w=s.substr(start,p-start);int k=tlcvn::is_alias(w,tlcvn::dsl)||tlcvn::is_alias(w,tlcvn::cli)?94:tlcvn::is_english(w,tlcvn::dsl)||tlcvn::is_english(w,tlcvn::cli)||w=="trit"||w=="morse"||w=="crt"||w=="json"||w=="geojson"||w=="markdown"||w=="yaml"||w=="cbor"?92:97;emit(o,w,k,use);}
  else if(c<128&&std::string("+-0*/%=!<>;:,.(){}[]@#&|?~^").find((char)c)!=std::string::npos)emit(o,s.substr(start,1),93,use);
  else{while(p<s.size()&&((unsigned char)s[p]&0xc0)==0x80)p++;emit(o,s.substr(start,p-start),97,use);}
 }
}
}

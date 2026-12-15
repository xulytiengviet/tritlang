#include "trit_native.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <cstdint>
#include <stdexcept>
#include <vector>
int main(int argc,char**argv){try{
  if(argc!=2)throw std::runtime_error("fixture path");
  std::ifstream f(argv[1]); std::string line;
  if(!std::getline(f,line))throw std::runtime_error("header");
  int count=0;
  while(std::getline(f,line)){
    std::istringstream s(line);std::string a,b,c,d;
    if(!std::getline(s,a,'\t')||!std::getline(s,b,'\t')||!std::getline(s,c,'\t')||!std::getline(s,d))throw std::runtime_error("columns");
    int id=std::stoi(a), sym=std::stoi(b,nullptr,16);
    if(id!=count||id>26||sym!=(id==26?32:97+id)||c.size()!=3)throw std::runtime_error("domain");
    int8_t w[3]; for(int i=0;i<3;i++){if(c[i]!='-'&&c[i]!='0'&&c[i]!='+')throw std::runtime_error("trit");w[i]=c[i]=='-'?-1:c[i]=='+'?1:0;}
    if(13+9*w[0]+3*w[1]+w[2]!=id)throw std::runtime_error("tryte");
    uint8_t p=0; int32_t x[]={9,3,1};int64_t out=0;
    if(tl_pack_i8(w,3,&p,1)!=0||p!=std::stoi(d,nullptr,16)||tl_dot_packed(&p,1,x,3,&out)!=0||out!=id-13)throw std::runtime_error("packed parity");
    ++count;
  }
  if(count!=27)throw std::runtime_error("missing rows");
  for(int i=0;i<108;i++){int a=i%4,b=i%27;if((81*a+28*b)%108!=i)throw std::runtime_error("CRT");}
  std::cout<<"INTEROP PASS: 27 symbols and 108 CRT residues\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}

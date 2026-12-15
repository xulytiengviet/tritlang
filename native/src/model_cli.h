// SPDX-License-Identifier: GPL-3.0-only
#pragma once
namespace tlmodel_cli{
inline int execute(const std::vector<std::string>&a){try{
 if(a.size()<3||a.size()>4)throw std::runtime_error("model FILE [comma-separated int32 vector]");auto b=tlbc_cli::read(a[2],2*1048576);uint32_t rows=0,cols=0;auto rc=tl_model_shape(b.data(),b.size(),&rows,&cols);if(rc)throw std::runtime_error("Invalid TLM1 model");
 if(a.size()==3){std::cout<<"{\"format\":\"TLM1\",\"rows\":"<<rows<<",\"cols\":"<<cols<<",\"kernel_features\":"<<tl_kernel_features()<<"}\n";return 0;}
 std::vector<int32_t>x;size_t p=0;while(true){auto end=a[3].find(',',p);auto s=a[3].substr(p,end==std::string::npos?end:end-p);size_t used=0;auto v=std::stoll(s,&used);if(used!=s.size()||v<INT32_MIN||v>INT32_MAX||x.size()>=cols)throw std::runtime_error("Invalid activation");x.push_back((int32_t)v);if(end==std::string::npos)break;p=end+1;}
 std::vector<int64_t>y(rows);if(tl_model_infer(b.data(),b.size(),x.data(),x.size(),1,y.data(),y.size()))throw std::runtime_error("Inference failed");std::cout<<"[";for(size_t i=0;i<y.size();i++){if(i)std::cout<<",";std::cout<<y[i];}std::cout<<"]\n";return 0;
 }catch(const std::exception&e){tlcolor::error(e.what());return 1;}}
}

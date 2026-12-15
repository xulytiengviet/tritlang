// SPDX-License-Identifier: GPL-3.0-only
#include "trit_native.h"
#include <chrono>
#include <iostream>
#include <vector>
int main(){
 const size_t n=262144;std::vector<int8_t>w(n);std::vector<int32_t>x(n);for(size_t i=0;i<n;i++){w[i]=(int8_t)(i%3)-1;x[i]=(int32_t)(i%997)-498;}
 std::vector<uint8_t> packed((n+3)/4);if(tl_pack_i8(w.data(),n,packed.data(),packed.size()))return 1;int64_t ref=0;if(tl_dot_i8(w.data(),x.data(),n,&ref))return 1;
 auto time=[&](auto f){auto a=std::chrono::steady_clock::now();for(int i=0;i<40;i++){int64_t y=0;if(f(&y)||y!=ref)return -1.0;}return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count();};
 auto scalar=time([&](int64_t*y){return tl_dot_i8(w.data(),x.data(),n,y);});auto simd=time([&](int64_t*y){return tl_dot_simd(w.data(),x.data(),n,y);});auto p=time([&](int64_t*y){return tl_dot_packed(packed.data(),packed.size(),x.data(),n,y);});
 if(scalar<0||simd<0||p<0)return 1;std::cout<<"{\"weights\":"<<n<<",\"iterations\":40,\"features\":"<<tl_kernel_features()<<",\"scalar_ms\":"<<scalar<<",\"simd_ms\":"<<simd<<",\"packed_ms\":"<<p<<",\"packed_bytes\":"<<packed.size()<<",\"checksum\":"<<ref<<"}\n";return 0;
}

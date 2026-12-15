/* SPDX-License-Identifier: GPL-3.0-only */
#include "trit_native.h"
#if defined(__x86_64__) || defined(_M_X64)
#include <emmintrin.h>
#define TL_SSE2 1
#else
#define TL_SSE2 0
#endif
uint32_t tl_abi_version(void){return 1;}
int tl_dot_i8(const int8_t *w,const int32_t *x,size_t n,int64_t *out){
    if(!out||n>1048576u||(n&&(!w||!x)))return 1;
    int64_t sum=0;
    for(size_t i=0;i<n;i++){if(w[i]==1)sum+=(int64_t)x[i];else if(w[i]==-1)sum-=(int64_t)x[i];else if(w[i]!=0)return 2;}
    *out=sum;return 0;
}
int tl_dense_i8(const int8_t *w,const int32_t *x,size_t rows,size_t cols,int64_t *out){
    if(rows>4096u||cols>1048576u||!rows||!cols||rows>1048576u/cols||!w||!x||!out)return 1;
    for(size_t i=0;i<rows*cols;i++)if(w[i]<-1||w[i]>1)return 2;
    for(size_t i=0;i<rows;i++){int rc=tl_dot_i8(w+i*cols,x,cols,out+i);if(rc)return rc;}return 0;
}

int tl_pack_i8(const int8_t*w,size_t n,uint8_t*p,size_t len){
 if(n>1048576u||len!=(n+3)/4||(n&&(!w||!p)))return 1;
 for(size_t i=0;i<n;i++)if(w[i]<-1||w[i]>1)return 2;
 for(size_t i=0;i<len;i++)p[i]=0;
 for(size_t i=0;i<n;i++)p[i/4]|=(uint8_t)((w[i]+1)<<(2*(i%4)));
 return 0;
}
int tl_dot_packed(const uint8_t*p,size_t len,const int32_t*x,size_t n,int64_t*out){
 if(!out||n>1048576u||len!=(n+3)/4||(n&&(!p||!x)))return 1;
 if(n%4&&p[len-1]>>(2*(n%4)))return 2;
 int64_t sum=0;
 for(size_t i=0;i<n;i++){unsigned t=(p[i/4]>>(2*(i%4)))&3u;if(t==0)sum-=(int64_t)x[i];else if(t==2)sum+=(int64_t)x[i];else if(t==3)return 2;}
 *out=sum;return 0;
}

uint32_t tl_kernel_features(void){return TL_SSE2?1u:0u;}
int tl_dot_simd(const int8_t*w,const int32_t*x,size_t n,int64_t*out){
 if(!out||n>1048576u||(n&&(!w||!x)))return 1;
#if TL_SSE2
 for(size_t i=0;i<n;i++)if(w[i]<-1||w[i]>1)return 2;
 __m128i acc=_mm_setzero_si128();size_t i=0;
 for(;i+4<=n;i+=4){
   __m128i a=_mm_loadu_si128((const __m128i*)(const void*)(x+i));
   __m128i sign=_mm_srai_epi32(a,31),lo=_mm_unpacklo_epi32(a,sign),hi=_mm_unpackhi_epi32(a,sign);
   __m128i pl=_mm_set_epi64x(w[i+1]==1?-1:0,w[i]==1?-1:0),nl=_mm_set_epi64x(w[i+1]==-1?-1:0,w[i]==-1?-1:0);
   __m128i ph=_mm_set_epi64x(w[i+3]==1?-1:0,w[i+2]==1?-1:0),nh=_mm_set_epi64x(w[i+3]==-1?-1:0,w[i+2]==-1?-1:0);
   acc=_mm_add_epi64(acc,_mm_sub_epi64(_mm_and_si128(lo,pl),_mm_and_si128(lo,nl)));
   acc=_mm_add_epi64(acc,_mm_sub_epi64(_mm_and_si128(hi,ph),_mm_and_si128(hi,nh)));
 }
 int64_t lanes[2];_mm_storeu_si128((__m128i*)(void*)lanes,acc);int64_t sum=lanes[0]+lanes[1];
 for(;i<n;i++)sum+=(int64_t)w[i]*x[i];*out=sum;return 0;
#else
 return tl_dot_i8(w,x,n,out);
#endif
}

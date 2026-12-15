/* SPDX-License-Identifier: GPL-3.0-only */
#include "trit_native.h"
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

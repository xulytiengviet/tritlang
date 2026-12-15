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

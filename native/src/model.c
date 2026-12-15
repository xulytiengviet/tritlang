/* SPDX-License-Identifier: GPL-3.0-only */
#include "trit_native.h"
#include <stdlib.h>
#include <string.h>
/* TLM1: magic, rows, cols (u32 LE), row-padded 2-bit trits. */
static uint32_t le32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static int shape(const uint8_t*p,size_t n,uint32_t*r,uint32_t*c){
 if(!p||n<12||memcmp(p,"TLM1",4))return 1;
 uint32_t a=le32(p+4),b=le32(p+8);
 if(!a||!b||a>4096||b>1048576||a>1048576/b)return 1;
 size_t stride=((size_t)b+3)/4;if(n!=12+(size_t)a*stride)return 1;
 for(uint32_t i=0;i<a;i++){const uint8_t*q=p+12+i*stride;
  if(b%4&&q[stride-1]>>(2*(b%4)))return 2;
  for(uint32_t j=0;j<b;j++)if(((q[j/4]>>(2*(j%4)))&3)==3)return 2;
 }
 *r=a;*c=b;return 0;
}
int tl_model_shape(const uint8_t*p,size_t n,uint32_t*rows,uint32_t*cols){if(!rows||!cols)return 1;return shape(p,n,rows,cols);}
int tl_model_infer(const uint8_t*p,size_t n,const int32_t*x,size_t xn,size_t batch,int64_t*out,size_t on){
 uint32_t rows=0,cols=0;int rc=shape(p,n,&rows,&cols);if(rc)return rc;
 if(!batch||batch>1024||!x||!out||batch>1048576u/cols||batch>1048576u/rows||batch>16777216u/((size_t)rows*cols)||xn!=batch*cols||on!=batch*rows)return 1;
 int8_t*w=(int8_t*)malloc(cols);if(!w)return 3;size_t stride=((size_t)cols+3)/4;
 for(uint32_t r=0;r<rows;r++){const uint8_t*q=p+12+r*stride;for(uint32_t c=0;c<cols;c++)w[c]=(int8_t)(((q[c/4]>>(2*(c%4)))&3)-1);
  for(size_t b=0;b<batch;b++){rc=tl_dot_simd(w,x+b*cols,cols,out+b*rows+r);if(rc){free(w);return rc;}}
 }free(w);return 0;
}

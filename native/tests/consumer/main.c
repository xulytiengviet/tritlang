#include <trit_native.h>
#include <string.h>
int main(void){char out[128];size_t n=0;if(tl_abi_version()!=TL_ABI_VERSION)return 1;if(tl_run_utf8("xadb 40+2;",0,out,sizeof(out),&n))return 2;return strcmp(out,"42\n")!=0;}

#include "modfx.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define N (44100*8)
static float l[N],r[N],a[N],b[N];
int main(int argc,char**argv){
 assert(argc==4);FILE*f=fopen(argv[1],"rb");assert(f&&fread(l,4,N,f)==N&&fread(r,4,N,f)==N);fclose(f);
 unsigned variant=atoi(argv[2]);r36_phaser p;r36_ring q;
 if(variant<2)assert(r36_phaser_init(&p,44100,variant?6:4,.42f,.8f,.3f,.5f));
 else{float hz[3]={24,180,880};assert(variant<5&&r36_ring_init(&q,44100,hz[variant-2],0,.25f,.6f));}
 for(unsigned i=0;i<N;){unsigned m=N-i<256?N-i:256;if(variant<2)r36_phaser_process(&p,l+i,r+i,a+i,b+i,m);else r36_ring_process(&q,l+i,r+i,a+i,b+i,m);i+=m;}
 for(unsigned i=0;i<N;i++)assert(isfinite(a[i])&&isfinite(b[i]));
 f=fopen(argv[3],"wb");assert(f&&fwrite(a,4,N,f)==N&&fwrite(b,4,N,f)==N);fclose(f);return 0;
}

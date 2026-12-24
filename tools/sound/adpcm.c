// IMA ADPCM, 4 bits a sample. enc() returns the running state so a block can start with it
#include <stdint.h>
static const int ST[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int IX[8]={-1,-1,-1,-1,2,4,6,8};
void enc(const int16_t *in,int n,uint8_t *out,int *pred,int *idx){
  int p=*pred,i=*idx; for(int k=0;k<n;k++){ int s=ST[i],d=in[k]-p,c=0; if(d<0){c=8;d=-d;} int v=s>>3; if(d>=s){c|=4;d-=s;v+=s;} if(d>=s>>1){c|=2;d-=s>>1;v+=s>>1;} if(d>=s>>2){c|=1;v+=s>>2;} p+=c&8?-v:v; if(p>32767)p=32767; if(p<-32768)p=-32768; i+=IX[c&7]; if(i<0)i=0; if(i>88)i=88; if(k&1) out[k>>1]|=c<<4; else out[k>>1]=c; } *pred=p;*idx=i; }

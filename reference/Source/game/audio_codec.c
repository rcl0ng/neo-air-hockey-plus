/* Original small greedy encoders matching the YM2610's ADPCM formats.
 * Format references: NeoGeo Development Wiki ADPCM codecs; FBNeo fm/ymdeltat.
 */
#include <stdint.h>
#include <stdlib.h>
static const int steps[49]={16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552};
static const int adj[8]={-1,-1,-1,-1,2,5,7,9};
static const int mult[8]={57,57,57,57,77,102,128,153};
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
void encode(const int16_t *pcm,uint8_t *out,int n,int mode){
 int acc=0,step=mode?127:0;
 for(int i=0;i<n;i++){
  int target=mode?pcm[i]:pcm[i]/16,best=0,bestv=0,err=2147483647;
  /* Search all legal next values, including accumulator wrap for ADPCM-A. */
  for(int k=0;k<16;k++){
   int d=((2*(k&7)+1)*(mode?step:steps[step]))/8;
   int v=acc+((k&8)?-d:d);
   if(mode)v=clamp(v,-32768,32767);else{v&=4095;if(v&2048)v-=4096;}
   int e=abs(target-v);if(e<err){err=e;best=k;bestv=v;}
  }
  acc=bestv;
  if(mode)step=clamp(step*mult[best&7]/64,127,24576);
  else step=clamp(step+adj[best&7],0,48);
  if(i&1)out[i/2]|=best;else out[i/2]=best<<4;
 }
}
void decode(const uint8_t *in,int16_t *out,int n,int mode){
 int acc=0,step=mode?127:0;
 for(int i=0;i<n;i++){
  int k=(in[i/2]>>((i&1)?0:4))&15;
  int d=((2*(k&7)+1)*(mode?step:steps[step]))/8;
  acc+=(k&8)?-d:d;
  if(mode){acc=clamp(acc,-32768,32767);step=clamp(step*mult[k&7]/64,127,24576);out[i]=acc;}
  else{acc&=4095;if(acc&2048)acc-=4096;step=clamp(step+adj[k&7],0,48);out[i]=acc*16;}
 }
}

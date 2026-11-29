/* YM2610 ADPCM-B, 22.05 kHz. Decode alternating nibbles into a small
   buffer. Keep the predictor across blocks and reset it at the loop point. */
#include "generated/music_lengths.h"
extern const unsigned char menu_adpcm[],loss_adpcm[];
typedef struct {
 int sample,acc,step,index,count,half;
 int16_t pcm[256];
} MusicStream;
static MusicStream menu_stream,loss_stream;
static void fill_stream(MusicStream *s,const unsigned char *data,int length){
 static const int scale[8]={57,57,57,57,77,102,128,153};
 if(s->sample==length)s->sample=0;
 if(!s->sample){s->acc=0;s->step=127;}
 s->index=0;s->count=clamp(length-s->sample,0,256);
 for(int i=0;i<s->count;i++){
  int pos=s->sample++;
  int k=(data[pos/2]>>(pos%2?0:4))&15;
  int delta=(2*(k&7)+1)*s->step/8;
  s->acc=clamp(s->acc+((k&8)?-delta:delta),-32768,32767);
  s->step=clamp(s->step*scale[k&7]/64,127,24576);
  s->pcm[i]=(int16_t)s->acc;
 }
}
static int stream_sample(MusicStream *s,const unsigned char *data,int length){
 if(s->index==s->count)fill_stream(s,data,length);
 int value=s->pcm[s->index];
 if(++s->half==2){s->half=0;s->index++;}
 return value;
}
static void prime_stream(MusicStream *s,const unsigned char *data,int length){
 memset(s,0,sizeof(*s));fill_stream(s,data,length);
}

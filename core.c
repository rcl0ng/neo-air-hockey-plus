/* Neo-Air-Hockey Plus: contentless HD libretro edition. Original project code MIT. */
#include "libretro.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "generated/assets.h"
#include "generated/simulation.h"
#define WIDTH 1920
#define HEIGHT 1080
#define FPS 60.0
#define GAME_VERSION "0.42"
#define IR_DEVICE RETRO_DEVICE_SUBCLASS(RETRO_DEVICE_JOYPAD,20)
#define MAX_PROFILES 32
#define KEY(b) (1u<<(b))
#define CONFIRM (KEY(RETRO_DEVICE_ID_JOYPAD_B)|KEY(RETRO_DEVICE_ID_JOYPAD_START))
#define BACK KEY(RETRO_DEVICE_ID_JOYPAD_A)
#define INK 0xfffff1d0u
#define GOLD 0xffffd480u
#define MUTED 0xffb8d1c4u
#define CYAN 0xff88edc6u
#define BG 0xff082c2bu
static retro_environment_t environment;
static retro_video_refresh_t video;
static retro_audio_sample_t audio;
static retro_audio_sample_batch_t audio_batch;
static retro_input_poll_t input_poll;
static retro_input_state_t input_state;
static unsigned devices[2]={IR_DEVICE,IR_DEVICE};
static uint32_t pixels[WIDTH*HEIGHT];
static char save_path[4096];
static int save_ok=1;
static const char *color_names[]={"PINK","GREEN","BLUE","ORANGE","SILVER","GOLD","PURPLE","RED","YELLOW"};
static const uint32_t colors[]={0xfff45ea7,0xff29c278,0xff308ef1,0xfff58f35,0xffb4c4d2,0xffe0b541,0xffa666e8,0xffe54754,0xfff5dd3c};
typedef struct {uint32_t played,wins,losses,goals_for,goals_against,streak,best;} Stats;
typedef struct {char name[11];uint8_t color;Stats stats[2];} Profile;
typedef struct {uint32_t magic,version,count,music,sfx;uint64_t next_match,finalized;Profile profiles[MAX_PROFILES];uint32_t head[MAX_PROFILES][MAX_PROFILES];uint32_t checksum;} LegacyDatabase;
typedef struct {uint32_t magic,version,count,music,sfx,profile_epoch;uint64_t next_match,finalized;Profile profiles[MAX_PROFILES];uint32_t head[MAX_PROFILES][MAX_PROFILES];Stats solo[MAX_PROFILES][3];uint32_t checksum;} Database;
typedef char legacy_database_size_must_be_6320[(sizeof(LegacyDatabase)==6320)?1:-1];
typedef char database_size_must_be_9008[(sizeof(Database)==9008)?1:-1];
static Database db;
enum {TITLE,MODE,PROFILE,COLOR,KEYBOARD,MATCH,PAUSE,RESULTS,RECORDS,AUDIO,CONFIRMATION,STATS_PICKER,DELETE_CONFIRM,DIFFICULTY,SIDE,CREDITS};
static const char *difficulty_names[]={"EASY","MEDIUM","HARD"};
typedef struct {
 uint32_t magic,version;int screen,cursor,mode,player,profile[2],color[2],profile_cursor[2];
 int record_opponent,confirm_action,record_profile,record_mode,return_screen;
 int keyboard_pos,caps,name_len;char name[11];char notice[96];
 unsigned old_buttons[2];int repeat[2],last_dir[2];
 uint64_t match_id;double music_pos,cue_pos,hit_pos,audio_fraction;
 int music_on,cue,hit,hit_level,frame,completed;
 int cpu_difficulty,record_difficulty;
} App;
static App app;
static unsigned solo_side;
static int side_for_player(int player){return app.mode ? player : player ^ (int)solo_side;}
static LegacyDatabase legacy_source;
static int legacy_pending=0,db_writable=1;
static int delete_hold_frames=0,delete_hold_port=-1,delete_released=0;
typedef struct {
 uint32_t magic,version;int screen,cursor,mode,player,profile[2],color[2],profile_cursor[2];
 int record_opponent,confirm_action,record_profile,record_mode,return_screen;
 int keyboard_pos,caps,name_len;char name[11];char notice[96];
 unsigned old_buttons[2];int repeat[2],last_dir[2];
 uint64_t match_id;double music_pos,cue_pos,hit_pos,audio_fraction;
 int music_on,cue,hit,hit_level,frame,completed;
} LegacyApp;

static uint32_t hash_bytes(const void *p,size_t n){const uint8_t *a=p;uint32_t h=2166136261u;while(n--)h=(h^*a++)*16777619u;return h;}
static void db_defaults(void){memset(&db,0,sizeof(db));db.magic=0x4e414850;db.version=2;db.music=75;db.sfx=85;db.next_match=1;}
static int write_bytes(const char *path,const void *bytes,size_t size){FILE *f=fopen(path,"wb");if(!f)return 0;int ok=fwrite(bytes,1,size,f)==size;if(fclose(f))ok=0;return ok;}
static void load_database(void){
 const char *dir=NULL;save_path[0]=0;legacy_pending=0;db_writable=1;save_ok=1;db_defaults();
 if(environment)environment(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY,&dir);
 if(!dir || !*dir){save_ok=0;return;}
 snprintf(save_path,sizeof(save_path),"%s/neoairhockey-plus-profiles.dat",dir);
 FILE *f=fopen(save_path,"rb");if(!f)return;uint32_t header[2];
 int ok=fread(header,1,sizeof(header),f)==sizeof(header);rewind(f);
 if(ok && header[0]==db.magic && header[1]==1){
  LegacyDatabase old;ok=fread(&old,1,sizeof(old),f)==sizeof(old);
  if(ok && old.count<=MAX_PROFILES && old.music<=100 && old.sfx<=100 && old.checksum==hash_bytes(&old,offsetof(LegacyDatabase,checksum))){
   db.count=old.count;db.music=old.music;db.sfx=old.sfx;db.next_match=old.next_match;db.finalized=old.finalized;
   memcpy(db.profiles,old.profiles,sizeof(db.profiles));memcpy(db.head,old.head,sizeof(db.head));
   for(unsigned i=0;i<db.count;i++)db.solo[i][0]=old.profiles[i].stats[0];
   legacy_source=old;legacy_pending=1;
  }else ok=0;
 }else if(ok && header[0]==db.magic && header[1]==2){
  Database candidate;ok=fread(&candidate,1,sizeof(candidate),f)==sizeof(candidate);
  if(ok && candidate.count<=MAX_PROFILES && candidate.music<=100 && candidate.sfx<=100 && candidate.checksum==hash_bytes(&candidate,offsetof(Database,checksum)))db=candidate;else ok=0;
 }else ok=0;
 fclose(f);
 if(ok)for(unsigned i=0;i<db.count;i++)if(!memchr(db.profiles[i].name,0,11)||db.profiles[i].color>8)ok=0;
 if(!ok){db_defaults();save_ok=0;db_writable=0;}
}
static void save_database(void){
 if(!save_path[0] || !db_writable){save_ok=0;return;}
 if(legacy_pending){char backup[4160];snprintf(backup,sizeof(backup),"%s.v02.bak",save_path);FILE *existing=fopen(backup,"rb");if(existing)fclose(existing);else if(!write_bytes(backup,&legacy_source,sizeof(legacy_source))){save_ok=0;return;}legacy_pending=0;}
 char temporary[4160];snprintf(temporary,sizeof(temporary),"%s.tmp",save_path);
 db.checksum=hash_bytes(&db,offsetof(Database,checksum));
 if(!write_bytes(temporary,&db,sizeof(db))){save_ok=0;return;}
#ifdef _WIN32
 save_ok=MoveFileExA(temporary,save_path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
 save_ok=rename(temporary,save_path)==0;
#endif
}
static void track_puck(int p){
 int level=clamp(app.cpu_difficulty,0,2);if(!level){ai_think(p);return;}if(g.human[p])return;
 int px,py,incoming,eta=0,lo=p?167:27,hi=p?293:153,home=p?270:50;u32 r;
 if(g.hold){g.ai_x[p]=(g.serve==p && g.serve_age>=35)?(p?241:79):(p?275:45);g.ai_y[p]=clamp(g.y>>8,TY+MR,BY-MR);g.ai_speed[p]=level==1?4:5;g.ai_wait[p]=0;return;}
 if(g.ai_wait[p]>0){g.ai_wait[p]--;return;}
 r=ai_random();g.ai_wait[p]=level==1?9+(r%8):7+(r%6);
 g.ai_error[p]=level==1?(int)((r>>8)%29)-14:(int)((r>>8)%21)-10;
 g.ai_speed[p]=level==1?3+((r>>16)%3):4+((r>>16)&1);
 if((r&(level==1?0x700000:0xf00000))==0)g.ai_wait[p]+=level==1?9:8;
 px=g.x>>8;py=g.y>>8;incoming=(p && g.vx>Q/2)||(!p && g.vx<-Q/2);
 if(incoming){eta=clamp((home*Q-g.x)/g.vx,0,level==1?21:24);py+=(g.vy*eta)>>8;
  if(r&(level==1?3:7))for(int bank=0;bank<1;bank++){if(py<TY+PR)py=2*(TY+PR)-py;else if(py>BY-PR)py=2*(BY-PR)-py;else break;}
 }
 g.ai_x[p]=home;if(!incoming && ((p && px>=160)||(!p && px<160)))g.ai_x[p]=clamp(px+(p?14:-14),lo,hi);
 g.ai_y[p]=clamp(py+g.ai_error[p],TY+MR,BY-MR);
}
/* On a lateral rally, cross the puck's path with the mallet. */
static void cpu_think(int p){
 track_puck(p);
 if(g.human[p] || g.hold || ab(g.vx)>Q || (g.x>=160*Q)!=p)return;
 int lead=clamp(ab(g.mx[p]-(g.x>>8))/g.ai_speed[p],1,12);
 int y=(g.y+lead*g.vy)>>8;
 if(y<TY+PR)y=2*(TY+PR)-y;
 if(y>BY-PR)y=2*(BY-PR)-y;
 g.ai_y[p]=clamp(y,TY+MR,BY-MR);
 g.ai_x[p]=clamp((g.x>>8)+(p?-MR:MR),p?167:27,p?293:153);
}
static const char *player_name(int p){int id=app.profile[p];return !p || app.mode ? (id>=0 && id<(int)db.count?db.profiles[id].name:p?"GUEST 2":"GUEST 1") : "CPU";}
#include "music_stream.h"
static int confetti_age;
static int solo_loss(void){return !app.mode && !g.human[g.scorer];}
static void sound(int n){
 if(n==0x40){app.music_on=1;app.music_pos=0;app.cue=0;}
 else if(n==0x41){app.music_on=0;app.cue=0;}
 else if(n==0x42 || n==0x43){app.music_on=0;app.cue=n==0x42?1:2;app.cue_pos=0;}
 else if(n>=0x20 && n<=0x27){app.hit=(n<0x23)?1:2;app.hit_level=n&7;app.hit_pos=0;}
}
static int sample_at(const int16_t *pcm,int count,double pos,int loop){
 int i=(int)pos;if(loop)i%=count;else if(i>=count)return 0;
 int j=i+1;if(j>=count)j=loop?0:i;double frac=pos-floor(pos);return (int)(pcm[i]*(1-frac)+pcm[j]*frac);
}
static void mix_audio(void){
 int16_t out[1600];app.audio_fraction+=44100.0/FPS;int count=(int)app.audio_fraction;app.audio_fraction-=count;
 int paused=app.screen==PAUSE || app.screen==CONFIRMATION || (app.screen==AUDIO && app.return_screen==PAUSE);
 for(int i=0;i<count;i++){
  double v=0;
  if(app.screen!=MATCH && !(app.screen==RESULTS && app.cue)){
   v=stream_sample(&menu_stream,menu_adpcm,MENU_SAMPLES)*.30*db.music/100.0;
  }else if(!paused){
   if(app.screen==MATCH && app.music_on){v+=sample_at(audio_music,AUDIO_MUSIC_COUNT,app.music_pos,1)*0.30*db.music/100.0;app.music_pos+=AUDIO_MUSIC_RATE/44100.0;if(app.music_pos>=AUDIO_MUSIC_COUNT)app.music_pos-=AUDIO_MUSIC_COUNT;}
   if(app.cue==2 && solo_loss()){
    v+=stream_sample(&loss_stream,loss_adpcm,LOSS_SAMPLES)*.70*db.music/100.0;
    app.cue_pos+=0.5;
    if(app.cue_pos>=LOSS_SAMPLES)app.cue=0;
   }else if(app.cue){const int16_t *p=app.cue==1?audio_start:audio_win;int n=app.cue==1?AUDIO_START_COUNT:AUDIO_WIN_COUNT;
    v+=sample_at(p,n,app.cue_pos,0)*.70*(app.cue==2?db.music:db.sfx)/100.0;app.cue_pos+=AUDIO_START_RATE/44100.0;if(app.cue_pos>=n)app.cue=0;}
   if(app.hit){const int16_t *p=app.hit==1?audio_hit_soft:audio_hit;int n=app.hit==1?AUDIO_HIT_SOFT_COUNT:AUDIO_HIT_COUNT;
    double gain=pow(10.0,-(14-2*app.hit_level)*.75/20.0);
    v+=sample_at(p,n,app.hit_pos,0)*gain*.65*db.sfx/100.0;app.hit_pos+=AUDIO_HIT_RATE/44100.0;if(app.hit_pos>=n)app.hit=0;}
  }
  int s=clamp((int)v,-32768,32767);out[i*2]=out[i*2+1]=(int16_t)s;
 }
 if(audio_batch)audio_batch(out,count);else if(audio)for(int i=0;i<count;i++)audio(out[i*2],out[i*2+1]);
}
static void rect(int x,int y,int w,int h,uint32_t c){int l=clamp(x,0,WIDTH),r=clamp(x+w,0,WIDTH),t=clamp(y,0,HEIGHT),b=clamp(y+h,0,HEIGHT);for(int yy=t;yy<b;yy++){uint32_t *p=pixels+yy*WIDTH+l;for(int xx=l;xx<r;xx++)*p++=c;}}
static uint32_t tint(uint32_t c,int delta){int r=clamp((int)((c>>16)&255)+delta,0,255),g=clamp((int)((c>>8)&255)+delta,0,255),b=clamp((int)(c&255)+delta,0,255);return 0xff000000|(r<<16)|(g<<8)|b;}
/* Reusable sculpted metal frame. Every panel is native, including selection. */
static void panel(int x,int y,int w,int h,uint32_t c){
 int selected=c==0xff214b66u || c==0xff136d50u;uint32_t body=selected?0xff0b694du:0xff082c2bu;
 for(int yy=0;yy<h;yy++){
  int corner=yy<8?8-yy:yy>=h-8?yy-(h-9):0;
  uint32_t metal=yy<h/2?tint(0xffeac578,30-yy*45/(h?h:1)):tint(0xff9c6927,(yy-h/2)*60/(h?h:1));
  rect(x+corner,y+yy,w-2*corner,1,metal);
  if(yy>=3 && yy<h-3){int off=corner+3;int bright=selected?12-abs(yy-h/3)*18/(h?h:1):4-yy*8/(h?h:1);rect(x+off,y+yy,w-2*off,1,tint(body,bright));}
 }
 if(w>80 && h>35){rect(x+15,y+5,w-30,1,0xff5b704e);rect(x+15,y+h-6,w-30,1,0xff503c1c);}
 if(selected){rect(x+14,y+3,w-28,2,0xffffeead);rect(x+14,y+h-5,w-28,2,0xffc8993c);}
}
static uint32_t blend(uint32_t base,uint32_t c,unsigned a){unsigned inv=255-a;return 0xff000000|(((((base>>16)&255)*inv+((c>>16)&255)*a)/255)<<16)|(((((base>>8)&255)*inv+((c>>8)&255)*a)/255)<<8)|(((base&255)*inv+(c&255)*a)/255);}
static int text_width(const char *s,int font){int w=0;for(;*s;s++){unsigned c=(unsigned char)*s;if(c>=32 && c<127)w+=fonts[font].advance[c-32];}return w;}
static void label(int x,int y,const char *s,int font,uint32_t color){
 const Font *f=&fonts[font];for(;*s;s++){unsigned c=(unsigned char)*s;if(c<32||c>126)continue;int idx=c-32;
  for(int yy=0;yy<f->h;yy++){if(y+yy<0||y+yy>=HEIGHT)continue;const uint8_t *src=f->pixels+yy*(f->w*95)+idx*f->w;
   for(int xx=0;xx<f->w;xx++)if(src[xx] && x+xx>=0 && x+xx<WIDTH){uint32_t *dst=pixels+(y+yy)*WIDTH+x+xx;uint32_t face=color;
    if(color==GOLD){int band=yy*100/(f->size?f->size:1);face=band<30?0xfffff7d9:band<57?0xffffdb87:band<68?0xffb88332:0xffffe0a0;}
    *dst=blend(*dst,face,src[xx]);}}
  x+=f->advance[idx];
 }
}
static void center(int x,int y,const char *s,int font,uint32_t c){label(x-text_width(s,font)/2,y,s,font,c);}
static void art(int x,int y,const unsigned char *src,int w,int h,int shade){
 for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){
  if(x+xx<0||x+xx>=WIDTH||y+yy<0||y+yy>=HEIGHT)continue;
  const uint8_t *s=src+(yy*w+xx)*4;if(!s[3])continue;
  int r=s[0],g=s[1],b=s[2];if(shade>0){r+=(255-r)*shade/100;g+=(255-g)*shade/100;b+=(255-b)*shade/100;}else if(shade<0){r=r*(100+shade)/100;g=g*(100+shade)/100;b=b*(100+shade)/100;}
  uint32_t *dst=pixels+(y+yy)*WIDTH+x+xx;*dst=blend(*dst,0xff000000|(r<<16)|(g<<8)|b,s[3]);
 }
}
static void gold_center(int x,int y,const char *s,int font){int left=x-text_width(s,font)/2;label(left+2,y+3,s,font,0xff180c02);label(left,y,s,font,GOLD);}
static void sparkle(int x,int y,int size,uint32_t color){rect(x-size,y,size*2+1,1,color);rect(x,y-size,1,size*2+1,color);rect(x-1,y-1,3,3,INK);}
static void menu_trim(void){
 int bright=150+(int)(35*sin(app.frame/35.0));uint32_t c=0xff000000|(bright<<16)|((bright-20)<<8)|(bright/2);
 sparkle(130,180,7,c);sparkle(1790,180,7,c);sparkle(130,865,6,GOLD);sparkle(1790,865,6,GOLD);
}
static void footer(const char *s){panel(236,1012,1448,50,BG);center(960,1019,s,0,MUTED);if(!save_ok)label(32,1053,"PROFILE SAVE UNAVAILABLE - CHECK SAVE FOLDER",0,0xffffaf72);}
static void heading(const char *s,const char *sub){
 int font=text_width(s,4)>1250?3:4;panel(284,48,1352,106,BG);gold_center(960,font==4?55:67,s,font);
 rect(620,29,680,1,0xffb18b49);center(960,6,"A R C A D E   R O Y A L E",0,GOLD);
 if(sub)center(960,168,sub,1,MUTED);
}
static void option(int x,int y,int w,const char *s,int selected){
 panel(x,y,w,67,selected?0xff136d50:BG);
 if(selected && w>300){rect(x-24,y+31,14,3,GOLD);rect(x+w+10,y+31,14,3,GOLD);sparkle(x+w-18,y+12,5,GOLD);}
 if(selected)gold_center(x+w/2,y+10,s,2);else {center(x+w/2+1,y+12,s,2,0xff061510);center(x+w/2,y+10,s,2,INK);}
}
static void score_digit(int center_x,int y,int value){art(center_x-36,y,score_art[clamp(value,0,9)],72,96,0);}
static void score_pair(int center_x,int y){score_digit(center_x-80,y,g.score[0]);score_digit(center_x+80,y,g.score[1]);rect(center_x-12,y+44,24,5,GOLD);}
static void notice(const char *s){snprintf(app.notice,sizeof(app.notice),"%s",s);}
static void go(int screen){app.screen=screen;app.cursor=0;app.notice[0]=0;delete_hold_frames=0;delete_hold_port=-1;delete_released=0;}
static void profile_step(void){app.screen=PROFILE;app.cursor=clamp(app.profile_cursor[app.player],0,db.count+1);app.notice[0]=0;}
static void open_records(int id,int origin){app.record_profile=id;app.record_mode=origin==PROFILE?app.mode:1;app.record_difficulty=clamp(app.cpu_difficulty,0,2);app.record_opponent=db.count>1?(id+1)%db.count:-1;app.return_screen=origin;go(RECORDS);}
static void leave_records(void){if(app.return_screen==STATS_PICKER){int id=app.record_profile;go(STATS_PICKER);app.cursor=clamp(id,0,db.count?db.count-1:0);}else profile_step();}
static void delete_profile(void){
 int id=app.record_profile;if(id<0 || id>=(int)db.count)return;
 save_database();if(!save_ok){go(RECORDS);notice("COULD NOT SAVE / PROFILE KEPT");return;}
 Database before=db;char backup[4160];snprintf(backup,sizeof(backup),"%s.before-delete.bak",save_path);
 if(!write_bytes(backup,&before,sizeof(before))){go(RECORDS);notice("BACKUP FAILED / PROFILE KEPT");return;}
 unsigned remaining=db.count-1;
 for(unsigned i=id;i<remaining;i++){db.profiles[i]=before.profiles[i+1];memcpy(db.solo[i],before.solo[i+1],sizeof(db.solo[i]));}
 memset(&db.profiles[remaining],0,sizeof(Profile));memset(db.solo[remaining],0,sizeof(db.solo[remaining]));memset(db.head,0,sizeof(db.head));
 for(unsigned i=0;i<remaining;i++)for(unsigned j=0;j<remaining;j++)db.head[i][j]=before.head[i+(i>=(unsigned)id)][j+(j>=(unsigned)id)];
 db.count=remaining;db.profile_epoch++;save_database();
 if(!save_ok){db=before;go(RECORDS);notice("COULD NOT SAVE / PROFILE KEPT");return;}
 for(int p=0;p<2;p++){if(app.profile[p]==id)app.profile[p]=-1;else if(app.profile[p]>id)app.profile[p]--;if(app.profile_cursor[p]==id+1)app.profile_cursor[p]=0;else if(app.profile_cursor[p]>id+1)app.profile_cursor[p]--;}
 if(app.return_screen==STATS_PICKER){go(STATS_PICKER);app.cursor=clamp(id,0,remaining?remaining-1:0);}else profile_step();
 notice("PROFILE DELETED / OTHER PLAYERS' TOTALS KEPT");
}
static void update_stats(Stats *s,int p){s->played++;s->goals_for+=g.score[p];s->goals_against+=g.score[p^1];if(g.scorer==p){s->wins++;s->streak++;if(s->streak>s->best)s->best=s->streak;}else{s->losses++;s->streak=0;}}
static void start_match(void){
 app.match_id=db.next_match++;save_database();app.completed=0;app.screen=MATCH;app.cursor=0;g.seed=77;begin(app.mode);g.human[0]=app.mode || !solo_side;g.human[1]=app.mode || solo_side;app.old_buttons[0]=app.old_buttons[1]=0;
}
static void finish_stats(void){
 if(app.completed)return;app.completed=1;
 if(app.match_id<=db.finalized)return;
 db.finalized=app.match_id;
 for(int p=0;p<(app.mode?2:1);p++)if(app.profile[p]>=0){update_stats(&db.profiles[app.profile[p]].stats[app.mode],side_for_player(p));if(!app.mode)update_stats(&db.solo[app.profile[p]][clamp(app.cpu_difficulty,0,2)],side_for_player(p));}
 if(app.mode && app.profile[0]>=0 && app.profile[1]>=0)db.head[app.profile[g.scorer]][app.profile[g.scorer^1]]++;
 save_database();
}
static unsigned buttons[2],edges[2];
static int direction(int p){
 unsigned b=buttons[p];int dir=(b&KEY(RETRO_DEVICE_ID_JOYPAD_UP))?1:(b&KEY(RETRO_DEVICE_ID_JOYPAD_DOWN))?2:(b&KEY(RETRO_DEVICE_ID_JOYPAD_LEFT))?3:(b&KEY(RETRO_DEVICE_ID_JOYPAD_RIGHT))?4:0;
 if(!dir){app.repeat[p]=0;app.last_dir[p]=0;return 0;}
 if(dir!=app.last_dir[p]){app.last_dir[p]=dir;app.repeat[p]=0;return dir;}
 app.repeat[p]++;return app.repeat[p]>=20 && app.repeat[p]%5==0?dir:0;
}
static void poll_inputs(void){
 if(input_poll)input_poll();for(int p=0;p<2;p++){
  buttons[p]=0;if(input_state && devices[p]!=RETRO_DEVICE_NONE)for(int b=0;b<16;b++)if(input_state(p,RETRO_DEVICE_JOYPAD,0,b))buttons[p]|=KEY(b);
  edges[p]=buttons[p]&~app.old_buttons[p];app.old_buttons[p]=buttons[p];
  int side=side_for_player(p);
  pad_input[side]=((buttons[p]&KEY(RETRO_DEVICE_ID_JOYPAD_UP))?1:0)|((buttons[p]&KEY(RETRO_DEVICE_ID_JOYPAD_DOWN))?2:0)|((buttons[p]&KEY(RETRO_DEVICE_ID_JOYPAD_LEFT))?4:0)|((buttons[p]&KEY(RETRO_DEVICE_ID_JOYPAD_RIGHT))?8:0);
  aim_input[side][2]=0;
  if(devices[p]==IR_DEVICE && input_state){int x=input_state(p,RETRO_DEVICE_ANALOG,RETRO_DEVICE_INDEX_ANALOG_LEFT,RETRO_DEVICE_ID_ANALOG_X),y=input_state(p,RETRO_DEVICE_ANALOG,RETRO_DEVICE_INDEX_ANALOG_LEFT,RETRO_DEVICE_ID_ANALOG_Y);aim_input[side][0]=(uint16_t)(x+32768);aim_input[side][1]=(uint16_t)(y+32768);aim_input[side][2]=0x4e41;}
  else if(devices[p]==RETRO_DEVICE_MOUSE && input_state){int x=(g.aim_valid[side]?g.aim_x[side]:g.mx[side])+input_state(p,RETRO_DEVICE_MOUSE,0,RETRO_DEVICE_ID_MOUSE_X);int y=(g.aim_valid[side]?g.aim_y[side]:g.my[side])+input_state(p,RETRO_DEVICE_MOUSE,0,RETRO_DEVICE_ID_MOUSE_Y);int lo=side?167:27;aim_input[side][0]=(uint16_t)((clamp(x,lo,lo+126)-lo)*65535/126);aim_input[side][1]=(uint16_t)((clamp(y,55,181)-55)*65535/126);aim_input[side][2]=0x4e41;if(input_state(p,RETRO_DEVICE_MOUSE,0,RETRO_DEVICE_ID_MOUSE_LEFT))edges[p]|=CONFIRM;if(input_state(p,RETRO_DEVICE_MOUSE,0,RETRO_DEVICE_ID_MOUSE_RIGHT))edges[p]|=BACK;}
 }
}
static const char *bottom_message(void);
static void simulation_step(void){
 g.ticks++;if(g.flash>0)g.flash--;for(int p=0;p<2;p++)sample_aim(p);
 if(g.phase==4){move_mallets(0);if(--g.notice<=0){g.phase=1;serve(side_for_player(0),1);sound(0x40);}return;}
 if(g.phase==3){move_mallets(1);if(--g.splash<=0){if(g.score[g.scorer]>=7){g.phase=2;g.notice=476;prime_stream(&loss_stream,loss_adpcm,LOSS_SAMPLES);confetti_age=0;sound(0x43);finish_stats();go(RESULTS);}else{g.phase=1;serve(1-g.scorer,2);}}return;}
 if(g.phase==2)return;
 physics();bottom_message();if(g.phase==1){if(g.notice>0)g.notice--;if(g.match_notice>0 && g.hud_message==11)g.match_notice--;}
}
static const char *bottom_message(void){
 int owner=g.hold?g.serve:g.owner;g.hud_message=0;g.countdown=0;
 if(g.phase==4)return "GET READY / FIRST TO SEVEN";
 if(g.phase==3)return "MALLETS HOME / NEXT SERVE READY";
 if(g.kind==3 && g.notice>0)return g.serve?"7-SECOND FOUL / RIGHT SIDE SERVES":"7-SECOND FOUL / LEFT SIDE SERVES";
 if(g.kind==6 && g.notice>0)return g.serve?"PUCK RETURN / RIGHT SIDE SERVES":"PUCK RETURN / LEFT SIDE SERVES";
 if(g.phase==1 && g.poss>=180)g.countdown=clamp((420-g.poss+59)/60,1,4);
 if(g.hold)return g.serve?"RIGHT SIDE SERVE / HIT THE PUCK":"LEFT SIDE SERVE / HIT THE PUCK";
 if(g.poss>=180)return owner?"RIGHT SIDE / CLEAR YOUR HALF!":"LEFT SIDE / CLEAR YOUR HALF!";
 if(g.score[0]==6 && g.score[1]==6)return "6-6 / NEXT GOAL WINS!";
 if(g.score[0]==6)return "LEFT SIDE / GAME POINT!";
 if(g.score[1]==6)return "RIGHT SIDE / GAME POINT!";
 if(g.match_notice>0){g.hud_message=11;return "TIE GAME!";}
 return app.mode?"TWO PLAYERS / FIRST TO SEVEN":"VS CPU / FIRST TO SEVEN";
}
static void render_match(void){
 memcpy(pixels,board_pixels,sizeof(pixels));char s[80];
 panel(112,9,495,94,BG);panel(1313,9,495,94,BG);panel(684,3,102,106,BG);panel(1134,3,102,106,BG);
 label(138,28,player_name(side_for_player(0)),2,colors[app.color[side_for_player(0)]]);int w=text_width(player_name(side_for_player(1)),2);label(1782-w,28,player_name(side_for_player(1)),2,colors[app.color[side_for_player(1)]]);
 score_digit(735,7,g.score[0]);score_digit(1185,7,g.score[1]);
 panel(830,9,260,94,BG);gold_center(960,20,"NEO AIR",1);gold_center(960,55,"HOCKEY +",1);
 for(int p=0;p<2;p++){int shade=app.color[side_for_player(0)]==app.color[side_for_player(1)]?(p?-16:16):0;int x=120+(g.mx[p]-LX)*6,y=140+(g.my[p]-TY)*6;art(x-60,y-60,mallet_art[app.color[side_for_player(p)]],120,120,shade);}
 int x=120+(int)((int64_t)(g.x-LX*Q)*6/Q),y=140+(int)((int64_t)(g.y-TY*Q)*6/Q);art(x-48,y-48,g.flash>0?puck_1:puck_0,96,96,0);
 const char *msg=bottom_message();panel(108,1007,1704,68,BG);gold_center(960,1021,msg,1);
 if(g.countdown){int cx=(g.hold?g.serve:g.owner)?1735:185;art(cx-24,1009,countdown_art[g.countdown],48,64,0);}
 if(g.phase==1 && (g.score[0]==6 || g.score[1]==6)){panel(806,9,308,94,BG);gold_center(960,21,g.score[0]==6 && g.score[1]==6?"NEXT GOAL!":"GAME POINT",1);center(960,62,"FIRST TO SEVEN",0,CYAN);}
 if(g.phase==4 || g.phase==3){
  panel(510,405,900,280,BG);rect(570,420,780,1,0xff715827);rect(570,668,780,1,0xff715827);sparkle(543,544,9,GOLD);sparkle(1377,544,9,GOLD);
  if(g.phase==4){gold_center(960,439,"GET READY",4);gold_center(960,552,"FIRST TO SEVEN",2);}
  else{snprintf(s,sizeof(s),"%s SCORES!",player_name(side_for_player(g.scorer)));gold_center(960,430,s,3);score_pair(960,537);}
 }
 if(!save_ok)label(32,1052,"PROFILE SAVE UNAVAILABLE",0,0xffffaf72);
}
static void draw_records(void){
 Profile *p=&db.profiles[app.record_profile];char s[100];snprintf(s,sizeof(s),"ONE PLAYER / %s CPU / SELECT TO CHANGE",difficulty_names[app.record_difficulty]);heading(p->name,app.record_mode?"TWO-PLAYER RECORD / SELECT TO CHANGE OPPONENT":s);Stats *a=app.record_mode?&p->stats[1]:&db.solo[app.record_profile][app.record_difficulty];
 const char *tabs[]={"VS","SOLO EASY","SOLO MEDIUM","SOLO HARD"};
 int page=app.record_mode?0:1+app.record_difficulty;
 for(int d=0;d<4;d++){
  int x=540+280*d;
  center(x,215,tabs[d],0,d==page?GOLD:MUTED);
  if(d==page)rect(x-90,245,180,2,GOLD);
 }
 const char *names[]={"MATCHES PLAYED","WINS / LOSSES","WIN PERCENTAGE","GOALS FOR / AGAINST","CURRENT / BEST STREAK"};
 for(int i=0;i<5;i++){int y=258+i*88;label(370,y,names[i],2,MUTED);switch(i){case 0:snprintf(s,sizeof(s),"%u",a->played);break;case 1:snprintf(s,sizeof(s),"%u / %u",a->wins,a->losses);break;case 2:snprintf(s,sizeof(s),"%.1f%%",a->played?100.0*a->wins/a->played:0);break;case 3:snprintf(s,sizeof(s),"%u / %u",a->goals_for,a->goals_against);break;default:snprintf(s,sizeof(s),"%u / %u",a->streak,a->best);break;}label(1180,y,s,2,INK);}
 if(app.record_mode){int opponent=app.record_opponent;
  if(opponent>=0){snprintf(s,sizeof(s),"VS %s: %u WINS / %u LOSSES",db.profiles[opponent].name,db.head[app.record_profile][opponent],db.head[opponent][app.record_profile]);center(960,765,s,1,CYAN);}}
 option(365,875,560,"BACK",app.cursor==0);option(995,875,560,"DELETE PROFILE...",app.cursor==1);if(app.notice[0])center(960,953,app.notice,0,0xffffaf72);footer("LEFT / RIGHT: PAGE / SELECT: DETAIL / UP / DOWN: ACTION / TRIGGER: CHOOSE");
}
static void draw_confetti(void){
 if(solo_loss() || confetti_age>=110)return;
 int age=confetti_age++;
 for(unsigned j=0;j<88;j++){
  unsigned seed=(j+1)*2654435761u;
  int drift=(int)((seed>>8)%19)-9;
  int x=(int)(seed%WIDTH)+drift*age/3;
  int y=age*(3+(int)(seed%5))+age*age/30-(int)((seed>>16)%230);
  rect(x,y,5+(age/4+j)%6,6,colors[j%9]);
 }
}
static void draw_menus(void){
 memcpy(pixels,menu_pixels,sizeof(pixels));menu_trim();char s[120];
 switch(app.screen){
 case TITLE:
  memcpy(pixels,title_pixels,sizeof(pixels));
  option(660,764,600,"PLAY",app.cursor==0);option(660,850,600,"AUDIO",app.cursor==1);option(660,936,600,"CREDITS",app.cursor==2);footer("D-PAD: MOVE / TRIGGER OR START: CONFIRM / RELOAD: BACK");break;
 case CREDITS:
  heading("CREDITS","NEO-AIR-HOCKEY PLUS / ARCADE ROYALE");
  center(960,320,"CREATORS",2,GOLD);
  center(960,425,"RC long",3,INK);
  center(960,535,"ChatGPT",3,INK);
  center(960,740,"Version " GAME_VERSION,1,MUTED);
  footer("TRIGGER, START OR RELOAD: BACK");break;
 case MODE:heading("CHOOSE MODE","THE ORIGINAL GAME / NOW IN HD");option(510,365,900,"ONE PLAYER / VS CPU",app.cursor==0);option(510,465,900,"TWO PLAYERS",app.cursor==1);option(510,565,900,"PLAYER STATS",app.cursor==2);footer("D-PAD: MOVE / TRIGGER OR START: CONFIRM / RELOAD: BACK");break;
 case PROFILE:{snprintf(s,sizeof(s),"PLAYER %d PROFILE",app.player+1);heading(s,"SELECT A PROFILE OR ADD YOUR OWN");int total=db.count+2,start=clamp(app.cursor-3,0,total>6?total-6:0);
  for(int i=start;i<total && i<start+6;i++){const char *name=i==0?"GUEST":i==(int)db.count+1?"+ ADD PROFILE":db.profiles[i-1].name;option(530,258+(i-start)*90,860,name,i==app.cursor);}
  if(app.notice[0])center(960,854,app.notice,1,0xffffaf72);footer("SELECT: VIEW HIGHLIGHTED PROFILE STATS / TRIGGER: CHOOSE / RELOAD: BACK");break;}
 case SIDE:
  heading("CHOOSE YOUR SIDE","ONE PLAYER");
  option(340,470,580,"LEFT",app.cursor==0);option(1000,470,580,"RIGHT",app.cursor==1);
  footer("LEFT / RIGHT: CHOOSE SIDE / TRIGGER OR START: PLAY / RELOAD: BACK");break;
 case DIFFICULTY:heading("CPU DIFFICULTY","CHOOSE YOUR OPPONENT / GAME PHYSICS STAY THE SAME");for(int i=0;i<3;i++)option(510,340+i*110,900,difficulty_names[i],app.cursor==i);center(960,750,app.cursor==0?"THE ORIGINAL V0.6 CPU":app.cursor==1?"QUICKER REACTIONS / BETTER SHOT READING":"FAST REACTIONS / SMARTER BANK-SHOT DEFENSE",1,MUTED);footer("D-PAD: CHOOSE / TRIGGER OR START: CONFIRM / RELOAD: BACK");break;
 case STATS_PICKER:{heading("PLAYER STATS","CHOOSE A SAVED PROFILE TO VIEW ITS CARD");int start=clamp(app.cursor-2,0,db.count>6?db.count-6:0);if(!db.count)center(960,455,"NO SAVED PROFILES YET",2,INK);for(int i=start;i<(int)db.count && i<start+6;i++)option(530,258+(i-start)*90,860,db.profiles[i].name,i==app.cursor);if(app.notice[0])center(960,865,app.notice,0,0xffffaf72);footer("D-PAD: CHOOSE / TRIGGER OR START: VIEW STATS / RELOAD: BACK");break;}
 case DELETE_CONFIRM:{heading("DELETE PROFILE?","REMOVES THIS PROFILE AND ITS PERSONAL RECORDS");gold_center(960,300,db.profiles[app.record_profile].name,4);center(960,424,"OTHER PLAYERS' TOTALS ARE KEPT",1,MUTED);center(960,474,"OLDER SAVE STATES WILL NO LONGER LOAD",1,MUTED);option(620,580,680,"CANCEL",app.cursor==0);option(620,680,680,"HOLD TRIGGER TO DELETE",app.cursor==1);panel(620,790,680,24,BG);rect(625,795,670*delete_hold_frames/119,14,0xffe8b767);snprintf(s,sizeof(s),"%d%%",100*delete_hold_frames/119);center(960,834,s,1,GOLD);footer("RELEASE TRIGGER FIRST / HOLD TRIGGER 2 SECONDS TO DELETE / RELOAD: CANCEL");break;}
 case COLOR:snprintf(s,sizeof(s),"%s / MALLET COLOR",player_name(app.player));heading(s,"SAME SIZE. SAME PHYSICS. YOUR COLOR.");
  for(int i=0;i<9;i++){int x=555+(i%3)*285,y=250+(i/3)*230;panel(x,y,245,205,i==app.cursor?0xff136d50:BG);art(x+62,y+9,mallet_art[i],120,120,0);center(x+122,y+142,color_names[i],1,i==app.cursor?GOLD:INK);}footer("D-PAD: CHOOSE / TRIGGER OR START: CONFIRM / RELOAD: BACK");break;
 case KEYBOARD:heading("ADD PROFILE","UP TO 10 CHARACTERS / CAP TOGGLES LETTER CASE");panel(590,213,740,85,BG);gold_center(960,221,app.name_len?app.name:"_",3);
  for(int i=0;i<30;i++){int x=375+(i%6)*198,y=345+(i/6)*110;char key[8];if(i<26){key[0]=(app.caps?'A':'a')+i;key[1]=0;}else snprintf(key,sizeof(key),"%s",i==26?"CAP":i==27?"SPC":i==28?"BKSPC":"END");option(x,y,180,key,i==app.keyboard_pos);}
  if(app.notice[0])center(960,928,app.notice,1,0xffffaf72);footer("D-PAD: MOVE / TRIGGER: TYPE / START: END / RELOAD: CANCEL");break;
 case PAUSE:heading("PAUSED","MATCH TIMERS AND AUDIO ARE PAUSED");{const char *opts[]={"RESUME","RESTART MATCH","AUDIO SETTINGS","MAIN MENU"};for(int i=0;i<4;i++)option(535,300+i*100,850,opts[i],app.cursor==i);}footer("EITHER PLAYER: NAVIGATE / RELOAD: RESUME");break;
 case RESULTS:draw_confetti();snprintf(s,sizeof(s),"%s WINS!",player_name(side_for_player(g.scorer)));heading(s,"MATCH COMPLETE");snprintf(s,sizeof(s),"%d  -  %d",g.score[0],g.score[1]);panel(735,270,450,138,BG);score_pair(960,289);gold_center(960,440,"PROFILE RECORDS UPDATED",1);option(560,590,800,"REMATCH",app.cursor==0);option(560,690,800,"MAIN MENU",app.cursor==1);footer("TRIGGER OR START: CONFIRM");break;
 case RECORDS:draw_records();break;
 case AUDIO:heading("AUDIO SETTINGS","THE ORIGINAL MUSIC AND SOUND EFFECTS");snprintf(s,sizeof(s),"MUSIC   %u%%",db.music);option(520,360,880,s,app.cursor==0);snprintf(s,sizeof(s),"SOUND EFFECTS   %u%%",db.sfx);option(520,465,880,s,app.cursor==1);footer("UP / DOWN: SELECT / LEFT / RIGHT: ADJUST / RELOAD: BACK");break;
 case CONFIRMATION:heading(app.confirm_action==1?"RESTART MATCH?":"LEAVE THIS MATCH?","THIS UNFINISHED MATCH WILL NOT COUNT IN PROFILE STATISTICS");option(620,410,680,"CANCEL",app.cursor==0);option(620,520,680,app.confirm_action==1?"RESTART":"MAIN MENU",app.cursor==1);footer("TRIGGER OR START: CONFIRM / RELOAD: CANCEL");break;
 }
}
static void complete_name(void){
 while(app.name_len>0 && app.name[app.name_len-1]==' ')app.name[--app.name_len]=0;
 if(!app.name_len){notice("ENTER A PROFILE NAME");return;}
 for(unsigned i=0;i<db.count;i++)if(!strcmp(app.name,db.profiles[i].name)){notice("THAT PROFILE ALREADY EXISTS");return;}
 if(db.count>=MAX_PROFILES){notice("PROFILE LIMIT REACHED (32)");return;}
 int id=db.count++;memset(&db.profiles[id],0,sizeof(Profile));memcpy(db.profiles[id].name,app.name,11);app.profile[app.player]=id;app.profile_cursor[app.player]=id+1;save_database();go(COLOR);
}
static void ui_step(void){
 int p=app.screen==PROFILE || app.screen==COLOR || app.screen==KEYBOARD?app.player:0;
 int dir=direction(p);unsigned e=edges[p];if(p && (edges[0]&KEY(RETRO_DEVICE_ID_JOYPAD_SELECT)))e|=KEY(RETRO_DEVICE_ID_JOYPAD_SELECT);
 if(app.screen!=PROFILE && app.screen!=COLOR && app.screen!=KEYBOARD){int d2=direction(1);if(!dir)dir=d2;e|=edges[1];}
 int confirm=(e&CONFIRM)!=0,back=(e&BACK)!=0;
 if(app.screen==CREDITS){if(back||confirm){go(TITLE);app.cursor=2;}return;}
 if(app.screen==TITLE){if(dir==1)app.cursor=(app.cursor+2)%3;if(dir==2)app.cursor=(app.cursor+1)%3;if(confirm){if(app.cursor==2)go(CREDITS);else if(app.cursor==1){app.return_screen=TITLE;go(AUDIO);}else go(MODE);}return;}
 if(app.screen==MODE){if(dir==1)app.cursor=(app.cursor+2)%3;if(dir==2)app.cursor=(app.cursor+1)%3;if(back)go(TITLE);else if(confirm){if(app.cursor==2)go(STATS_PICKER);else{app.mode=app.cursor;app.player=0;if(!app.mode){go(DIFFICULTY);app.cursor=app.cpu_difficulty;}else profile_step();}}return;}
 if(app.screen==SIDE){
  if(dir==3)app.cursor=0;
  if(dir==4)app.cursor=1;
  if(back){go(COLOR);app.cursor=app.color[0];}
  else if(confirm){solo_side=app.cursor;start_match();}
  return;
 }
 if(app.screen==DIFFICULTY){if(dir==1)app.cursor=(app.cursor+2)%3;if(dir==2)app.cursor=(app.cursor+1)%3;if(back)go(MODE);else if(confirm){app.cpu_difficulty=app.cursor;profile_step();}return;}
 if(app.screen==STATS_PICKER){if(db.count){if(dir==1)app.cursor=(app.cursor+db.count-1)%db.count;if(dir==2)app.cursor=(app.cursor+1)%db.count;}if(back){go(MODE);app.cursor=2;}else if(confirm && db.count)open_records(app.cursor,STATS_PICKER);return;}
 if(app.screen==PROFILE){int total=db.count+2;if(dir==1)app.cursor=(app.cursor+total-1)%total;if(dir==2)app.cursor=(app.cursor+1)%total;
  if(back){if(app.player){app.player=0;go(COLOR);app.cursor=app.color[0];}else go(MODE);return;}
  if(e&KEY(RETRO_DEVICE_ID_JOYPAD_SELECT)){if(app.cursor>0 && app.cursor<=(int)db.count){open_records(app.cursor-1,PROFILE);}return;}
  if(confirm){app.profile_cursor[app.player]=app.cursor;if(app.cursor==(int)db.count+1){if(db.count==MAX_PROFILES){notice("PROFILE LIMIT REACHED (32)");return;}go(KEYBOARD);app.name_len=0;app.name[0]=0;app.keyboard_pos=0;app.caps=1;return;}
   int id=app.cursor-1;if(app.player && id>=0 && id==app.profile[0]){notice("CHOOSE A DIFFERENT PROFILE OR GUEST");return;}app.profile[app.player]=id;go(COLOR);app.cursor=id>=0?db.profiles[id].color:app.color[app.player];}return;
 }
 if(app.screen==COLOR){if(dir==1)app.cursor=(app.cursor+6)%9;if(dir==2)app.cursor=(app.cursor+3)%9;if(dir==3)app.cursor=app.cursor/3*3+(app.cursor%3+2)%3;if(dir==4)app.cursor=app.cursor/3*3+(app.cursor%3+1)%3;
  if(back){profile_step();return;}if(confirm){app.color[app.player]=app.cursor;if(app.profile[app.player]>=0 && db.profiles[app.profile[app.player]].color!=app.cursor){
   db.profiles[app.profile[app.player]].color=app.cursor;
   if(!app.mode || !app.player)save_database();
  }if(app.mode && !app.player){app.player=1;profile_step();}else {if(!app.mode){app.profile[1]=-1;app.color[1]=2;go(SIDE);app.cursor=solo_side;}else start_match();}}return;
 }
 if(app.screen==KEYBOARD){int k=app.keyboard_pos;if(dir==1)k=(k+24)%30;if(dir==2)k=(k+6)%30;if(dir==3)k=k/6*6+(k%6+5)%6;if(dir==4)k=k/6*6+(k%6+1)%6;app.keyboard_pos=k;
  if(back){profile_step();return;}if(e&KEY(RETRO_DEVICE_ID_JOYPAD_START)){complete_name();return;}
  if(confirm){if(k==26)app.caps^=1;else if(k==28){if(app.name_len)app.name[--app.name_len]=0;}else if(k==29)complete_name();else if(app.name_len<10){app.name[app.name_len++]=k==27?' ':(app.caps?'A':'a')+k;app.name[app.name_len]=0;}else notice("10-CHARACTER LIMIT");}return;
 }
 if(app.screen==PAUSE){if(dir==1)app.cursor=(app.cursor+3)%4;if(dir==2)app.cursor=(app.cursor+1)%4;if(back || (e&KEY(RETRO_DEVICE_ID_JOYPAD_START))){go(MATCH);return;}if(confirm){if(app.cursor==0)go(MATCH);else if(app.cursor==2){app.return_screen=PAUSE;go(AUDIO);}else {app.confirm_action=app.cursor==1?1:2;go(CONFIRMATION);}}return;}
 if(app.screen==CONFIRMATION){if(dir==1||dir==2)app.cursor^=1;if(back){go(PAUSE);return;}if(confirm){if(!app.cursor)go(PAUSE);else if(app.confirm_action==1)start_match();else {sound(0x40);go(TITLE);}}return;}
 if(app.screen==RESULTS){if(dir==1||dir==2)app.cursor^=1;if(confirm){if(!app.cursor)start_match();else {sound(0x40);go(TITLE);}}return;}
 if(app.screen==RECORDS){
  if(dir==3||dir==4){
   int page=app.record_mode?0:1+app.record_difficulty;
   page=(page+(dir==4?1:3))%4;
   app.record_mode=page==0;
   if(page)app.record_difficulty=page-1;
  }if(dir==1||dir==2)app.cursor^=1;
  if(e&KEY(RETRO_DEVICE_ID_JOYPAD_SELECT)){if(!app.record_mode)app.record_difficulty=(app.record_difficulty+1)%3;else if(db.count>1){do {app.record_opponent=(app.record_opponent+1)%db.count;}while(app.record_opponent==app.record_profile);}}
  if(back)leave_records();else if(confirm){if(!app.cursor)leave_records();else go(DELETE_CONFIRM);}return;
 }
 if(app.screen==DELETE_CONFIRM){
  if(back){go(RECORDS);return;}
  if(dir==1||dir==2){app.cursor^=1;delete_hold_frames=0;delete_hold_port=-1;delete_released=0;}
  if(!app.cursor){delete_hold_frames=0;delete_hold_port=-1;delete_released=0;if(confirm)go(RECORDS);return;}
  if(!delete_released){if(!((buttons[0]|buttons[1])&KEY(RETRO_DEVICE_ID_JOYPAD_B)))delete_released=1;return;}
  if(delete_hold_port<0)for(int q=0;q<2;q++)if(edges[q]&KEY(RETRO_DEVICE_ID_JOYPAD_B)){delete_hold_port=q;delete_hold_frames=0;break;}
  if(delete_hold_port>=0){if(buttons[delete_hold_port]&KEY(RETRO_DEVICE_ID_JOYPAD_B)){if(++delete_hold_frames>=119)delete_profile();}else{delete_hold_frames=0;delete_hold_port=-1;}}
  return;
 }
 if(app.screen==AUDIO){if(dir==1||dir==2)app.cursor^=1;if(dir==3||dir==4){uint32_t *v=app.cursor?&db.sfx:&db.music;*v=clamp((int)*v+(dir==3?-5:5),0,100);}if(back||confirm){save_database();go(app.return_screen);}return;}
}
void retro_set_environment(retro_environment_t cb){environment=cb;bool yes=true;cb(RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME,&yes);
 static const struct retro_controller_description choices[]={{"Wiimote IR Hybrid (left analog + buttons)",IR_DEVICE},{"RetroPad (D-pad)",RETRO_DEVICE_JOYPAD},{"Mouse + RetroPad buttons",RETRO_DEVICE_MOUSE},{"None",RETRO_DEVICE_NONE}};
 static const struct retro_controller_info ports[]={{choices,4},{choices,4},{NULL,0}};cb(RETRO_ENVIRONMENT_SET_CONTROLLER_INFO,(void*)ports);
 static const struct retro_input_descriptor descriptors[]={
 {0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_UP,"Up"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_DOWN,"Down"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_LEFT,"Left"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_RIGHT,"Right"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_B,"Trigger / Confirm"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_A,"Reload / Back"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_START,"Start / Pause"},{0,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_SELECT,"Select / Profile Stats"},
 {1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_UP,"Up"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_DOWN,"Down"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_LEFT,"Left"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_RIGHT,"Right"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_B,"Trigger / Confirm"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_A,"Reload / Back"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_START,"Start / Pause"},{1,RETRO_DEVICE_JOYPAD,0,RETRO_DEVICE_ID_JOYPAD_SELECT,"Select / Profile Stats"},{0,0,0,0,NULL}};cb(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS,(void*)descriptors);
}
void retro_set_video_refresh(retro_video_refresh_t cb){video=cb;}
void retro_set_audio_sample(retro_audio_sample_t cb){audio=cb;}
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb){audio_batch=cb;}
void retro_set_input_poll(retro_input_poll_t cb){input_poll=cb;}
void retro_set_input_state(retro_input_state_t cb){input_state=cb;}
void retro_init(void){load_database();}
void retro_deinit(void){save_database();}
unsigned retro_api_version(void){return RETRO_API_VERSION;}
void retro_get_system_info(struct retro_system_info *info){memset(info,0,sizeof(*info));info->library_name="Neo-Air-Hockey Plus";info->library_version=GAME_VERSION;info->valid_extensions="game";info->need_fullpath=false;info->block_extract=false;}
void retro_get_system_av_info(struct retro_system_av_info *info){memset(info,0,sizeof(*info));info->geometry.base_width=info->geometry.max_width=WIDTH;info->geometry.base_height=info->geometry.max_height=HEIGHT;info->geometry.aspect_ratio=16.0f/9.0f;info->timing.fps=FPS;info->timing.sample_rate=44100;}
void retro_set_controller_port_device(unsigned p,unsigned d){if(p<2){devices[p]=d;g.aim_valid[p]=0;g.pending[p]=0;}}
void retro_reset(void){prime_stream(&menu_stream,menu_adpcm,MENU_SAMPLES);prime_stream(&loss_stream,loss_adpcm,LOSS_SAMPLES);confetti_age=0;solo_side=0;memset(&app,0,sizeof(app));memset(&g,0,sizeof(g));memset(aim_input,0,sizeof(aim_input));app.magic=0x504c5553;app.version=2;delete_hold_frames=0;delete_hold_port=-1;delete_released=0;app.profile[0]=app.profile[1]=-1;app.color[0]=7;app.color[1]=2;g.seed=77;g.mx[0]=45;g.mx[1]=275;g.my[0]=g.my[1]=CY;sound(0x40);}
bool retro_load_game(const struct retro_game_info *game){(void)game;enum retro_pixel_format fmt=RETRO_PIXEL_FORMAT_XRGB8888;if(!environment || !environment(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT,&fmt))return false;retro_reset();return true;}
bool retro_load_game_special(unsigned type,const struct retro_game_info *info,size_t n){(void)type;(void)info;(void)n;return false;}
void retro_unload_game(void){save_database();}
unsigned retro_get_region(void){return RETRO_REGION_NTSC;}
void retro_run(void){poll_inputs();app.frame++;
 if(app.screen==MATCH){if((edges[0]|edges[1])&KEY(RETRO_DEVICE_ID_JOYPAD_START))go(PAUSE);else simulation_step();}
 else ui_step();
 if(app.screen==MATCH)render_match();else draw_menus();if(video)video(pixels,WIDTH,HEIGHT,WIDTH*4);mix_audio();
}
typedef struct {uint32_t magic,version;struct State game;LegacyApp ui;} LegacySaveState;
typedef struct {uint32_t magic,version;struct State game;App ui;uint32_t profile_epoch,solo_side;} SaveState;
typedef struct {SaveState base;MusicStream menu,loss;int age;} AudioSave;
static int valid_stream(const MusicStream *s,int length){
 return s->sample>=0 && s->sample<=length && s->count>0 && s->count<=256 && s->index>=0 && s->index<=s->count && s->half>=0 && s->half<=1 && s->step>=127 && s->step<=24576 && s->acc>=-32768 && s->acc<=32767;
}
size_t retro_serialize_size(void){return sizeof(AudioSave);}
bool retro_serialize(void *data,size_t n){if(n<sizeof(AudioSave))return false;SaveState s;memset(&s,0,sizeof(s));s.magic=0x4e414853;s.version=3;s.solo_side=solo_side;s.game=g;s.ui=app;s.profile_epoch=db.profile_epoch;AudioSave a={s,menu_stream,loss_stream,confetti_age};a.base.version=4;memcpy(data,&a,sizeof(a));return true;}
bool retro_unserialize(const void *data,size_t n){
 SaveState s;memset(&s,0,sizeof(s));
 AudioSave extended;
 if(n==sizeof(AudioSave)){memcpy(&extended,data,n);s=extended.base;if(s.version!=4 || s.profile_epoch!=db.profile_epoch || !valid_stream(&extended.menu,MENU_SAMPLES) || !valid_stream(&extended.loss,LOSS_SAMPLES) || extended.age<0 || extended.age>110)return false;s.version=3;}
 else if(n==sizeof(LegacySaveState)){LegacySaveState old;memcpy(&old,data,n);if(old.magic!=0x4e414853 || old.version!=1 || db.profile_epoch)return false;s.magic=old.magic;s.version=2;s.game=old.game;memcpy(&s.ui,&old.ui,sizeof(old.ui));s.ui.version=2;s.ui.cpu_difficulty=s.ui.record_difficulty=0;}
 else if(n==sizeof(SaveState)){memcpy(&s,data,n);if(s.version==2)s.solo_side=0;if(s.profile_epoch!=db.profile_epoch)return false;}else return false;
 if(s.magic!=0x4e414853 || (s.version!=2 && s.version!=3) || s.solo_side>1 || s.ui.magic!=0x504c5553 || s.ui.version!=2 || s.ui.screen<0 || s.ui.screen>CREDITS || s.ui.player<0 || s.ui.player>1 || s.ui.mode<0 || s.ui.mode>1 || s.ui.name_len<0 || s.ui.name_len>10 || s.ui.keyboard_pos<0 || s.ui.keyboard_pos>=30 || s.game.phase<0 || s.game.phase>4)return false;
 for(int p=0;p<2;p++)if(s.ui.color[p]<0 || s.ui.color[p]>8 || s.ui.profile[p]<-1 || s.ui.profile[p]>=(int)db.count || s.game.score[p]<0 || s.game.score[p]>7)return false;
 if(s.ui.cpu_difficulty<0 || s.ui.cpu_difficulty>2 || s.ui.record_difficulty<0 || s.ui.record_difficulty>2 || s.ui.cursor<0 || s.ui.cursor>MAX_PROFILES+1 || s.ui.record_mode<0 || s.ui.record_mode>1 || s.ui.cue<0 || s.ui.cue>2 || s.ui.hit<0 || s.ui.hit>2 || s.ui.hit_level<0 || s.ui.hit_level>7 || !memchr(s.ui.name,0,11))return false;
 if((s.ui.screen==RECORDS || s.ui.screen==DELETE_CONFIRM) && (s.ui.record_profile<0 || s.ui.record_profile>=(int)db.count || s.ui.record_opponent< -1 || s.ui.record_opponent>=(int)db.count))return false;
 if((s.ui.screen==SIDE && (s.ui.mode || s.ui.cursor>1)) || (s.ui.screen==COLOR && s.ui.cursor>8) || (s.ui.screen==PROFILE && s.ui.cursor>(int)db.count+1) || (s.ui.screen==STATS_PICKER && s.ui.cursor>=(int)(db.count?db.count:1)) || ((s.ui.screen==MODE || s.ui.screen==DIFFICULTY) && s.ui.cursor>2))return false;
 if(!isfinite(s.ui.audio_fraction) || s.ui.audio_fraction<0 || s.ui.audio_fraction>=1)return false;
 if(!isfinite(s.ui.music_pos)||s.ui.music_pos<0||s.ui.music_pos>=AUDIO_MUSIC_COUNT || !isfinite(s.ui.cue_pos)||s.ui.cue_pos<0 || !isfinite(s.ui.hit_pos)||s.ui.hit_pos<0)return false;
 if(n==sizeof(AudioSave)){menu_stream=extended.menu;loss_stream=extended.loss;confetti_age=extended.age;}
 else{prime_stream(&menu_stream,menu_adpcm,MENU_SAMPLES);prime_stream(&loss_stream,loss_adpcm,LOSS_SAMPLES);confetti_age=0;}
 g=s.game;app=s.ui;solo_side=s.solo_side;if(app.screen==RECORDS && app.return_screen!=PROFILE && app.return_screen!=STATS_PICKER)app.return_screen=PROFILE;
 delete_hold_frames=0;delete_hold_port=-1;delete_released=0;if(app.screen==DELETE_CONFIRM)app.cursor=0;return true;
}
void *retro_get_memory_data(unsigned id){(void)id;return NULL;}
size_t retro_get_memory_size(unsigned id){(void)id;return 0;}
void retro_cheat_reset(void){}
void retro_cheat_set(unsigned i,bool enabled,const char *code){(void)i;(void)enabled;(void)code;}
#ifdef NAH_TEST
const struct State *nah_state(void){return &g;}
void nah_set_state(const struct State *s){g=*s;}
const App *nah_app(void){return &app;}
const Database *nah_database(void){return &db;}
void nah_force_match(int two){app.mode=two;start_match();}
void nah_test_goal(int p){goal(p);}
void nah_test_step(void){poll_inputs();if(app.screen==MATCH)simulation_step();}
void nah_test_cpu(int p){cpu_think(p);}
#endif

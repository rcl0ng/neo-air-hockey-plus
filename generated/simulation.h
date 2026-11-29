/* Generated from reference/Source/game/game.c by generate.py. */
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int32_t i32;
#define Q 256
#define LX 20
#define RX 300
#define TY 48
#define BY 188
#define CY 118
#define MR 7
#define PR 5
#define SUB 8
#define MAX_SPEED (8*Q)
struct State {i32 x,y,vx,vy;int mx[2],my[2],ox[2],oy[2],score[2];int phase,human[2],hold,owner,poss,ticks,stuck,serve,notice,kind,coins,oldsys,oldcoin;u32 seed;int splash,scorer,serve_age,hit_age;u32 max_move_v2;int ai_x[2],ai_y[2],ai_wait[2],ai_error[2],ai_speed[2];int aim_x[2],aim_y[2],pending_x[2],pending_y[2],pending[2],aim_valid[2];int serve_armed;int match_notice,hud_message,countdown;int flash;};
static struct State g;
static u16 aim_input[2][4];
static unsigned pad_input[2];
static void sound(int n);
static void cpu_think(int p);
static void scene(void){}
int target(int p,int axis);
int ab(int v){return v<0?-v:v;}
int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
u32 root(u32 n){u32 r=0,b=1UL<<30;while(b>n)b>>=2;while(b){if(n>=r+b){n-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
void set_velocity(i32 vx,i32 vy){
 u32 n;int speed;
 vx=clamp(vx,-64*Q,64*Q);vy=clamp(vy,-64*Q,64*Q);n=vx*vx+vy*vy;
 if(n>(u32)(MAX_SPEED*MAX_SPEED)){
  speed=root(n)+1;vx=vx*MAX_SPEED/speed;vy=vy*MAX_SPEED/speed;
 }
 g.vx=vx;g.vy=vy;
}
void limit_speed(void){set_velocity(g.vx,g.vy);}
void impact(int strength){
 if(g.hit_age==g.ticks)return;g.hit_age=g.ticks;
 sound(0x20+clamp(strength/(2*Q),0,7));
}
void mallet_impact(int strength){
 impact(strength);if(strength>=6*Q)g.flash=5;
}
void serve(int p,int kind){
 int py=CY;
 if(ab(g.mx[p]-(p?255:65))<MR+PR+4 && ab(g.my[p]-CY)<MR+PR+4)py=CY+(g.my[p]<=CY?32:-32);
 g.flash=0;g.serve=p;g.hold=1;g.x=(p?255:65)*Q;g.y=py*Q;g.vx=g.vy=0;
 g.owner=p;g.poss=0;g.stuck=0;g.notice=100;g.kind=kind;g.serve_age=0;g.serve_armed=0;
}
void begin(int two){
 int p;
 g.flash=0;g.phase=4;g.human[0]=1;g.human[1]=two;g.score[0]=g.score[1]=0;
 g.match_notice=0;g.hud_message=0;g.countdown=0;g.splash=0;g.scorer=0;g.stuck=0;g.poss=0;g.serve_age=0;g.max_move_v2=0;
 g.mx[0]=45;g.mx[1]=275;g.my[0]=g.my[1]=CY;
 for(p=0;p<2;p++){g.ai_x[p]=p?275:45;g.ai_y[p]=CY;g.ai_wait[p]=0;g.ai_error[p]=0;g.ai_speed[p]=4;}
 scene();serve(0,1);g.notice=102;sound(0x42);
 for(p=0;p<2;p++){g.ox[p]=g.mx[p];g.oy[p]=g.my[p];}
}
u32 ai_random(void){
 if(!g.seed)g.seed=77;
 g.seed^=g.seed<<13;g.seed^=g.seed>>17;g.seed^=g.seed<<5;return g.seed;
}
void ai_think(int p){
 int px,py,incoming,eta=0,lo=p?167:27,hi=p?293:153,home=p?270:50;u32 r;
 if(g.human[p])return;
 if(g.hold){
  g.ai_x[p]=(g.serve==p && g.serve_age>=35)?(p?241:79):(p?275:45);
  g.ai_y[p]=clamp(g.y>>8,TY+MR,BY-MR);g.ai_speed[p]=4;g.ai_wait[p]=0;return;
 }
 if(g.ai_wait[p]>0){g.ai_wait[p]--;return;}
 r=ai_random();g.ai_wait[p]=12+(r%9);g.ai_error[p]=(int)((r>>8)%37)-18;
 g.ai_speed[p]=3+((r>>16)&1);
 if((r&0x700000)==0)g.ai_wait[p]+=10;
 px=g.x>>8;py=g.y>>8;
 incoming=(p && g.vx>Q/2) || (!p && g.vx<-Q/2);
 if(incoming){
  eta=clamp((home*Q-g.x)/g.vx,0,18);
  py+=(g.vy*eta)>>8;
  /* Usually attempt one bank prediction, but sometimes misread it. Long or
   * multiple-bank shots still exceed this deliberately rough model. */
  if(r&3){
   if(py<TY+MR)py=2*(TY+MR)-py;
   else if(py>BY-MR)py=2*(BY-MR)-py;
  }
 }
 g.ai_x[p]=home;
 if(!incoming && ((p && px>=160) || (!p && px<160)))g.ai_x[p]=clamp(px+(p?14:-14),lo,hi);
 g.ai_y[p]=clamp(py+g.ai_error[p],TY+MR,BY-MR);
}
void sample_aim(int p){
 volatile u16 *in=aim_input[p];
 int x,y,dx,dy,ux,uy,vx,vy;u32 uu,vv; i32 dot;
 if(!g.human[p] || in[2]!=0x4e41){g.aim_valid[p]=0;g.pending[p]=0;return;}
 x=(p?167:27)+(((u32)in[0]*126+32767)>>16);
 y=55+(((u32)in[1]*126+32767)>>16);
 if(!g.aim_valid[p]){g.aim_x[p]=x;g.aim_y[p]=y;g.aim_valid[p]=1;g.pending[p]=0;return;}
 dx=x-g.aim_x[p];dy=y-g.aim_y[p];
 if(dx*dx+dy*dy<=4096){g.aim_x[p]=x;g.aim_y[p]=y;g.pending[p]=0;return;}
 if(g.pending[p]){
  ux=g.pending_x[p]-g.aim_x[p];uy=g.pending_y[p]-g.aim_y[p];
  vx=x-g.pending_x[p];vy=y-g.pending_y[p];uu=ux*ux+uy*uy;vv=vx*vx+vy*vy;dot=ux*vx+uy*vy;
  if(vv<=1024 || (dot>0 && (u32)(dot*dot)>=(uu*vv/100)*81)){
   g.aim_x[p]=x;g.aim_y[p]=y;g.pending[p]=0;return;
  }
 }
 g.pending_x[p]=x;g.pending_y[p]=y;g.pending[p]=1;
}
int target(int p,int axis){volatile u16 *in=aim_input[p];int lo=axis?TY+MR:p?167:27,hi=axis?BY-MR:p?293:153;
 if(g.human[p] && in[2]==0x4e41){return axis?g.aim_y[p]:g.aim_x[p];}
 if(!g.human[p])return axis?g.ai_y[p]:g.ai_x[p];
 {int b=pad_input[p];int value=axis?g.my[p]:g.mx[p];if(axis){if(b&1)value-=5;if(b&2)value+=5;}else{if(b&4)value-=5;if(b&8)value+=5;}return clamp(value,lo,hi);}}
void goal(int scorer){
 g.score[scorer]++;g.match_notice=(g.score[0]==g.score[1])?120:0;g.scorer=scorer;g.phase=3;g.splash=90;g.vx=g.vy=0;g.hold=0;g.kind=2;
}
void move_mallets(int home){int p;
 for(p=0;p<2;p++){
  int dx,dy,speed,maximum;u32 distance2;
  if(g.phase==1)cpu_think(p);g.ox[p]=g.mx[p];g.oy[p]=g.my[p];
  dx=(home?(p?275:45):target(p,0))-g.mx[p];dy=(home?CY:target(p,1))-g.my[p];distance2=dx*dx+dy*dy;
  maximum=home?4:g.human[p]?16:g.ai_speed[p];speed=root(distance2);
  if(distance2>(u32)(maximum*maximum)){
   if(!g.human[p] || speed*speed<distance2)speed++;dx=dx*maximum/speed;dy=dy*maximum/speed;
  }
  g.mx[p]+=dx;g.my[p]+=dy;
 }
}
void end_walls(void){int p,j;
 if(g.y<=97*Q || g.y>=139*Q){
  if(g.x<(LX+PR)*Q){g.x=(LX+PR)*Q;if(g.vx<0){g.vx=-g.vx*245/256;impact(ab(g.vx)+ab(g.vy));}}
  if(g.x>(RX-PR)*Q){g.x=(RX-PR)*Q;if(g.vx>0){g.vx=-g.vx*245/256;impact(ab(g.vx)+ab(g.vy));}}
 }
 for(p=0;p<2;p++)for(j=0;j<2;j++){
  i32 cx=(p?RX:LX)*Q,cy=(j?139:97)*Q,dx=g.x-cx,dy=g.y-cy;
  u32 dd;int dist;i32 nx,ny,vn;
  if(ab(dx)>=PR*Q || ab(dy)>=PR*Q)continue;
  dd=dx*dx+dy*dy;if(dd>=(u32)(PR*Q*PR*Q))continue;
  if(!dd){dx=p?-Q:Q;dy=0;dd=Q*Q;}
  dist=root(dd);nx=dx*Q/dist;ny=dy*Q/dist;
  g.x=cx+dx*(PR*Q)/dist;g.y=cy+dy*(PR*Q)/dist;
  vn=(g.vx*nx+g.vy*ny)/Q;
  if(vn<0){set_velocity(g.vx-2*(vn*nx/Q),g.vy-2*(vn*ny/Q));impact(-vn);}
 }
}
int crossed_goal(void){
 /* Score after geometric wall/post resolution, once the whole puck is over. */
 if(g.x<(LX-PR)*Q){goal(1);return 1;}
 if(g.x>(RX+PR)*Q){goal(0);return 1;}
 return 0;
}
void physics(void){int p,s; i32 dmx[2],dmy[2];
 limit_speed();if(g.hold){
  g.serve_age++;
  /* A human must finish catching up and be clear of the puck before arming.
   * Catch-up movement after a pause/timeout cannot invent a serving strike. */
  p=g.serve;
  if(!g.human[p] || (g.mx[p]==target(p,0) && g.my[p]==target(p,1) &&
     ((g.x>>8)-g.mx[p])*((g.x>>8)-g.mx[p])+((g.y>>8)-g.my[p])*((g.y>>8)-g.my[p])>(MR+PR+1)*(MR+PR+1)))g.serve_armed=1;
 }
 move_mallets(0);
 for(p=0;p<2;p++){dmx[p]=(g.mx[p]-g.ox[p])*Q;dmy[p]=(g.my[p]-g.oy[p])*Q;}
 for(s=0;s<SUB;s++){
  limit_speed();{u32 n=g.vx*g.vx+g.vy*g.vy;if(n>g.max_move_v2)g.max_move_v2=n;}g.x+=g.vx/SUB;g.y+=g.vy/SUB;
  if(g.y<(TY+PR)*Q){g.y=(TY+PR)*Q;g.vy=ab(g.vy)*245/256;impact(ab(g.vx)+ab(g.vy));}if(g.y>(BY-PR)*Q){g.y=(BY-PR)*Q;g.vy=-ab(g.vy)*245/256;impact(ab(g.vx)+ab(g.vy));}
  end_walls();if(crossed_goal())return;
  for(p=0;p<2;p++){i32 mx=g.ox[p]*Q+dmx[p]*(s+1)/SUB,my=g.oy[p]*Q+dmy[p]*(s+1)/SUB;
   i32 dx=(g.x-mx)>>4,dy=(g.y-my)>>4;u32 dd=dx*dx+dy*dy;int radius=(MR+PR)*16;
   if(dd<(u32)(radius*radius)){int dist=root(dd);i32 nx,ny,vn,imp;
    if(!dist){dx=p?-16:16;dy=0;dist=16;}
    nx=dx*256/dist;ny=dy*256/dist;
    vn=((g.vx-dmx[p])*nx+(g.vy-dmy[p])*ny)>>8;
    if(!g.hold || (g.serve_armed && vn<0)){g.x=mx+nx*(MR+PR);g.y=my+ny*(MR+PR);}
    if(vn<0 && (!g.hold || g.serve_armed)){imp=-vn*472/256;set_velocity(g.vx+((imp*nx)>>8),g.vy+((imp*ny)>>8));g.hold=0;mallet_impact(-vn);}
   }}
  /* A mallet can squeeze the puck against a rail; keep its radius on the field. */
  if(g.y<(TY+PR)*Q){g.y=(TY+PR)*Q;if(g.vy<0)g.vy=-g.vy;}
  if(g.y>(BY-PR)*Q){g.y=(BY-PR)*Q;if(g.vy>0)g.vy=-g.vy;}
  end_walls();if(crossed_goal())return;
  limit_speed();
 }
 limit_speed();
 if(g.hold){if(++g.poss>=420)serve(g.serve^1,3);return;}
 g.vx=g.vx*1023/1024;g.vy=g.vy*1023/1024;
 {int owner=g.x<160*Q?0:1;if(owner!=g.owner){g.owner=owner;g.poss=0;}else if(++g.poss>=420){serve(1-owner,3);return;}}
 /* Full-half reach removes the old unreachable band. Rescue only a stationary
  * puck straddling the centerline; serving keeps its separate seven-second clock. */
 if(g.x>(160-PR)*Q && g.x<(160+PR)*Q && ab(g.vx)<Q/5 && ab(g.vy)<Q/5){if(++g.stuck>=120)serve(g.serve^1,6);}else g.stuck=0;
}

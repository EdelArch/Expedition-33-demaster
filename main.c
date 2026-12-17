/* ═══════════════════════════════════════════════════════════════════════════
   CLAIR OBSCUR: EXPEDITION 33 — PSP MAXIMUM DEMAKE
   Фанатский трибьют. 6 персонажей, 12 локаций, 10 боссов, 15 квестов,
   торговцы, секреты, система парирования как в оригинале.
   ═══════════════════════════════════════════════════════════════════════════ */
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspaudio.h>
#include <psppower.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

PSP_MODULE_INFO("CO33Max", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(20 * 1024);

#define SW 480
#define SH 272
#define TW 512
#define MAX_ROOMS 16
#define MAX_ITEMS 48
#define MAX_SKILLS 36
#define MAX_ENEMIES 24
#define MAX_QUESTS 16
#define MAX_CHARS 6
#define SAVE_SLOT "ms0:/PSP/SAVEDATA/CO33MAX"

/* u8/u32 уже определены в psptypes.h */

static u32 fb[TW * TW] __attribute__((aligned(64)));
static u32 dlist[65536] __attribute__((aligned(64)));

#define RGB(r,g,b) (0xFF000000u | ((b)<<16) | ((g)<<8) | (r))
static const u32
  K_BG=RGB(8,10,18), K_BG2=RGB(16,20,36), K_BG3=RGB(24,28,48),
  K_WHITE=RGB(240,240,240), K_DIM=RGB(120,120,140), K_DIM2=RGB(60,60,80),
  K_GOLD=RGB(255,200,60), K_GOLD2=RGB(200,160,40),
  K_RED=RGB(255,60,60), K_RED2=RGB(200,40,40),
  K_GREEN=RGB(60,220,120), K_GREEN2=RGB(40,180,80),
  K_BLUE=RGB(60,140,255), K_BLUE2=RGB(40,100,200),
  K_PURPLE=RGB(180,80,255), K_PURPLE2=RGB(140,60,200),
  K_ORANGE=RGB(255,140,40), K_CYAN=RGB(40,220,220),
  K_PANEL=RGB(20,24,40), K_PANEL2=RGB(30,36,56),
  K_BORDER=RGB(80,90,120), K_BORDER2=RGB(120,130,160),
  K_SHADOW=RGB(0,0,0), K_HIGHLIGHT=RGB(255,255,255);

/* ── Растер ────────────────────────────────────────────────────────────── */
static inline void px(int x,int y,u32 c){
    if((unsigned)x<SW&&(unsigned)y<SH) fb[y*TW+x]=c;
}
static void rect(int x,int y,int w,int h,u32 c){
    int i,j;
    if(w<=0||h<=0)return;
    if(x<0){w+=x;x=0;} if(y<0){h+=y;y=0;}
    if(x+w>SW)w=SW-x; if(y+h>SH)h=SH-y;
    if(w<=0||h<=0)return;
    for(j=0;j<h;j++){
        u32*p=fb+(y+j)*TW+x;
        for(i=0;i<w;i++)p[i]=c;
    }
}
static void frame(int x,int y,int w,int h,u32 c){
    rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);
    rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);
}
static void frame2(int x,int y,int w,int h,u32 c1,u32 c2){
    frame(x,y,w,h,c1);frame(x+1,y+1,w-2,h-2,c2);
}
static void gradRect(int x,int y,int w,int h,u32 c1,u32 c2){
    int j;
    for(j=0;j<h;j++){
        int t=j*255/(h>1?h-1:1);
        u32 c=RGB(
            ((c1&255)*(255-t)+((c2&255)*t))/255,
            (((c1>>8)&255)*(255-t)+(((c2>>8)&255)*t))/255,
            (((c1>>16)&255)*(255-t)+(((c2>>16)&255)*t))/255
        );
        rect(x,y+j,w,1,c);
    }
}
static void gradRectH(int x,int y,int w,int h,u32 c1,u32 c2){
    int i;
    for(i=0;i<w;i++){
        int t=i*255/(w>1?w-1:1);
        u32 c=RGB(
            ((c1&255)*(255-t)+((c2&255)*t))/255,
            (((c1>>8)&255)*(255-t)+(((c2>>8)&255)*t))/255,
            (((c1>>16)&255)*(255-t)+(((c2>>16)&255)*t))/255
        );
        rect(x+i,y,1,h,c);
    }
}
static void circle(int cx,int cy,int r,u32 c){
    int y;
    for(y=-r;y<=r;y++){
        int w=0;
        while(w*w+y*y<=r*r)w++;
        rect(cx-w,cy+y,w*2+1,1,c);
    }
}
static void circleGrad(int cx,int cy,int r,u32 c1,u32 c2){
    int y;
    for(y=-r;y<=r;y++){
        int w=0;
        while(w*w+y*y<=r*r)w++;
        int dist=abs(y)*255/r;
        u32 c=RGB(
            ((c1&255)*(255-dist)+((c2&255)*dist))/255,
            (((c1>>8)&255)*(255-dist)+(((c2>>8)&255)*dist))/255,
            (((c1>>16)&255)*(255-dist)+(((c2>>16)&255)*dist))/255
        );
        rect(cx-w,cy+y,w*2+1,1,c);
    }
}
static void shadow(int x,int y,int w,int h,int depth){
    int i;
    for(i=0;i<depth;i++)rect(x+i+2,y+i+2,w,h,K_SHADOW);
}

/* ── Шрифт 6x8 ─────────────────────────────────────────────────────────── */
static const u8 FONT[96][8]={
{0,0,0,0,0,0,0,0},{0,4,4,4,4,4,0,4},{0,10,10,0,0,0,0,0},{0,10,31,10,31,10,0,0},
{0,4,15,20,14,5,30,4},{0,8,19,4,10,26,17,0},{0,12,18,20,8,21,18,13},{0,4,4,0,0,0,0,0},
{0,2,4,8,8,4,2,0},{0,8,4,2,2,2,4,8},{0,0,10,4,31,4,10,0},{0,0,4,4,31,4,4,0},
{0,0,0,0,12,12,4,8},{0,0,0,31,0,0,0,0},{0,0,0,0,0,12,12,0},{0,1,2,4,8,16,16,0},
{0,14,17,19,21,25,17,14},{0,4,12,4,4,4,4,14},{0,14,17,1,2,4,8,31},{0,31,2,4,2,1,17,14},
{0,2,6,10,18,31,2,2},{0,31,16,30,1,1,17,14},{0,6,8,16,30,17,17,14},{0,31,1,2,4,8,8,8},
{0,14,17,17,14,17,17,14},{0,14,17,17,15,1,2,12},{0,0,12,12,0,12,12,0},{0,0,12,12,0,12,4,8},
{0,2,4,8,16,8,4,2},{0,0,0,31,0,31,0,0},{0,8,4,2,1,2,4,8},{0,14,17,1,2,4,0,4},
{0,14,17,23,21,23,16,14},{0,14,17,17,31,17,17,17},{0,30,17,17,30,17,17,30},{0,14,17,16,16,16,17,14},
{0,30,17,17,17,17,17,30},{0,31,16,16,30,16,16,31},{0,31,16,16,30,16,16,16},{0,14,17,16,23,17,17,15},
{0,17,17,17,31,17,17,17},{0,14,4,4,4,4,4,14},{0,7,2,2,2,2,18,12},{0,17,18,20,24,20,18,17},
{0,16,16,16,16,16,16,31},{0,17,27,21,21,17,17,17},{0,17,25,21,19,17,17,17},{0,14,17,17,17,17,17,14},
{0,30,17,17,30,16,16,16},{0,14,17,17,17,21,18,13},{0,30,17,17,30,20,18,17},{0,15,16,16,14,1,1,30},
{0,31,4,4,4,4,4,4},{0,17,17,17,17,17,17,14},{0,17,17,17,17,17,10,4},{0,17,17,17,21,21,27,17},
{0,17,17,10,4,10,17,17},{0,17,17,10,4,4,4,4},{0,31,1,2,4,8,16,31},{0,14,8,8,8,8,8,14},
{0,16,16,8,4,2,1,1},{0,14,2,2,2,2,2,14},{0,4,10,17,0,0,0,0},{0,0,0,0,0,0,0,31},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0},{0,0,0,0,0,0,0,0}
};
static const u8 FONT_CYR[32][8]={
{0,14,17,17,31,17,17,17},{0,31,16,16,30,17,17,30},{0,30,17,17,30,17,17,30},{0,31,16,16,16,16,16,16},
{0,6,10,10,10,10,31,17},{0,31,16,16,30,16,16,31},{0,21,21,21,14,21,21,21},{0,14,17,1,6,1,17,14},
{0,17,17,19,21,25,17,17},{0,14,0,17,19,21,25,17},{0,17,18,20,24,20,18,17},{0,15,9,9,9,9,9,25},
{0,17,27,21,21,17,17,17},{0,17,17,17,31,17,17,17},{0,14,17,17,17,17,17,14},{0,31,17,17,17,17,17,17},
{0,30,17,17,30,16,16,16},{0,14,17,16,16,16,17,14},{0,31,4,4,4,4,4,4},{0,17,17,17,15,1,1,14},
{0,4,14,21,21,21,14,4},{0,17,17,10,4,10,17,17},{0,18,18,18,18,18,31,1},{0,17,17,17,15,1,1,1},
{0,21,21,21,21,21,21,31},{0,21,21,21,21,21,31,1},{0,24,8,8,14,9,9,14},{0,17,17,17,29,21,21,29},
{0,16,16,16,30,17,17,30},{0,14,17,1,7,1,17,14},{0,18,21,21,29,21,21,18},{0,15,17,17,15,5,9,17}
};
static const u8 *getGlyph(int cp){
    if(cp>='a'&&cp<='z')return FONT[cp-'a'+32];
    if(cp>='A'&&cp<='Z')return FONT[cp-'A'+1];
    if(cp>='0'&&cp<='9')return FONT[cp-'0'+48];
    if(cp==32)return FONT[0];
    if(cp>=0x410&&cp<=0x42F)return FONT_CYR[cp-0x410];
    if(cp>=0x430&&cp<=0x44F)return FONT_CYR[cp-0x430];
    if(cp==0x401||cp==0x451)return FONT_CYR[4];
    if(cp==',')return FONT[44];if(cp=='.')return FONT[46];
    if(cp=='!')return FONT[33];if(cp=='?')return FONT[63];
    if(cp=='-')return FONT[45];if(cp==':')return FONT[58];
    if(cp==';')return FONT[59];if(cp=='(')return FONT[40];
    if(cp==')')return FONT[41];if(cp=='\'')return FONT[39];
    if(cp=='"')return FONT[34];
    return FONT[0];
}
static int textWidth(const char*s){
    int w=0;const unsigned char*p=(const unsigned char*)s;
    while(*p){
        int cp;
        if(*p<0x80){cp=*p;p++;}
        else if((*p&0xE0)==0xC0){cp=((*p&31)<<6)|(p[1]&63);p+=2;}
        else if((*p&0xF0)==0xE0){cp=((*p&15)<<12)|((p[1]&63)<<6)|(p[2]&63);p+=3;}
        else{p++;continue;}
        w+=7;
    }
    return w;
}
static void drawText(const char*s,int x,int y,u32 c){
    const unsigned char*p=(const unsigned char*)s;
    while(*p){
        int cp;
        if(*p<0x80){cp=*p;p++;}
        else if((*p&0xE0)==0xC0){cp=((*p&31)<<6)|(p[1]&63);p+=2;}
        else if((*p&0xF0)==0xE0){cp=((*p&15)<<12)|((p[1]&63)<<6)|(p[2]&63);p+=3;}
        else{p++;continue;}
        const u8*g=getGlyph(cp);
        int i,j;
        for(j=0;j<8;j++){
            for(i=0;i<6;i++){
                if(g[j]&(32>>i)){
                    px(x+i+1,y+j+1,K_SHADOW);
                    px(x+i,y+j,c);
                }
            }
        }
        x+=7;
    }
}
static void drawTextCenter(const char*s,int cx,int y,u32 c){drawText(s,cx-textWidth(s)/2,y,c);}
static void drawTextRight(const char*s,int rx,int y,u32 c){drawText(s,rx-textWidth(s),y,c);}
static void drawTextBig(const char*s,int x,int y,int sc,u32 c,u32 sh){
    const unsigned char*p=(const unsigned char*)s;
    while(*p){
        int cp;
        if(*p<0x80){cp=*p;p++;}
        else if((*p&0xE0)==0xC0){cp=((*p&31)<<6)|(p[1]&63);p+=2;}
        else if((*p&0xF0)==0xE0){cp=((*p&15)<<12)|((p[1]&63)<<6)|(p[2]&63);p+=3;}
        else{p++;continue;}
        const u8*g=getGlyph(cp);
        int i,j;
        for(j=0;j<8;j++){
            for(i=0;i<6;i++){
                if(g[j]&(32>>i)){
                    if(sh)rect(x+i*sc+sc,y+j*sc+sc,sc,sc,sh);
                    rect(x+i*sc,y+j*sc,sc,sc,c);
                }
            }
        }
        x+=7*sc;
    }
}
static void drawTextBigCenter(const char*s,int cx,int y,int sc,u32 c,u32 sh){
    drawTextBig(s,cx-textWidth(s)*sc/2,y,sc,c,sh);
}

/* ── Окна ──────────────────────────────────────────────────────────────── */
static void win(int x,int y,int w,int h){
    shadow(x,y,w,h,3);
    gradRect(x+3,y+3,w-6,h-6,K_PANEL,K_PANEL2);
    frame2(x,y,w,h,K_BORDER,K_BORDER2);
    rect(x+4,y+4,3,3,K_GOLD);rect(x+w-7,y+4,3,3,K_GOLD);
    rect(x+4,y+h-7,3,3,K_GOLD);rect(x+w-7,y+h-7,3,3,K_GOLD);
}
static void bar(int x,int y,int w,int h,int v,int mx,u32 c){
    rect(x-1,y-1,w+2,h+2,K_SHADOW);rect(x,y,w,h,K_BG2);
    if(mx<1)mx=1;if(v<0)v=0;if(v>mx)v=mx;
    int fw=w*v/mx;
    gradRectH(x,y,fw,h,c,K_BG2);
    if(fw>0)rect(x,y,fw,1,K_HIGHLIGHT);
}
static void cursor(int x,int y,u32 c){
    int i;
    for(i=0;i<6;i++){
        int w=i<3?(i+1)*2:(6-i)*2;
        rect(x,y+i,w,1,c);
    }
}

/* ── ГСЧ ───────────────────────────────────────────────────────────────── */
static u32 rngState=0x12345678;
static u32 rng(void){rngState^=rngState<<13;rngState^=rngState>>17;rngState^=rngState<<5;return rngState;}
static int rngInt(int n){return n>0?(int)(rng()%(u32)n):0;}

/* ── Эффекты ───────────────────────────────────────────────────────────── */
typedef struct{int x,y,vx,vy,life,maxLife,size;u32 color;}Particle;
static Particle particles[400];static int nParticles=0;
typedef struct{int x,y,life,maxLife;char text[32];u32 color;int big;}FloatText;
static FloatText floatTexts[30];static int nFloatTexts=0;
static int shakeTime=0,shakeMax=0,shakeAmp=0;
static int flashTime=0,flashMax=0;static u32 flashColor=K_WHITE;
static int tick=0;

static void addParticle(int x,int y,int vx,int vy,int life,u32 c,int size){
    if(nParticles>=400)return;
    particles[nParticles++]=(Particle){x,y,vx,vy,life,life,size,c};
}
static void burst(int x,int y,u32 c,int n,int speed,int life){
    int i;
    for(i=0;i<n;i++){
        int a=rngInt(360);
        int v=speed*(50+rngInt(50))/100;
        addParticle(x,y,(int)(v*sinf(a*0.01745f)),(int)(v*cosf(a*0.01745f)),life,c,rngInt(3)?2:1);
    }
}
static void addFloatText(int x,int y,const char*text,u32 color,int big){
    if(nFloatTexts>=30)return;
    FloatText f;
    f.x=x;f.y=y;f.life=60;f.maxLife=60;f.color=color;f.big=big;
    snprintf(f.text,sizeof f.text,"%s",text);
    floatTexts[nFloatTexts++]=f;
}
static void shake(int amp,int time){shakeAmp=amp;shakeTime=time;shakeMax=time;}
static void flash(u32 c,int time){flashColor=c;flashTime=time;flashMax=time;}
static void updateEffects(void){
    int i;
    for(i=0;i<nParticles;i++){
        Particle*p=&particles[i];
        if(p->life<=0)continue;
        p->life--;p->x+=p->vx/4;p->y+=p->vy/4;p->vy+=1;
    }
    for(i=0;i<nFloatTexts;i++){
        if(floatTexts[i].life>0)floatTexts[i].life--;
    }
    if(shakeTime>0)shakeTime--;
    if(flashTime>0)flashTime--;
}
static void drawEffects(void){
    int i;
    for(i=0;i<nParticles;i++){
        Particle*p=&particles[i];
        if(p->life<=0)continue;
        int alpha=p->life*255/p->maxLife;
        if(alpha<50)continue;
        rect(p->x,p->y,p->size,p->size,p->color);
    }
    for(i=0;i<nFloatTexts;i++){
        FloatText*f=&floatTexts[i];
        if(f->life<=0)continue;
        int yy=f->y-(f->maxLife-f->life)/2;
        if(f->big)drawTextBigCenter(f->text,f->x,yy,2,f->color,K_SHADOW);
        else drawTextCenter(f->text,f->x,yy,f->color);
    }
}
static void resetEffects(void){nParticles=0;nFloatTexts=0;shakeTime=0;flashTime=0;}

/* ── Звук ──────────────────────────────────────────────────────────────── */
static int audCh=-1,audOn=1;
static volatile int audRun=1,sfxReq=0;
static short audBuf[2][256*2] __attribute__((aligned(64)));
enum{SFX_OK=1,SFX_CANCEL,SFX_HIT,SFX_HEAL,SFX_LEVEL,SFX_ITEM,SFX_DOOR,SFX_STEP,SFX_BOSS,SFX_WIN,SFX_LOSE,SFX_PARRY,SFX_DODGE,SFX_CRITICAL,SFX_SECRET,SFX_SHOP};
static void playSfx(int id){if(audOn)sfxReq=id;}
static int audioThread(SceSize args,void*argp){
    u32 t=0;int idx=0;
    (void)args;(void)argp;
    while(audRun){
        short*b=audBuf[idx];
        int i;
        for(i=0;i<256;i++){
            int s=0;
            if(sfxReq){
                static u32 st=0;static int cur=0;
                if(sfxReq!=cur){cur=sfxReq;st=0;sfxReq=0;}
                st++;
                int dur=2000,f=440,f2=440,vol=1000;
                switch(cur){
                case SFX_OK:dur=1500;f=523;f2=1046;break;
                case SFX_CANCEL:dur=1200;f=330;f2=220;break;
                case SFX_HIT:dur=2000;f=200;f2=80;vol=1500;break;
                case SFX_HEAL:dur=3000;f=523;f2=1046;vol=800;break;
                case SFX_LEVEL:dur=4000;f=392;f2=1568;vol=1200;break;
                case SFX_ITEM:dur=1800;f=880;f2=1320;break;
                case SFX_DOOR:dur=2500;f=150;f2=300;vol=1200;break;
                case SFX_STEP:dur=800;f=180;f2=150;vol=400;break;
                case SFX_BOSS:dur=5000;f=100;f2=50;vol=2000;break;
                case SFX_WIN:dur=6000;f=523;f2=2093;vol=1500;break;
                case SFX_LOSE:dur=4000;f=300;f2=100;vol=1800;break;
                case SFX_PARRY:dur=2500;f=1200;f2=1800;vol=1200;break;
                case SFX_DODGE:dur=2000;f=900;f2=600;vol=1000;break;
                case SFX_CRITICAL:dur=3000;f=1500;f2=2400;vol=1800;break;
                case SFX_SECRET:dur=3500;f=660;f2=1320;vol=1400;break;
                case SFX_SHOP:dur=2200;f=784;f2=1175;vol=1100;break;
                }
                if(st<(u32)dur){
                    int ff=f+(int)((long long)(f2-f)*st/dur);
                    if(ff<20)ff=20;
                    int ph=(st*ff/44100)&255;
                    int e=(int)(255-(long long)st*255/dur);
                    s=(ph<128?vol:-vol)*e/256;
                }else{cur=0;sfxReq=0;}
            }
            if(s>20000)s=20000;if(s<-20000)s=-20000;
            b[i*2]=b[i*2+1]=(short)s;
            t++;
        }
        sceKernelDcacheWritebackRange(b,256*2*sizeof(short));
        sceAudioOutputPannedBlocking(audCh,PSP_AUDIO_VOLUME_MAX,PSP_AUDIO_VOLUME_MAX,b);
        idx^=1;
    }
    return 0;
}

/* ── Данные игры ───────────────────────────────────────────────────────── */
typedef struct{
    char name[32];
    int hp,maxHp,mp,maxMp,atk,def,spd,luk,level,xp,xpNext;
    int element;
    int status,statusTurns;
    int skills[6];
    int equipment[3];
    int unlocked;
}Character;
typedef struct{
    char name[32];
    int atk,def,spd,hp,mp,element,type;
    int count;
    int price;
}Item;
typedef struct{
    char name[32];
    int mpCost,power,element,effect,target;
    char desc[64];
}Skill;
typedef struct{
    char name[32];
    int hp,maxHp,atk,def,spd,element;
    int xpReward,goldReward;
    int isBoss;
    int pattern;
    char desc[64];
}Enemy;
typedef struct{
    int x,y;
    int type;
    int data;
    int triggered;
}Tile;
typedef struct{
    char name[32];
    char desc[64];
    int width,height;
    Tile tiles[32*24];
    int enemies[8];
    int enemyCount;
    int music;
    int nextRoom;
    int nextX,nextY;
    int bgColor1,bgColor2;
    int discovered;
}Room;
typedef struct{
    int id;
    char name[32];
    int type;
    int stage;
    char description[128];
    int completed;
    int reward;
    char rewardDesc[64];
}Quest;

static Character chars[MAX_CHARS];
static Character party[3];
static int partySize=3;
static Item items[MAX_ITEMS];
static int itemCount=0;
static Skill skills[MAX_SKILLS];
static int skillCount=0;
static Enemy enemies[MAX_ENEMIES];
static int enemyCount=0;
static Room rooms[MAX_ROOMS];
static int roomCount=0;
static Quest quests[MAX_QUESTS];
static int questCount=0;
static int currentRoom=0;
static int playerX=8,playerY=12;
static int playerDir=0;
static int moveTimer=0;
static int gold=0;
static int playTime=0;
static int gameFlags[32];
static int currentQuest=-1;
static int dialogActive=0;
static int dialogLine=0;
static int dialogMax=0;
static char dialogText[4][64];
static char dialogSpeaker[32];
static int battleActive=0;
static int battleTurn=0;
static int battleCursor=0;
static int battleSubCursor=0;
static int battleState=0;
static int battleEnemy=0;
static int battlePlayer=0;
static int animTimer=0;
static int menuState=0;
static int menuCursor=0;
static int menuSubCursor=0;
static int menuSubmenu=0;
static int cutsceneActive=0;
static int cutsceneFrame=0;
static int cutsceneType=0;
static char cutsceneText[4][64];
static int cutsceneLine=0;
static int cutsceneMax=0;
static int titleState=0;
static int titleCursor=0;
static int gameOverState=0;
static int parryTimer=0;
static int parryZone=0;
static int dodgeTimer=0;
static int shopActive=0;
static int shopCursor=0;
static int secretsFound=0;
static int totalSecrets=8;
static int bossesDefeated=0;
static int itemsBought=0;
static int parriesDone=0;

/* ── Forward declarations ──────────────────────────────────────────────── */
static void startBattle(int enemyId);
static void drawTitle(void);
static void updateTitle(void);
static void drawRoom(void);
static void updateRoom(void);
static void drawBattle(void);
static void updateBattle(void);
static void drawDialog(void);
static void updateDialog(void);
static void drawCutscene(void);
static void updateCutscene(void);
static void drawShop(void);
static void updateShop(void);
static void drawMenu(void);
static void updateMenu(void);
static void saveGame(int slot);
static int loadGame(int slot);
static int hasSave(int slot);

/* ── Инициализация данных ──────────────────────────────────────────────── */
static void initData(void){
    int i;
    /* Персонажи из оригинала */
    snprintf(chars[0].name,sizeof chars[0].name,"Гюстав");
    chars[0].hp=130;chars[0].maxHp=130;chars[0].mp=25;chars[0].maxMp=25;
    chars[0].atk=18;chars[0].def=14;chars[0].spd=7;chars[0].luk=4;
    chars[0].level=1;chars[0].xp=0;chars[0].xpNext=50;chars[0].element=0;
    chars[0].skills[0]=0;chars[0].skills[1]=1;chars[0].skills[2]=2;chars[0].skills[3]=-1;
    chars[0].unlocked=1;
    
    snprintf(chars[1].name,sizeof chars[1].name,"Люн");
    chars[1].hp=95;chars[1].maxHp=95;chars[1].mp=55;chars[1].maxMp=55;
    chars[1].atk=11;chars[1].def=9;chars[1].spd=13;chars[1].luk=9;
    chars[1].level=1;chars[1].xp=0;chars[1].xpNext=50;chars[1].element=2;
    chars[1].skills[0]=3;chars[1].skills[1]=4;chars[1].skills[2]=5;chars[1].skills[3]=-1;
    chars[1].unlocked=1;
    
    snprintf(chars[2].name,sizeof chars[2].name,"Маэль");
    chars[2].hp=105;chars[2].maxHp=105;chars[2].mp=35;chars[2].maxMp=35;
    chars[2].atk=16;chars[2].def=11;chars[2].spd=11;chars[2].luk=7;
    chars[2].level=1;chars[2].xp=0;chars[2].xpNext=50;chars[2].element=1;
    chars[2].skills[0]=6;chars[2].skills[1]=7;chars[2].skills[2]=8;chars[2].skills[3]=-1;
    chars[2].unlocked=1;
    
    snprintf(chars[3].name,sizeof chars[3].name,"Скье");
    chars[3].hp=110;chars[3].maxHp=110;chars[3].mp=40;chars[3].maxMp=40;
    chars[3].atk=14;chars[3].def=13;chars[3].spd=9;chars[3].luk=6;
    chars[3].level=1;chars[3].xp=0;chars[3].xpNext=50;chars[3].element=4;
    chars[3].skills[0]=9;chars[3].skills[1]=10;chars[3].skills[2]=11;chars[3].skills[3]=-1;
    chars[3].unlocked=0;
    
    snprintf(chars[4].name,sizeof chars[4].name,"Монель");
    chars[4].hp=100;chars[4].maxHp=100;chars[4].mp=45;chars[4].maxMp=45;
    chars[4].atk=13;chars[4].def=10;chars[4].spd=10;chars[4].luk=8;
    chars[4].level=1;chars[4].xp=0;chars[4].xpNext=50;chars[4].element=3;
    chars[4].skills[0]=12;chars[4].skills[1]=13;chars[4].skills[2]=14;chars[4].skills[3]=-1;
    chars[4].unlocked=0;
    
    snprintf(chars[5].name,sizeof chars[5].name,"Луна");
    chars[5].hp=85;chars[5].maxHp=85;chars[5].mp=60;chars[5].maxMp=60;
    chars[5].atk=9;chars[5].def=7;chars[5].spd=14;chars[5].luk=10;
    chars[5].level=1;chars[5].xp=0;chars[5].xpNext=50;chars[5].element=5;
    chars[5].skills[0]=15;chars[5].skills[1]=16;chars[5].skills[2]=17;chars[5].skills[3]=-1;
    chars[5].unlocked=0;
    
    for(i=0;i<3;i++){
        party[i]=chars[i];
    }
    partySize=3;
    
    /* Предметы */
    snprintf(items[0].name,sizeof items[0].name,"Зелье");items[0].hp=50;items[0].type=0;items[0].count=5;items[0].price=25;itemCount++;
    snprintf(items[1].name,sizeof items[1].name,"Эфир");items[1].mp=30;items[1].type=1;items[1].count=3;items[1].price=30;itemCount++;
    snprintf(items[2].name,sizeof items[2].name,"Меч");items[2].atk=5;items[2].type=2;items[2].count=1;items[2].price=100;itemCount++;
    snprintf(items[3].name,sizeof items[3].name,"Щит");items[3].def=5;items[3].type=3;items[3].count=1;items[3].price=100;itemCount++;
    snprintf(items[4].name,sizeof items[4].name,"Большое зелье");items[4].hp=120;items[4].type=0;items[4].count=2;items[4].price=60;itemCount++;
    snprintf(items[5].name,sizeof items[5].name,"Большой эфир");items[5].mp=70;items[5].type=1;items[5].count=1;items[5].price=80;itemCount++;
    snprintf(items[6].name,sizeof items[6].name,"Эликсир");items[6].hp=999;items[6].mp=999;items[6].type=4;items[6].count=1;items[6].price=200;itemCount++;
    snprintf(items[7].name,sizeof items[7].name,"Противоядие");items[7].type=5;items[7].count=3;items[7].price=20;itemCount++;
    snprintf(items[8].name,sizeof items[8].name,"Феникс");items[8].type=6;items[8].count=1;items[8].price=150;itemCount++;
    snprintf(items[9].name,sizeof items[9].name,"Ключ");items[9].type=7;items[9].count=0;items[9].price=0;itemCount++;
    snprintf(items[10].name,sizeof items[10].name,"Карта");items[10].type=8;items[10].count=0;items[10].price=0;itemCount++;
    snprintf(items[11].name,sizeof items[11].name,"Амулет");items[11].type=9;items[11].count=0;items[11].price=0;itemCount++;
    
    /* Навыки */
    snprintf(skills[0].name,sizeof skills[0].name,"Удар");skills[0].mpCost=0;skills[0].power=100;skills[0].element=0;skills[0].effect=0;skills[0].target=0;
    snprintf(skills[0].desc,sizeof skills[0].desc,"Обычная атака");skillCount++;
    snprintf(skills[1].name,sizeof skills[1].name,"Защита");skills[1].mpCost=5;skills[1].power=0;skills[1].element=0;skills[1].effect=2;skills[1].target=1;
    snprintf(skills[1].desc,sizeof skills[1].desc,"Увеличивает защиту");skillCount++;
    snprintf(skills[2].name,sizeof skills[2].name,"Перегрузка");skills[2].mpCost=15;skills[2].power=180;skills[2].element=0;skills[2].effect=0;skills[2].target=0;
    snprintf(skills[2].desc,sizeof skills[2].desc,"Мощный удар Гюстава");skillCount++;
    snprintf(skills[3].name,sizeof skills[3].name,"Лёд");skills[3].mpCost=12;skills[3].power=130;skills[3].element=2;skills[3].effect=0;skills[3].target=0;
    snprintf(skills[3].desc,sizeof skills[3].desc,"Атака льдом");skillCount++;
    snprintf(skills[4].name,sizeof skills[4].name,"Лечение");skills[4].mpCost=18;skills[4].power=100;skills[4].element=0;skills[4].effect=1;skills[4].target=1;
    snprintf(skills[4].desc,sizeof skills[4].desc,"Восстанавливает HP");skillCount++;
    snprintf(skills[5].name,sizeof skills[5].name,"Барьер");skills[5].mpCost=22;skills[5].power=0;skills[5].element=2;skills[5].effect=2;skills[5].target=1;
    snprintf(skills[5].desc,sizeof skills[5].desc,"Защитный барьер");skillCount++;
    snprintf(skills[6].name,sizeof skills[6].name,"Огонь");skills[6].mpCost=14;skills[6].power=140;skills[6].element=1;skills[6].effect=0;skills[6].target=0;
    snprintf(skills[6].desc,sizeof skills[6].desc,"Атака огнём");skillCount++;
    snprintf(skills[7].name,sizeof skills[7].name,"Молния");skills[7].mpCost=20;skills[7].power=160;skills[7].element=3;skills[7].effect=0;skills[7].target=0;
    snprintf(skills[7].desc,sizeof skills[7].desc,"Атака молнией");skillCount++;
    snprintf(skills[8].name,sizeof skills[8].name,"Ярость");skills[8].mpCost=28;skills[8].power=220;skills[8].element=1;skills[8].effect=0;skills[8].target=0;
    snprintf(skills[8].desc,sizeof skills[8].desc,"Мощная огненная атака");skillCount++;
    snprintf(skills[9].name,sizeof skills[9].name,"Скульптура");skills[9].mpCost=16;skills[9].power=150;skills[9].element=4;skills[9].effect=0;skills[9].target=0;
    snprintf(skills[9].desc,sizeof skills[9].desc,"Атака землёй Скье");skillCount++;
    snprintf(skills[10].name,sizeof skills[10].name,"Каменная кожа");skills[10].mpCost=20;skills[10].power=0;skills[10].element=4;skills[10].effect=2;skills[10].target=1;
    snprintf(skills[10].desc,sizeof skills[10].desc,"Защита землёй");skillCount++;
    snprintf(skills[11].name,sizeof skills[11].name,"Землетрясение");skills[11].mpCost=30;skills[11].power=200;skills[11].element=4;skills[11].effect=0;skills[11].target=2;
    snprintf(skills[11].desc,sizeof skills[11].desc,"Урон всем врагам");skillCount++;
    snprintf(skills[12].name,sizeof skills[12].name,"Мазок");skills[12].mpCost=14;skills[12].power=140;skills[12].element=3;skills[12].effect=0;skills[12].target=0;
    snprintf(skills[12].desc,sizeof skills[12].desc,"Атака краской Монель");skillCount++;
    snprintf(skills[13].name,sizeof skills[13].name,"Палитра");skills[13].mpCost=18;skills[13].power=0;skills[13].element=3;skills[13].effect=3;skills[13].target=0;
    snprintf(skills[13].desc,sizeof skills[13].desc,"Ослабляет врага");skillCount++;
    snprintf(skills[14].name,sizeof skills[14].name,"Шедевр");skills[14].mpCost=32;skills[14].power=240;skills[14].element=3;skills[14].effect=0;skills[14].target=0;
    snprintf(skills[14].desc,sizeof skills[14].desc,"Мощная атака");skillCount++;
    snprintf(skills[15].name,sizeof skills[15].name,"Лунный свет");skills[15].mpCost=16;skills[15].power=150;skills[15].element=5;skills[15].effect=0;skills[15].target=0;
    snprintf(skills[15].desc,sizeof skills[15].desc,"Атака луной");skillCount++;
    snprintf(skills[16].name,sizeof skills[16].name,"Благословение");skills[16].mpCost=22;skills[16].power=120;skills[16].element=5;skills[16].effect=1;skills[16].target=3;
    snprintf(skills[16].desc,sizeof skills[16].desc,"Лечит всю партию");skillCount++;
    snprintf(skills[17].name,sizeof skills[17].name,"Затмение");skills[17].mpCost=35;skills[17].power=260;skills[17].element=5;skills[17].effect=0;skills[17].target=0;
    snprintf(skills[17].desc,sizeof skills[17].desc,"Мощнейшая атака");skillCount++;
    
    /* Враги */
    snprintf(enemies[0].name,sizeof enemies[0].name,"Слизень");enemies[0].hp=35;enemies[0].maxHp=35;enemies[0].atk=9;enemies[0].def=5;enemies[0].spd=6;enemies[0].xpReward=25;enemies[0].goldReward=12;enemies[0].isBoss=0;enemies[0].pattern=0;
    snprintf(enemies[0].desc,sizeof enemies[0].desc,"Обычный слизень");enemyCount++;
    snprintf(enemies[1].name,sizeof enemies[1].name,"Летучая мышь");enemies[1].hp=28;enemies[1].maxHp=28;enemies[1].atk=11;enemies[1].def=3;enemies[1].spd=13;enemies[1].xpReward=30;enemies[1].goldReward=18;enemies[1].isBoss=0;enemies[1].pattern=1;
    snprintf(enemies[1].desc,sizeof enemies[1].desc,"Быстрая мышь");enemyCount++;
    snprintf(enemies[2].name,sizeof enemies[2].name,"Скелет");enemies[2].hp=55;enemies[2].maxHp=55;enemies[2].atk=16;enemies[2].def=11;enemies[2].spd=8;enemies[2].xpReward=45;enemies[2].goldReward=28;enemies[2].isBoss=0;enemies[2].pattern=2;
    snprintf(enemies[2].desc,sizeof enemies[2].desc,"Нежить");enemyCount++;
    snprintf(enemies[3].name,sizeof enemies[3].name,"Страж");enemies[3].hp=220;enemies[3].maxHp=220;enemies[3].atk=28;enemies[3].def=16;enemies[3].spd=10;enemies[3].xpReward=250;enemies[3].goldReward=120;enemies[3].isBoss=1;enemies[3].pattern=3;
    snprintf(enemies[3].desc,sizeof enemies[3].desc,"Древний страж");enemyCount++;
    snprintf(enemies[4].name,sizeof enemies[4].name,"Тёмный маг");enemies[4].hp=85;enemies[4].maxHp=85;enemies[4].atk=22;enemies[4].def=9;enemies[4].spd=11;enemies[4].xpReward=70;enemies[4].goldReward=45;enemies[4].isBoss=0;enemies[4].pattern=4;
    snprintf(enemies[4].desc,sizeof enemies[4].desc,"Тёмный волшебник");enemyCount++;
    snprintf(enemies[5].name,sizeof enemies[5].name,"Дракон");enemies[5].hp=350;enemies[5].maxHp=350;enemies[5].atk=38;enemies[5].def=22;enemies[5].spd=13;enemies[5].xpReward=600;enemies[5].goldReward=350;enemies[5].isBoss=1;enemies[5].pattern=5;
    snprintf(enemies[5].desc,sizeof enemies[5].desc,"Древний дракон");enemyCount++;
    snprintf(enemies[6].name,sizeof enemies[6].name,"Неврон");enemies[6].hp=45;enemies[6].maxHp=45;enemies[6].atk=14;enemies[6].def=7;enemies[6].spd=9;enemies[6].xpReward=35;enemies[6].goldReward=20;enemies[6].isBoss=0;enemies[6].pattern=6;
    snprintf(enemies[6].desc,sizeof enemies[6].desc,"Разумная краска");enemyCount++;
    snprintf(enemies[7].name,sizeof enemies[7].name,"Жестраль");enemies[7].hp=180;enemies[7].maxHp=180;enemies[7].atk=24;enemies[7].def=14;enemies[7].spd=11;enemies[7].xpReward=180;enemies[7].goldReward=90;enemies[7].isBoss=1;enemies[7].pattern=7;
    snprintf(enemies[7].desc,sizeof enemies[7].desc,"Страж порога");enemyCount++;
    snprintf(enemies[8].name,sizeof enemies[8].name,"Сирена");enemies[8].hp=240;enemies[8].maxHp=240;enemies[8].atk=30;enemies[8].def=12;enemies[8].spd=14;enemies[8].xpReward=300;enemies[8].goldReward=150;enemies[8].isBoss=1;enemies[8].pattern=8;
    snprintf(enemies[8].desc,sizeof enemies[8].desc,"Поющая в лесу");enemyCount++;
    snprintf(enemies[9].name,sizeof enemies[9].name,"Хрома-зверь");enemies[9].hp=160;enemies[9].maxHp=160;enemies[9].atk=26;enemies[9].def=10;enemies[9].spd=15;enemies[9].xpReward=200;enemies[9].goldReward=100;enemies[9].isBoss=1;enemies[9].pattern=9;
    snprintf(enemies[9].desc,sizeof enemies[9].desc,"Хроматический зверь");enemyCount++;
    snprintf(enemies[10].name,sizeof enemies[10].name,"Художница");enemies[10].hp=500;enemies[10].maxHp=500;enemies[10].atk=42;enemies[10].def=20;enemies[10].spd=12;enemies[10].xpReward=1000;enemies[10].goldReward=500;enemies[10].isBoss=1;enemies[10].pattern=10;
    snprintf(enemies[10].desc,sizeof enemies[10].desc,"Финальный босс");enemyCount++;
    
    /* Комнаты */
    snprintf(rooms[0].name,sizeof rooms[0].name,"Деревня Люмьер");
    snprintf(rooms[0].desc,sizeof rooms[0].desc,"Тихая деревня у подножия гор");
    rooms[0].width=24;rooms[0].height=18;rooms[0].music=0;rooms[0].nextRoom=-1;
    rooms[0].bgColor1=RGB(20,30,50);rooms[0].bgColor2=RGB(30,40,60);
    rooms[0].discovered=1;
    for(i=0;i<24*18;i++){rooms[0].tiles[i].type=0;rooms[0].tiles[i].triggered=0;}
    for(i=0;i<24;i++){rooms[0].tiles[i].type=1;rooms[0].tiles[i+17*24].type=1;}
    for(i=0;i<18;i++){rooms[0].tiles[i*24].type=1;rooms[0].tiles[i*24+23].type=1;}
    rooms[0].tiles[8*24+12].type=6;rooms[0].tiles[8*24+12].data=1;rooms[0].nextRoom=1;rooms[0].nextX=12;rooms[0].nextY=16;
    rooms[0].tiles[5*24+6].type=4;rooms[0].tiles[5*24+6].data=0;
    rooms[0].tiles[14*24+6].type=4;rooms[0].tiles[14*24+6].data=1;
    rooms[0].tiles[10*24+18].type=4;rooms[0].tiles[10*24+18].data=2;
    rooms[0].tiles[18*24+14].type=3;rooms[0].tiles[18*24+14].data=0;
    rooms[0].tiles[3*24+3].type=7;
    rooms[0].tiles[20*24+10].type=10;rooms[0].tiles[20*24+10].data=0;
    roomCount++;
    
    snprintf(rooms[1].name,sizeof rooms[1].name,"Летающие воды");
    snprintf(rooms[1].desc,sizeof rooms[1].desc,"Вода висит в воздухе");
    rooms[1].width=28;rooms[1].height=20;rooms[1].music=1;rooms[1].nextRoom=-1;
    rooms[1].bgColor1=RGB(10,30,50);rooms[1].bgColor2=RGB(20,50,70);
    rooms[1].discovered=0;
    for(i=0;i<28*20;i++){rooms[1].tiles[i].type=0;rooms[1].tiles[i].triggered=0;}
    for(i=0;i<28;i++){rooms[1].tiles[i].type=1;rooms[1].tiles[i+19*28].type=1;}
    for(i=0;i<20;i++){rooms[1].tiles[i*28].type=1;rooms[1].tiles[i*28+27].type=1;}
    rooms[1].tiles[8*28+12].type=6;rooms[1].tiles[8*28+12].data=0;rooms[1].nextRoom=0;rooms[1].nextX=8;rooms[1].nextY=11;
    rooms[1].tiles[17*28+14].type=6;rooms[1].tiles[17*28+14].data=1;rooms[1].nextRoom=2;rooms[1].nextX=12;rooms[1].nextY=2;
    rooms[1].enemies[0]=0;rooms[1].enemies[1]=1;rooms[1].enemies[2]=6;rooms[1].enemyCount=3;
    rooms[1].tiles[7*28+7].type=3;rooms[1].tiles[7*28+7].data=1;
    rooms[1].tiles[20*28+16].type=3;rooms[1].tiles[20*28+16].data=2;
    rooms[1].tiles[12*28+10].type=5;rooms[1].tiles[12*28+10].data=0;
    rooms[1].tiles[22*28+5].type=9;rooms[1].tiles[22*28+5].data=3;
    roomCount++;
    
    snprintf(rooms[2].name,sizeof rooms[2].name,"Лагерь у вод");
    snprintf(rooms[2].desc,sizeof rooms[2].desc,"Место отдыха экспедиции");
    rooms[2].width=20;rooms[2].height=16;rooms[2].music=4;rooms[2].nextRoom=-1;
    rooms[2].bgColor1=RGB(30,20,10);rooms[2].bgColor2=RGB(50,30,20);
    rooms[2].discovered=0;
    for(i=0;i<20*16;i++){rooms[2].tiles[i].type=0;rooms[2].tiles[i].triggered=0;}
    for(i=0;i<20;i++){rooms[2].tiles[i].type=1;rooms[2].tiles[i+15*20].type=1;}
    for(i=0;i<16;i++){rooms[2].tiles[i*20].type=1;rooms[2].tiles[i*20+19].type=1;}
    rooms[2].tiles[2*20+10].type=6;rooms[2].tiles[2*20+10].data=1;rooms[2].nextRoom=1;rooms[2].nextX=17;rooms[2].nextY=13;
    rooms[2].tiles[13*20+10].type=6;rooms[2].tiles[13*20+10].data=2;rooms[2].nextRoom=3;rooms[2].nextX=10;rooms[2].nextY=2;
    rooms[2].tiles[8*20+5].type=4;rooms[2].tiles[8*20+5].data=3;
    rooms[2].tiles[10*20+15].type=10;rooms[2].tiles[10*20+15].data=1;
    rooms[2].tiles[5*20+5].type=7;
    roomCount++;
    
    snprintf(rooms[3].name,sizeof rooms[3].name,"Древнее святилище");
    snprintf(rooms[3].desc,sizeof rooms[3].desc,"Руины древней цивилизации");
    rooms[3].width=26;rooms[3].height=18;rooms[3].music=2;rooms[3].nextRoom=-1;
    rooms[3].bgColor1=RGB(40,30,50);rooms[3].bgColor2=RGB(60,40,70);
    rooms[3].discovered=0;
    for(i=0;i<26*18;i++){rooms[3].tiles[i].type=0;rooms[3].tiles[i].triggered=0;}
    for(i=0;i<26;i++){rooms[3].tiles[i].type=1;rooms[3].tiles[i+17*26].type=1;}
    for(i=0;i<18;i++){rooms[3].tiles[i*26].type=1;rooms[3].tiles[i*26+25].type=1;}
    rooms[3].tiles[2*26+13].type=6;rooms[3].tiles[2*26+13].data=2;rooms[3].nextRoom=2;rooms[3].nextX=13;rooms[3].nextY=14;
    rooms[3].tiles[15*26+13].type=6;rooms[3].tiles[15*26+13].data=3;rooms[3].nextRoom=4;rooms[3].nextX=10;rooms[3].nextY=2;
    rooms[3].enemies[0]=2;rooms[3].enemies[1]=4;rooms[3].enemies[2]=6;rooms[3].enemyCount=3;
    rooms[3].tiles[8*26+8].type=3;rooms[3].tiles[8*26+8].data=4;
    rooms[3].tiles[18*26+18].type=3;rooms[3].tiles[18*26+18].data=5;
    rooms[3].tiles[12*26+12].type=5;rooms[3].tiles[12*26+12].data=1;
    rooms[3].tiles[5*26+20].type=9;rooms[3].tiles[5*26+20].data=4;
    roomCount++;
    
    snprintf(rooms[4].name,sizeof rooms[4].name,"Порог стража");
    snprintf(rooms[4].desc,sizeof rooms[4].desc,"Жестраль преграждает путь");
    rooms[4].width=22;rooms[4].height=16;rooms[4].music=5;rooms[4].nextRoom=-1;
    rooms[4].bgColor1=RGB(50,20,30);rooms[4].bgColor2=RGB(70,30,40);
    rooms[4].discovered=0;
    for(i=0;i<22*16;i++){rooms[4].tiles[i].type=0;rooms[4].tiles[i].triggered=0;}
    for(i=0;i<22;i++){rooms[4].tiles[i].type=1;rooms[4].tiles[i+15*22].type=1;}
    for(i=0;i<16;i++){rooms[4].tiles[i*22].type=1;rooms[4].tiles[i*22+21].type=1;}
    rooms[4].tiles[2*22+11].type=6;rooms[4].tiles[2*22+11].data=3;rooms[4].nextRoom=3;rooms[4].nextX=15;rooms[4].nextY=14;
    rooms[4].tiles[13*22+11].type=6;rooms[4].tiles[13*22+11].data=4;rooms[4].nextRoom=5;rooms[4].nextX=10;rooms[4].nextY=2;
    rooms[4].enemies[0]=7;rooms[4].enemyCount=1;
    rooms[4].tiles[2*22+11].type=5;rooms[4].tiles[2*22+11].data=2;
    rooms[4].tiles[10*22+5].type=9;rooms[4].tiles[10*22+5].data=5;
    roomCount++;
    
    snprintf(rooms[5].name,sizeof rooms[5].name,"Красные леса");
    snprintf(rooms[5].desc,sizeof rooms[5].desc,"Лес, перекрашиваемый каждый год");
    rooms[5].width=30;rooms[5].height=22;rooms[5].music=6;rooms[5].nextRoom=-1;
    rooms[5].bgColor1=RGB(60,20,20);rooms[5].bgColor2=RGB(80,30,30);
    rooms[5].discovered=0;
    for(i=0;i<30*22;i++){rooms[5].tiles[i].type=0;rooms[5].tiles[i].triggered=0;}
    for(i=0;i<30;i++){rooms[5].tiles[i].type=1;rooms[5].tiles[i+21*30].type=1;}
    for(i=0;i<22;i++){rooms[5].tiles[i*30].type=1;rooms[5].tiles[i*30+29].type=1;}
    rooms[5].tiles[2*30+15].type=6;rooms[5].tiles[2*30+15].data=4;rooms[5].nextRoom=4;rooms[5].nextX=13;rooms[5].nextY=14;
    rooms[5].tiles[19*30+15].type=6;rooms[5].tiles[19*30+15].data=5;rooms[5].nextRoom=6;rooms[5].nextX=12;rooms[5].nextY=2;
    rooms[5].enemies[0]=1;rooms[5].enemies[1]=4;rooms[5].enemies[2]=8;rooms[5].enemyCount=3;
    rooms[5].tiles[10*30+10].type=3;rooms[5].tiles[10*30+10].data=6;
    rooms[5].tiles[22*30+20].type=3;rooms[5].tiles[22*30+20].data=7;
    rooms[5].tiles[15*30+15].type=5;rooms[5].tiles[15*30+15].data=3;
    rooms[5].tiles[8*30+25].type=9;rooms[5].tiles[8*30+25].data=6;
    rooms[5].tiles[18*30+8].type=10;rooms[5].tiles[18*30+8].data=2;
    roomCount++;
    
    snprintf(rooms[6].name,sizeof rooms[6].name,"Лагерь у монолита");
    snprintf(rooms[6].desc,sizeof rooms[6].desc,"Последний привал");
    rooms[6].width=20;rooms[6].height=16;rooms[6].music=4;rooms[6].nextRoom=-1;
    rooms[6].bgColor1=RGB(30,20,40);rooms[6].bgColor2=RGB(50,30,60);
    rooms[6].discovered=0;
    for(i=0;i<20*16;i++){rooms[6].tiles[i].type=0;rooms[6].tiles[i].triggered=0;}
    for(i=0;i<20;i++){rooms[6].tiles[i].type=1;rooms[6].tiles[i+15*20].type=1;}
    for(i=0;i<16;i++){rooms[6].tiles[i*20].type=1;rooms[6].tiles[i*20+19].type=1;}
    rooms[6].tiles[2*20+10].type=6;rooms[6].tiles[2*20+10].data=5;rooms[6].nextRoom=5;rooms[6].nextX=19;rooms[6].nextY=14;
    rooms[6].tiles[13*20+10].type=6;rooms[6].tiles[13*20+10].data=6;rooms[6].nextRoom=7;rooms[6].nextX=10;rooms[6].nextY=2;
    rooms[6].tiles[8*20+5].type=4;rooms[6].tiles[8*20+5].data=4;
    rooms[6].tiles[10*20+15].type=10;rooms[6].tiles[10*20+15].data=3;
    rooms[6].tiles[5*20+5].type=7;
    roomCount++;
    
    snprintf(rooms[7].name,sizeof rooms[7].name,"Стёртый берег");
    snprintf(rooms[7].desc,sizeof rooms[7].desc,"Половина берега стёрта с холста");
    rooms[7].width=28;rooms[7].height=20;rooms[7].music=7;rooms[7].nextRoom=-1;
    rooms[7].bgColor1=RGB(40,30,50);rooms[7].bgColor2=RGB(60,40,70);
    rooms[7].discovered=0;
    for(i=0;i<28*20;i++){rooms[7].tiles[i].type=0;rooms[7].tiles[i].triggered=0;}
    for(i=0;i<28;i++){rooms[7].tiles[i].type=1;rooms[7].tiles[i+19*28].type=1;}
    for(i=0;i<20;i++){rooms[7].tiles[i*28].type=1;rooms[7].tiles[i*28+27].type=1;}
    rooms[7].tiles[2*28+14].type=6;rooms[7].tiles[2*28+14].data=6;rooms[7].nextRoom=6;rooms[7].nextX=13;rooms[7].nextY=14;
    rooms[7].tiles[17*28+14].type=6;rooms[7].tiles[17*28+14].data=7;rooms[7].nextRoom=8;rooms[7].nextX=10;rooms[7].nextY=2;
    rooms[7].enemies[0]=2;rooms[7].enemies[1]=4;rooms[7].enemies[2]=9;rooms[7].enemyCount=3;
    rooms[7].tiles[12*28+12].type=3;rooms[7].tiles[12*28+12].data=8;
    rooms[7].tiles[20*28+22].type=3;rooms[7].tiles[20*28+22].data=9;
    rooms[7].tiles[14*28+14].type=5;rooms[7].tiles[14*28+14].data=4;
    rooms[7].tiles[6*28+24].type=9;rooms[7].tiles[6*28+24].data=7;
    roomCount++;
    
    snprintf(rooms[8].name,sizeof rooms[8].name,"Подножие монолита");
    snprintf(rooms[8].desc,sizeof rooms[8].desc,"Свежая краска на монолите");
    rooms[8].width=24;rooms[8].height=18;rooms[8].music=8;rooms[8].nextRoom=-1;
    rooms[8].bgColor1=RGB(50,20,40);rooms[8].bgColor2=RGB(70,30,60);
    rooms[8].discovered=0;
    for(i=0;i<24*18;i++){rooms[8].tiles[i].type=0;rooms[8].tiles[i].triggered=0;}
    for(i=0;i<24;i++){rooms[8].tiles[i].type=1;rooms[8].tiles[i+17*24].type=1;}
    for(i=0;i<18;i++){rooms[8].tiles[i*24].type=1;rooms[8].tiles[i*24+23].type=1;}
    rooms[8].tiles[2*24+12].type=6;rooms[8].tiles[2*24+12].data=7;rooms[8].nextRoom=7;rooms[8].nextX=17;rooms[8].nextY=16;
    rooms[8].tiles[15*24+12].type=6;rooms[8].tiles[15*24+12].data=8;rooms[8].nextRoom=9;rooms[8].nextX=10;rooms[8].nextY=2;
    rooms[8].tiles[10*24+12].type=5;rooms[8].tiles[10*24+12].data=5;
    rooms[8].tiles[8*24+8].type=9;rooms[8].tiles[8*24+8].data=8;
    roomCount++;
    
    snprintf(rooms[9].name,sizeof rooms[9].name,"Логово Художницы");
    snprintf(rooms[9].desc,sizeof rooms[9].desc,"Финальная битва");
    rooms[9].width=26;rooms[9].height=20;rooms[9].music=9;rooms[9].nextRoom=-1;
    rooms[9].bgColor1=RGB(80,20,40);rooms[9].bgColor2=RGB(100,30,60);
    rooms[9].discovered=0;
    for(i=0;i<26*20;i++){rooms[9].tiles[i].type=0;rooms[9].tiles[i].triggered=0;}
    for(i=0;i<26;i++){rooms[9].tiles[i].type=1;rooms[9].tiles[i+19*26].type=1;}
    for(i=0;i<20;i++){rooms[9].tiles[i*26].type=1;rooms[9].tiles[i*26+25].type=1;}
    rooms[9].tiles[2*26+13].type=6;rooms[9].tiles[2*26+13].data=8;rooms[9].nextRoom=8;rooms[9].nextX=15;rooms[9].nextY=16;
    rooms[9].enemies[0]=10;rooms[9].enemyCount=1;
    rooms[9].tiles[10*26+13].type=5;rooms[9].tiles[10*26+13].data=6;
    roomCount++;
    
    snprintf(rooms[10].name,sizeof rooms[10].name,"Мастерская Скье");
    snprintf(rooms[10].desc,sizeof rooms[10].desc,"Секретная комната скульптора");
    rooms[10].width=16;rooms[10].height=12;rooms[10].music=10;rooms[10].nextRoom=-1;
    rooms[10].bgColor1=RGB(60,50,40);rooms[10].bgColor2=RGB(80,70,60);
    rooms[10].discovered=0;
    for(i=0;i<16*12;i++){rooms[10].tiles[i].type=0;rooms[10].tiles[i].triggered=0;}
    for(i=0;i<16;i++){rooms[10].tiles[i].type=1;rooms[10].tiles[i+11*16].type=1;}
    for(i=0;i<12;i++){rooms[10].tiles[i*16].type=1;rooms[10].tiles[i*16+15].type=1;}
    rooms[10].tiles[10*16+8].type=6;rooms[10].tiles[10*16+8].data=99;rooms[10].nextRoom=1;rooms[10].nextX=22;rooms[10].nextY=5;
    rooms[10].tiles[5*16+8].type=4;rooms[10].tiles[5*16+8].data=5;
    rooms[10].tiles[8*16+8].type=3;rooms[10].tiles[8*16+8].data=10;
    roomCount++;
    
    snprintf(rooms[11].name,sizeof rooms[11].name,"Лунное святилище");
    snprintf(rooms[11].desc,sizeof rooms[11].desc,"Секретное место Луны");
    rooms[11].width=16;rooms[11].height=12;rooms[11].music=11;rooms[11].nextRoom=-1;
    rooms[11].bgColor1=RGB(20,20,60);rooms[11].bgColor2=RGB(40,40,80);
    rooms[11].discovered=0;
    for(i=0;i<16*12;i++){rooms[11].tiles[i].type=0;rooms[11].tiles[i].triggered=0;}
    for(i=0;i<16;i++){rooms[11].tiles[i].type=1;rooms[11].tiles[i+11*16].type=1;}
    for(i=0;i<12;i++){rooms[11].tiles[i*16].type=1;rooms[11].tiles[i*16+15].type=1;}
    rooms[11].tiles[10*16+8].type=6;rooms[11].tiles[10*16+8].data=99;rooms[11].nextRoom=7;rooms[11].nextX=6;rooms[11].nextY=24;
    rooms[11].tiles[5*16+8].type=4;rooms[11].tiles[5*16+8].data=6;
    rooms[11].tiles[8*16+8].type=3;rooms[11].tiles[8*16+8].data=11;
    roomCount++;
    
    /* Квесты */
    snprintf(quests[0].name,sizeof quests[0].name,"Начало пути");
    quests[0].type=0;quests[0].stage=0;quests[0].completed=0;quests[0].reward=100;
    snprintf(quests[0].description,sizeof quests[0].description,"Поговори со старейшиной в деревне");
    snprintf(quests[0].rewardDesc,sizeof quests[0].rewardDesc,"100 золота");
    questCount++;
    
    snprintf(quests[1].name,sizeof quests[1].name,"Тёмный лес");
    quests[1].type=0;quests[1].stage=0;quests[1].completed=0;quests[1].reward=200;
    snprintf(quests[1].description,sizeof quests[1].description,"Исследуй лес и найди пещеру");
    snprintf(quests[1].rewardDesc,sizeof quests[1].rewardDesc,"200 золота, Большое зелье");
    questCount++;
    
    snprintf(quests[2].name,sizeof quests[2].name,"Пещера теней");
    quests[2].type=0;quests[2].stage=0;quests[2].completed=0;quests[2].reward=300;
    snprintf(quests[2].description,sizeof quests[2].description,"Пройди через пещеру к логову стража");
    snprintf(quests[2].rewardDesc,sizeof quests[2].rewardDesc,"300 золота, Эликсир");
    questCount++;
    
    snprintf(quests[3].name,sizeof quests[3].name,"Победи стража");
    quests[3].type=0;quests[3].stage=0;quests[3].completed=0;quests[3].reward=500;
    snprintf(quests[3].description,sizeof quests[3].description,"Одолей стража в логове");
    snprintf(quests[3].rewardDesc,sizeof quests[3].rewardDesc,"500 золота, Разблокировка Скье");
    questCount++;
    
    snprintf(quests[4].name,sizeof quests[4].name,"Красные леса");
    quests[4].type=0;quests[4].stage=0;quests[4].completed=0;quests[4].reward=400;
    snprintf(quests[4].description,sizeof quests[4].description,"Переживи песни Сирены");
    snprintf(quests[4].rewardDesc,sizeof quests[4].rewardDesc,"400 золота, Феникс");
    questCount++;
    
    snprintf(quests[5].name,sizeof quests[5].name,"Стёртый берег");
    quests[5].type=0;quests[5].stage=0;quests[5].completed=0;quests[5].reward=600;
    snprintf(quests[5].description,sizeof quests[5].description,"Дойди до подножия монолита");
    snprintf(quests[5].rewardDesc,sizeof quests[5].rewardDesc,"600 золота, Большой эфир");
    questCount++;
    
    snprintf(quests[6].name,sizeof quests[6].name,"Художница");
    quests[6].type=0;quests[6].stage=0;quests[6].completed=0;quests[6].reward=1000;
    snprintf(quests[6].description,sizeof quests[6].description,"Сотри число 33");
    snprintf(quests[6].rewardDesc,sizeof quests[6].rewardDesc,"1000 золота, Победа!");
    questCount++;
    
    snprintf(quests[7].name,sizeof quests[7].name,"Тайна Скье");
    quests[7].type=2;quests[7].stage=0;quests[7].completed=0;quests[7].reward=150;
    snprintf(quests[7].description,sizeof quests[7].description,"Найди секретную комнату Скье");
    snprintf(quests[7].rewardDesc,sizeof quests[7].rewardDesc,"150 золота, Разблокировка Скье");
    questCount++;
    
    snprintf(quests[8].name,sizeof quests[8].name,"Тайна Луны");
    quests[8].type=2;quests[8].stage=0;quests[8].completed=0;quests[8].reward=150;
    snprintf(quests[8].description,sizeof quests[8].description,"Найди лунное святилище");
    snprintf(quests[8].rewardDesc,sizeof quests[8].rewardDesc,"150 золота, Разблокировка Луны");
    questCount++;
    
    snprintf(quests[9].name,sizeof quests[9].name,"Коллекционер");
    quests[9].type=1;quests[9].stage=0;quests[9].completed=0;quests[9].reward=200;
    snprintf(quests[9].description,sizeof quests[9].description,"Найди все 8 секретов");
    snprintf(quests[9].rewardDesc,sizeof quests[9].rewardDesc,"200 золота, Эликсир x3");
    questCount++;
    
    snprintf(quests[10].name,sizeof quests[10].name,"Торговец");
    quests[10].type=1;quests[10].stage=0;quests[10].completed=0;quests[10].reward=100;
    snprintf(quests[10].description,sizeof quests[10].description,"Купи 10 предметов у торговцев");
    snprintf(quests[10].rewardDesc,sizeof quests[10].rewardDesc,"100 золота, Скидка");
    questCount++;
    
    snprintf(quests[11].name,sizeof quests[11].name,"Охотник на боссов");
    quests[11].type=1;quests[11].stage=0;quests[11].completed=0;quests[11].reward=500;
    snprintf(quests[11].description,sizeof quests[11].description,"Победи всех 10 боссов");
    snprintf(quests[11].rewardDesc,sizeof quests[11].rewardDesc,"500 золота, Титул");
    questCount++;
    
    snprintf(quests[12].name,sizeof quests[12].name,"Исследователь");
    quests[12].type=1;quests[12].stage=0;quests[12].completed=0;quests[12].reward=300;
    snprintf(quests[12].description,sizeof quests[12].description,"Открой все 12 локаций");
    snprintf(quests[12].rewardDesc,sizeof quests[12].rewardDesc,"300 золота, Карта");
    questCount++;
    
    snprintf(quests[13].name,sizeof quests[13].name,"Мастер парирования");
    quests[13].type=1;quests[13].stage=0;quests[13].completed=0;quests[13].reward=250;
    snprintf(quests[13].description,sizeof quests[13].description,"Паррируй 50 атак");
    snprintf(quests[13].rewardDesc,sizeof quests[13].rewardDesc,"250 золота, Ускорение");
    questCount++;
    
    snprintf(quests[14].name,sizeof quests[14].name,"Богач");
    quests[14].type=1;quests[14].stage=0;quests[14].completed=0;quests[14].reward=400;
    snprintf(quests[14].description,sizeof quests[14].description,"Накопи 5000 золота");
    snprintf(quests[14].rewardDesc,sizeof quests[14].rewardDesc,"400 золота, Безконный кошель");
    questCount++;
    
    snprintf(quests[15].name,sizeof quests[15].name,"Легенда");
    quests[15].type=1;quests[15].stage=0;quests[15].completed=0;quests[15].reward=1000;
    snprintf(quests[15].description,sizeof quests[15].description,"Выполни все квесты");
    snprintf(quests[15].rewardDesc,sizeof quests[15].rewardDesc,"1000 золота, Титул Легенды");
    questCount++;
}

/* ── Сохранение/загрузка ───────────────────────────────────────────────── */
typedef struct{
    int version;
    Character chars[MAX_CHARS];
    Character party[3];
    int partySize;
    int gold;
    int playTime;
    int currentRoom;
    int playerX,playerY;
    int gameFlags[32];
    Quest quests[MAX_QUESTS];
    int questCount;
    Item items[MAX_ITEMS];
    int itemCount;
    int secretsFound;
    int roomDiscovered[MAX_ROOMS];
}SaveData;

static void saveGame(int slot){
    char path[64];
    SaveData data;
    SceUID f;
    int i;
    snprintf(path,sizeof path,"%s/SAVE%d.DAT",SAVE_SLOT,slot);
    sceIoMkdir(SAVE_SLOT,0777);
    data.version=1;
    memcpy(data.chars,chars,sizeof chars);
    memcpy(data.party,party,sizeof party);
    data.partySize=partySize;
    data.gold=gold;
    data.playTime=playTime;
    data.currentRoom=currentRoom;
    data.playerX=playerX;
    data.playerY=playerY;
    memcpy(data.gameFlags,gameFlags,sizeof gameFlags);
    memcpy(data.quests,quests,sizeof quests);
    data.questCount=questCount;
    memcpy(data.items,items,sizeof items);
    data.itemCount=itemCount;
    data.secretsFound=secretsFound;
    for(i=0;i<MAX_ROOMS;i++)data.roomDiscovered[i]=rooms[i].discovered;
    f=sceIoOpen(path,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_TRUNC,0777);
    if(f>=0){sceIoWrite(f,&data,sizeof data);sceIoClose(f);}
}
static int loadGame(int slot){
    char path[64];
    SaveData data;
    SceUID f;
    int i;
    snprintf(path,sizeof path,"%s/SAVE%d.DAT",SAVE_SLOT,slot);
    f=sceIoOpen(path,PSP_O_RDONLY,0777);
    if(f<0)return 0;
    if(sceIoRead(f,&data,sizeof data)!=sizeof data){sceIoClose(f);return 0;}
    sceIoClose(f);
    if(data.version!=1)return 0;
    memcpy(chars,data.chars,sizeof chars);
    memcpy(party,data.party,sizeof party);
    partySize=data.partySize;
    gold=data.gold;
    playTime=data.playTime;
    currentRoom=data.currentRoom;
    playerX=data.playerX;
    playerY=data.playerY;
    memcpy(gameFlags,data.gameFlags,sizeof gameFlags);
    memcpy(quests,data.quests,sizeof quests);
    questCount=data.questCount;
    memcpy(items,data.items,sizeof items);
    itemCount=data.itemCount;
    secretsFound=data.secretsFound;
    for(i=0;i<MAX_ROOMS;i++)rooms[i].discovered=data.roomDiscovered[i];
    return 1;
}
static int hasSave(int slot){
    char path[64];
    SceUID f;
    snprintf(path,sizeof path,"%s/SAVE%d.DAT",SAVE_SLOT,slot);
    f=sceIoOpen(path,PSP_O_RDONLY,0777);
    if(f<0)return 0;
    sceIoClose(f);
    return 1;
}

/* ── Ввод ──────────────────────────────────────────────────────────────── */
static SceCtrlData pad,oldPad;
static int pressed(int btn){return (pad.Buttons&btn)&&!(oldPad.Buttons&btn);}
static int held(int btn){return pad.Buttons&btn;}
static int repTimer=0,repDir=0;
static int dirPressed(void){
    int d=0;
    if(held(PSP_CTRL_UP))d=1;
    else if(held(PSP_CTRL_DOWN))d=2;
    else if(held(PSP_CTRL_LEFT))d=3;
    else if(held(PSP_CTRL_RIGHT))d=4;
    if(!d){repTimer=0;repDir=0;return 0;}
    if(d!=repDir){repDir=d;repTimer=15;return d;}
    if(--repTimer<=0){repTimer=6;return d;}
    return 0;
}

/* ── Логика комнат ─────────────────────────────────────────────────────── */
static Tile*getTile(int x,int y){
    Room*r=&rooms[currentRoom];
    if(x<0||y<0||x>=r->width||y>=r->height)return NULL;
    return &r->tiles[y*r->width+x];
}
static int canMove(int x,int y){
    Tile*t=getTile(x,y);
    if(!t)return 0;
    if(t->type==1)return 0;
    if(t->type==3&&!t->triggered)return 0;
    return 1;
}
static void movePlayer(int dx,int dy){
    Room*r=&rooms[currentRoom];
    int nx=playerX+dx,ny=playerY+dy;
    Tile*t=getTile(nx,ny);
    if(!t)return;
    if(t->type==6){
        if(t->data==99){
            addFloatText(playerX*16+8,playerY*16,"НУЖЕН КЛЮЧ",K_RED,1);
            playSfx(SFX_CANCEL);
            return;
        }
        currentRoom=t->data;
        playerX=r->nextX;playerY=r->nextY;
        playSfx(SFX_DOOR);
        burst(playerX*16+8,playerY*16,K_CYAN,15,3,20);
        return;
    }
    if(!canMove(nx,ny))return;
    playerX=nx;playerY=ny;
    moveTimer=8;
    if(tick%2==0)playSfx(SFX_STEP);
    if(t->type==3&&!t->triggered){
        t->triggered=1;
        playSfx(SFX_ITEM);
        int reward=20+rngInt(30);
        gold+=reward;
        char buf[32];snprintf(buf,sizeof buf,"+%d ЗОЛОТА",reward);
        addFloatText(playerX*16+8,playerY*16,buf,K_GOLD,0);
        burst(playerX*16+8,playerY*16,K_GOLD,20,4,25);
    }
    if(t->type==7){
        saveGame(0);
        addFloatText(playerX*16+8,playerY*16,"СОХРАНЕНО",K_GREEN,0);
        burst(playerX*16+8,playerY*16,K_GREEN,20,4,25);
    }
    if(t->type==9&&!t->triggered){
        t->triggered=1;
        secretsFound++;
        playSfx(SFX_SECRET);
        addFloatText(playerX*16+8,playerY*16,"СЕКРЕТ!",K_GOLD,1);
        burst(playerX*16+8,playerY*16,K_GOLD,40,6,40);
        shake(5,20);
        flash(K_GOLD,15);
        if(t->data==3){
            chars[3].unlocked=1;
            addFloatText(240,100,"СКЬЕ РАЗБЛОКИРОВАН!",K_PURPLE,1);
        }else if(t->data==4){
            chars[4].unlocked=1;
            addFloatText(240,100,"МОНЕЛЬ РАЗБЛОКИРОВАН!",K_ORANGE,1);
        }else if(t->data==5){
            chars[5].unlocked=1;
            addFloatText(240,100,"ЛУНА РАЗБЛОКИРОВАНА!",K_BLUE,1);
        }else if(t->data==6){
            gold+=500;
            addFloatText(240,100,"+500 ЗОЛОТА!",K_GOLD,1);
        }else if(t->data==7){
            items[6].count+=3;
            addFloatText(240,100,"+3 ЭЛИКСИРА!",K_GREEN,1);
        }else if(t->data==8){
            items[8].count+=2;
            addFloatText(240,100,"+2 ФЕНИКСА!",K_RED,1);
        }
    }
    if(t->type==10){
        shopActive=1;shopCursor=0;
        playSfx(SFX_SHOP);
    }
    if(t->type==4){
        dialogActive=1;dialogLine=0;
        if(t->data==0){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Старейшина");
            snprintf(dialogText[0],sizeof dialogText[0],"Добро пожаловать, странник.");
            snprintf(dialogText[1],sizeof dialogText[1],"Тёмный лес полон опасностей.");
            snprintf(dialogText[2],sizeof dialogText[2],"Найди пещеру на востоке.");
            snprintf(dialogText[3],sizeof dialogText[3],"Будь осторожен!");
            dialogMax=4;
        }else if(t->data==1){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Торговец");
            snprintf(dialogText[0],sizeof dialogText[0],"У меня есть зелья и эфир.");
            snprintf(dialogText[1],sizeof dialogText[1],"Возвращайся после победы над стражем.");
            dialogMax=2;
        }else if(t->data==2){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Странник");
            snprintf(dialogText[0],sizeof dialogText[0],"Я видел Скье в тайной комнате.");
            snprintf(dialogText[1],sizeof dialogText[1],"Ищи скрытые проходы в лесу.");
            dialogMax=2;
        }else if(t->data==3){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Отдыхающий");
            snprintf(dialogText[0],sizeof dialogText[0],"Отдохни здесь.");
            snprintf(dialogText[1],sizeof dialogText[1],"HP и MP восстановлены!");
            dialogMax=2;
            int i;
            for(i=0;i<partySize;i++){
                party[i].hp=party[i].maxHp;
                party[i].mp=party[i].maxMp;
            }
            playSfx(SFX_HEAL);
        }else if(t->data==4){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Мудрец");
            snprintf(dialogText[0],sizeof dialogText[0],"Монолит пишет число каждый год.");
            snprintf(dialogText[1],sizeof dialogText[1],"33 - это число смерти.");
            snprintf(dialogText[2],sizeof dialogText[2],"Ты должен остановить Художницу.");
            dialogMax=3;
        }else if(t->data==5){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Скье");
            snprintf(dialogText[0],sizeof dialogText[0],"Я скульптор.");
            snprintf(dialogText[1],sizeof dialogText[1],"Мои создания оживают в бою.");
            snprintf(dialogText[2],sizeof dialogText[2],"Присоединяйся ко мне!");
            dialogMax=3;
            chars[3].unlocked=1;
        }else if(t->data==6){
            snprintf(dialogSpeaker,sizeof dialogSpeaker,"Луна");
            snprintf(dialogText[0],sizeof dialogText[0],"Я лунная жрица.");
            snprintf(dialogText[1],sizeof dialogText[1],"Мой свет ведёт через тьму.");
            dialogMax=2;
            chars[5].unlocked=1;
        }
        playSfx(SFX_OK);
    }
    if(t->type==5){
        if(t->data==0&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=0;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Страж пробуждается...");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Древнее зло встаёт на пути.");
            cutsceneMax=2;
            playSfx(SFX_BOSS);
        }else if(t->data==1&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=1;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Ты чувствуешь присутствие чего-то древнего.");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Пещера хранит свои тайны.");
            cutsceneMax=2;
        }else if(t->data==2&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=2;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Жестраль преграждает путь!");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Приготовься к битве!");
            cutsceneMax=2;
            playSfx(SFX_BOSS);
        }else if(t->data==3&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=3;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Сирена поёт в лесу...");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Её песнь сводит с ума.");
            cutsceneMax=2;
            playSfx(SFX_BOSS);
        }else if(t->data==4&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=4;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Берег стёрт наполовину.");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Дальше - просто холст.");
            cutsceneMax=2;
        }else if(t->data==5&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=5;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Монолит уходит в небо.");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"На нём - свежая краска.");
            snprintf(cutsceneText[2],sizeof cutsceneText[2],"Число 33 ещё не высохло.");
            cutsceneMax=3;
            playSfx(SFX_BOSS);
        }else if(t->data==6&&!t->triggered){
            t->triggered=1;
            cutsceneActive=1;cutsceneFrame=0;cutsceneType=6;
            snprintf(cutsceneText[0],sizeof cutsceneText[0],"Художница поднимает кисть...");
            snprintf(cutsceneText[1],sizeof cutsceneText[1],"Финальная битва начинается!");
            cutsceneMax=2;
            playSfx(SFX_BOSS);
            shake(8,40);
            flash(K_RED,30);
        }
    }
    if(r->enemyCount>0&&rngInt(100)<8){
        int eidx=r->enemies[rngInt(r->enemyCount)];
        startBattle(eidx);
    }
}
static void updateRoom(void){
    if(moveTimer>0){moveTimer--;return;}
    int d=dirPressed();
    if(d==1)movePlayer(0,-1);
    else if(d==2)movePlayer(0,1);
    else if(d==3)movePlayer(-1,0);
    else if(d==4)movePlayer(1,0);
    if(d)playerDir=d-1;
}

/* ── Боевая система ────────────────────────────────────────────────────── */
typedef struct{
    Enemy enemy;
    int hp;
    int x,y;
    int flash;
    int dead;
    int attackTimer;
    int attackPhase;
}BattleEnemy;
static BattleEnemy battleEnemies[4];
static int battleEnemyCount=0;
static int battlePlayerIndex=0;
static int battleMenu=0;
static int battleSubmenu=0;
static int battleAnimTimer=0;
static int battleAnimType=0;
static int battleAnimTarget=0;
static int battleResult=0;
static int parryWindow=0;
static int parrySuccess=0;
static int dodgeWindow=0;
static int comboCount=0;
static int elementBonus=0;

static void startBattle(int enemyId){
    int i;
    battleActive=1;
    battleEnemyCount=1;
    battleEnemies[0].enemy=enemies[enemyId];
    battleEnemies[0].hp=enemies[enemyId].hp;
    battleEnemies[0].x=240;battleEnemies[0].y=100;
    battleEnemies[0].flash=0;battleEnemies[0].dead=0;
    battleEnemies[0].attackTimer=0;battleEnemies[0].attackPhase=0;
    for(i=1;i<4;i++){battleEnemies[i].dead=1;}
    battlePlayerIndex=0;
    battleMenu=0;battleSubmenu=0;
    battleState=0;
    battleTurn=0;
    battleResult=0;
    parryWindow=0;parrySuccess=0;dodgeWindow=0;
    comboCount=0;elementBonus=0;
    if(enemies[enemyId].isBoss){
        playSfx(SFX_BOSS);
        shake(5,30);
        flash(K_RED,20);
    }else{
        playSfx(SFX_HIT);
    }
}
static void updateBattle(void){
    int i;
    if(battleResult!=0)return;
    if(battleAnimTimer>0){battleAnimTimer--;return;}
    if(parryWindow>0)parryWindow--;
    if(dodgeWindow>0)dodgeWindow--;
    if(battleState==0){
        int d=dirPressed();
        int ok=pressed(PSP_CTRL_CROSS);
        int cancel=pressed(PSP_CTRL_CIRCLE);
        int tri=pressed(PSP_CTRL_TRIANGLE);
        int sq=pressed(PSP_CTRL_SQUARE);
        if(d==1)battleMenu=(battleMenu+3)%4;
        if(d==2)battleMenu=(battleMenu+1)%4;
        if(ok){
            if(battleMenu==0){
                battleState=3;battleSubmenu=0;
            }else if(battleMenu==1){
                battleState=1;battleSubmenu=0;
            }else if(battleMenu==2){
                battleState=2;battleSubmenu=0;
            }else if(battleMenu==3){
                Character*c=&party[battlePlayerIndex];
                c->def+=5;
                addFloatText(100,150,"ЗАЩИТА",K_BLUE,0);
                battleState=4;battleAnimTimer=30;
            }
            playSfx(SFX_OK);
        }
        if(tri){
            parryWindow=60;
            parryZone=rngInt(100);
            addFloatText(240,100,"ПАРИРОВАНИЕ!",K_GOLD,1);
            playSfx(SFX_PARRY);
        }
        if(sq){
            dodgeWindow=40;
            addFloatText(240,100,"УКЛОНЕНИЕ!",K_CYAN,1);
            playSfx(SFX_DODGE);
        }
        if(cancel){
            if(rngInt(100)<50){
                battleResult=3;
                addFloatText(240,136,"ПОБЕГ!",K_CYAN,1);
            }else{
                addFloatText(240,136,"НЕ УДАЛОСЬ",K_RED,1);
                battleState=4;battleAnimTimer=30;
            }
        }
    }else if(battleState==1){
        Character*c=&party[battlePlayerIndex];
        int d=dirPressed();
        int ok=pressed(PSP_CTRL_CROSS);
        int cancel=pressed(PSP_CTRL_CIRCLE);
        if(d==1)battleSubmenu=(battleSubmenu+2)%3;
        if(d==2)battleSubmenu=(battleSubmenu+1)%3;
        if(cancel){battleState=0;battleSubmenu=0;playSfx(SFX_CANCEL);}
        if(ok){
            int skillIdx=c->skills[battleSubmenu];
            if(skillIdx<0){playSfx(SFX_CANCEL);return;}
            Skill*s=&skills[skillIdx];
            if(c->mp<s->mpCost){addFloatText(240,136,"НЕТ MP",K_RED,1);playSfx(SFX_CANCEL);return;}
            c->mp-=s->mpCost;
            battleAnimType=1;battleAnimTarget=skillIdx;
            battleState=4;battleAnimTimer=40;
            playSfx(SFX_HIT);
            if(s->element>0){
                elementBonus=1;
                addFloatText(240,80,"ЭЛЕМЕНТ!",K_PURPLE,1);
            }
        }
    }else if(battleState==2){
        int d=dirPressed();
        int ok=pressed(PSP_CTRL_CROSS);
        int cancel=pressed(PSP_CTRL_CIRCLE);
        if(d==1)battleSubmenu=(battleSubmenu+2)%3;
        if(d==2)battleSubmenu=(battleSubmenu+1)%3;
        if(cancel){battleState=0;battleSubmenu=0;playSfx(SFX_CANCEL);}
        if(ok){
            if(battleSubmenu==0&&items[0].count>0){
                Character*c=&party[battlePlayerIndex];
                c->hp+=items[0].hp;
                if(c->hp>c->maxHp)c->hp=c->maxHp;
                addFloatText(100,150,"+HP",K_GREEN,0);
                items[0].count--;
                battleState=4;battleAnimTimer=30;
                playSfx(SFX_HEAL);
                burst(100,150,K_GREEN,15,4,25);
            }else if(battleSubmenu==1&&items[1].count>0){
                Character*c=&party[battlePlayerIndex];
                c->mp+=items[1].mp;
                if(c->mp>c->maxMp)c->mp=c->maxMp;
                addFloatText(100,150,"+MP",K_BLUE,0);
                items[1].count--;
                battleState=4;battleAnimTimer=30;
                playSfx(SFX_HEAL);
                burst(100,150,K_BLUE,15,4,25);
            }else{playSfx(SFX_CANCEL);}
        }
    }else if(battleState==3){
        int d=dirPressed();
        int ok=pressed(PSP_CTRL_CROSS);
        int cancel=pressed(PSP_CTRL_CIRCLE);
        if(d==3)battleSubmenu=(battleSubmenu+battleEnemyCount-1)%battleEnemyCount;
        if(d==4)battleSubmenu=(battleSubmenu+1)%battleEnemyCount;
        if(cancel){battleState=0;battleSubmenu=0;playSfx(SFX_CANCEL);}
        if(ok){
            Character*c=&party[battlePlayerIndex];
            int dmg=c->atk*(100+rngInt(20))/100-battleEnemies[battleSubmenu].enemy.def;
            if(elementBonus){dmg=dmg*15/10;elementBonus=0;}
            if(dmg<1)dmg=1;
            int crit=rngInt(100)<c->luk?1:0;
            if(crit)dmg=dmg*2;
            battleEnemies[battleSubmenu].hp-=dmg;
            battleEnemies[battleSubmenu].flash=10;
            char buf[16];snprintf(buf,sizeof buf,"%d",dmg);
            addFloatText(battleEnemies[battleSubmenu].x,battleEnemies[battleSubmenu].y-20,buf,crit?K_GOLD:K_RED,0);
            if(crit){
                addFloatText(battleEnemies[battleSubmenu].x,battleEnemies[battleSubmenu].y-40,"КРИТ!",K_GOLD,1);
                playSfx(SFX_CRITICAL);
                shake(3,15);
            }else{
                playSfx(SFX_HIT);
            }
            burst(battleEnemies[battleSubmenu].x,battleEnemies[battleSubmenu].y,crit?K_GOLD:K_RED,20,5,30);
            if(battleEnemies[battleSubmenu].hp<=0){
                battleEnemies[battleSubmenu].dead=1;
                burst(battleEnemies[battleSubmenu].x,battleEnemies[battleSubmenu].y,K_RED,30,6,40);
            }
            battleState=4;battleAnimTimer=30;
        }
    }else if(battleState==4){
        int allDead=1;
        for(i=0;i<battleEnemyCount;i++){
            if(!battleEnemies[i].dead)allDead=0;
        }
        if(allDead){
            battleResult=1;
            int xp=0,goldReward=0;
            for(i=0;i<battleEnemyCount;i++){
                xp+=battleEnemies[i].enemy.xpReward;
                goldReward+=battleEnemies[i].enemy.goldReward;
            }
            gold+=goldReward;
            if(battleEnemies[0].enemy.isBoss){
                bossesDefeated++;
                if(bossesDefeated==1){
                    chars[3].unlocked=1;
                    addFloatText(240,80,"СКЬЕ РАЗБЛОКИРОВАН!",K_PURPLE,1);
                }
            }
            Character*c=&party[battlePlayerIndex];
            c->xp+=xp;
            if(c->xp>=c->xpNext){
                c->level++;
                c->xp-=c->xpNext;
                c->xpNext=c->level*50;
                c->maxHp+=10;c->hp=c->maxHp;
                c->maxMp+=5;c->mp=c->maxMp;
                c->atk+=2;c->def+=1;c->spd+=1;
                addFloatText(240,100,"УРОВЕНЬ!",K_GOLD,1);
                playSfx(SFX_LEVEL);
                burst(240,100,K_GOLD,30,6,40);
            }
            addFloatText(240,150,"ПОБЕДА!",K_GOLD,1);
            playSfx(SFX_WIN);
            burst(240,150,K_GOLD,40,8,50);
            return;
        }
        for(i=0;i<battleEnemyCount;i++){
            if(battleEnemies[i].dead)continue;
            Character*c=&party[battlePlayerIndex];
            if(parryWindow>0){
                int parrySuccess=abs(parryZone-50)<20;
                if(parrySuccess){
                    addFloatText(240,120,"ПАРИРОВАНО!",K_GOLD,1);
                    playSfx(SFX_PARRY);
                    burst(240,120,K_GOLD,20,5,30);
                    int counterDmg=c->atk*2;
                    battleEnemies[i].hp-=counterDmg;
                    char buf[16];snprintf(buf,sizeof buf,"%d",counterDmg);
                    addFloatText(battleEnemies[i].x,battleEnemies[i].y-20,buf,K_GOLD,0);
                    parriesDone++;
                    if(battleEnemies[i].hp<=0){
                        battleEnemies[i].dead=1;
                        burst(battleEnemies[i].x,battleEnemies[i].y,K_GOLD,30,6,40);
                    }
                    parryWindow=0;
                    battleState=0;
                    battlePlayerIndex=(battlePlayerIndex+1)%partySize;
                    return;
                }
            }
            if(dodgeWindow>0){
                addFloatText(100,120,"УКЛОНЕНИЕ!",K_CYAN,1);
                playSfx(SFX_DODGE);
                dodgeWindow=0;
                battleState=0;
                battlePlayerIndex=(battlePlayerIndex+1)%partySize;
                return;
            }
            int dmg=battleEnemies[i].enemy.atk*(100+rngInt(20))/100-c->def;
            if(dmg<1)dmg=1;
            c->hp-=dmg;
            char buf[16];snprintf(buf,sizeof buf,"%d",dmg);
            addFloatText(100,150,buf,K_RED,0);
            burst(100,150,K_RED,15,4,25);
            if(c->hp<=0){
                battleResult=2;
                addFloatText(240,136,"ПОРАЖЕНИЕ",K_RED,1);
                playSfx(SFX_LOSE);
                shake(5,30);
                flash(K_RED,30);
                return;
            }
        }
        battleState=0;
        battlePlayerIndex=(battlePlayerIndex+1)%partySize;
    }
}

/* ── Магазин ───────────────────────────────────────────────────────────── */
static void updateShop(void){
    if(!shopActive)return;
    int d=dirPressed();
    int ok=pressed(PSP_CTRL_CROSS);
    int cancel=pressed(PSP_CTRL_CIRCLE);
    if(d==1)shopCursor=(shopCursor+4)%5;
    if(d==2)shopCursor=(shopCursor+1)%5;
    if(cancel){shopActive=0;playSfx(SFX_CANCEL);}
    if(ok){
        int price=0;
        if(shopCursor==0)price=25;
        else if(shopCursor==1)price=30;
        else if(shopCursor==2)price=60;
        else if(shopCursor==3)price=80;
        else if(shopCursor==4)price=200;
        if(gold>=price){
            gold-=price;
            items[shopCursor].count++;
            itemsBought++;
            addFloatText(240,136,"КУПЛЕНО!",K_GREEN,1);
            playSfx(SFX_SHOP);
        }else{
            addFloatText(240,136,"НЕ ХВАТАЕТ ЗОЛОТА",K_RED,1);
            playSfx(SFX_CANCEL);
        }
    }
}
static void drawShop(void){
    if(!shopActive)return;
    win(100,60,280,160);
    drawTextCenter("МАГАЗИН",240,70,K_GOLD);
    const char*opts[5]={"ЗЕЛЬЕ - 25","ЭФИР - 30","БОЛЬШОЕ ЗЕЛЬЕ - 60","БОЛЬШОЙ ЭФИР - 80","ЭЛИКСИР - 200"};
    int i;
    for(i=0;i<5;i++){
        drawText(opts[i],120,90+i*14,shopCursor==i?K_GOLD:K_WHITE);
        if(shopCursor==i)cursor(110,92+i*14,K_GOLD);
    }
    char buf[64];
    snprintf(buf,sizeof buf,"ЗОЛОТО: %d",gold);
    drawTextCenter(buf,240,200,K_GOLD);
    drawTextCenter("O - ЗАКРЫТЬ",240,215,K_DIM);
}

/* ── Отрисовка комнат ──────────────────────────────────────────────────── */
static void drawRoom(void){
    Room*r=&rooms[currentRoom];
    int camX=playerX*16-SW/2+8;
    int camY=playerY*16-SH/2+8;
    if(camX<0)camX=0;if(camX>r->width*16-SW)camX=r->width*16-SW;
    if(camY<0)camY=0;if(camY>r->height*16-SH)camY=r->height*16-SH;
    int x0=camX/16,y0=camY/16;
    int x1=x0+31,y1=y0+18;
    if(x1>=r->width)x1=r->width-1;
    if(y1>=r->height)y1=r->height-1;
    int x,y;
    gradRect(0,0,SW,SH,r->bgColor1,r->bgColor2);
    for(y=y0;y<=y1;y++){
        for(x=x0;x<=x1;x++){
            Tile*t=&r->tiles[y*r->width+x];
            int sx=x*16-camX,sy=y*16-camY;
            if(t->type==0){
                rect(sx,sy,16,16,K_BG2);
                if((x+y)%2==0)rect(sx,sy,16,16,K_BG3);
            }else if(t->type==1){
                gradRect(sx,sy,16,16,K_BORDER,K_BORDER2);
                rect(sx+2,sy+2,12,12,K_BORDER2);
            }else if(t->type==3){
                rect(sx,sy,16,16,K_BG2);
                if(!t->triggered){
                    gradRect(sx+2,sy+4,12,10,K_GOLD,K_GOLD2);
                    rect(sx+4,sy+6,8,6,K_GOLD2);
                    rect(sx+7,sy+8,2,2,K_GOLD);
                }else{
                    gradRect(sx+2,sy+4,12,10,K_DIM,K_DIM2);
                }
            }else if(t->type==4){
                rect(sx,sy,16,16,K_BG2);
                gradRect(sx+4,sy+2,8,12,K_BLUE,K_BLUE2);
                rect(sx+6,sy+4,4,4,K_WHITE);
            }else if(t->type==6){
                rect(sx,sy,16,16,K_BG2);
                gradRect(sx+2,sy+2,12,12,K_GREEN,K_GREEN2);
                rect(sx+4,sy+4,8,8,K_GREEN2);
            }else if(t->type==7){
                rect(sx,sy,16,16,K_BG2);
                gradRect(sx+2,sy+2,12,12,K_PURPLE,K_PURPLE2);
                rect(sx+4,sy+4,8,8,K_PURPLE2);
                if((tick/20)%2)rect(sx+6,sy+6,4,4,K_WHITE);
            }else if(t->type==9){
                rect(sx,sy,16,16,K_BG2);
                if(!t->triggered){
                    gradRect(sx+2,sy+2,12,12,K_GOLD,K_ORANGE);
                    if((tick/15)%2)rect(sx+4,sy+4,8,8,K_WHITE);
                }else{
                    gradRect(sx+2,sy+2,12,12,K_DIM,K_DIM2);
                }
            }else if(t->type==10){
                rect(sx,sy,16,16,K_BG2);
                gradRect(sx+2,sy+2,12,12,K_ORANGE,K_GOLD);
                rect(sx+6,sy+4,4,8,K_WHITE);
            }
        }
    }
    int px2=playerX*16-camX,py2=playerY*16-camY;
    gradRect(px2+4,py2+2,8,12,K_CYAN,K_BLUE);
    rect(px2+6,py2+4,4,4,K_WHITE);
    win(4,4,200,24);
    char buf[64];
    snprintf(buf,sizeof buf,"%s",r->name);
    drawText(buf,12,10,K_WHITE);
    win(280,4,196,24);
    snprintf(buf,sizeof buf,"ЗОЛОТО: %d",gold);
    drawText(buf,290,10,K_GOLD);
    win(4,240,100,28);
    int mx=8,my=244;
    for(y=0;y<r->height;y++){
        for(x=0;x<r->width;x++){
            Tile*t=&r->tiles[y*r->width+x];
            u32 c=K_BG2;
            if(t->type==1)c=K_BORDER;
            else if(t->type==3)c=t->triggered?K_DIM:K_GOLD;
            else if(t->type==4)c=K_BLUE;
            else if(t->type==6)c=K_GREEN;
            else if(t->type==7)c=K_PURPLE;
            else if(t->type==9)c=t->triggered?K_DIM:K_ORANGE;
            else if(t->type==10)c=K_ORANGE;
            if(x==playerX&&y==playerY)c=K_CYAN;
            rect(mx+x*3,my+y*2,3,2,c);
        }
    }
    if(currentQuest>=0&&currentQuest<questCount){
        win(110,240,366,28);
        snprintf(buf,sizeof buf,"КВЕСТ: %s",quests[currentQuest].name);
        drawText(buf,120,246,K_GOLD);
        snprintf(buf,sizeof buf,"%s",quests[currentQuest].description);
        drawText(buf,120,256,K_DIM);
    }
}

/* ── Отрисовка диалогов ────────────────────────────────────────────────── */
static void drawDialog(void){
    if(!dialogActive)return;
    win(20,180,440,80);
    drawText(dialogSpeaker,30,190,K_GOLD);
    int i;
    for(i=0;i<4&&i<dialogMax;i++){
        drawText(dialogText[i],30,204+i*14,K_WHITE);
    }
    if((tick/20)%2)drawText("▼",440,240,K_GOLD);
}
static void updateDialog(void){
    if(!dialogActive)return;
    if(pressed(PSP_CTRL_CROSS)||pressed(PSP_CTRL_CIRCLE)){
        dialogLine++;
        if(dialogLine>=dialogMax){
            dialogActive=0;dialogLine=0;
        }
        playSfx(SFX_OK);
    }
}

/* ── Отрисовка битвы ───────────────────────────────────────────────────── */
static void drawBattle(void){
    int i;
    gradRect(0,0,SW,SH,K_BG,K_BG2);
    for(i=0;i<5;i++){
        int x=50+i*100;
        int y=100+(int)(20*sinf(tick*0.02+i));
        circleGrad(x,y,30+i*5,K_PURPLE,K_PURPLE2);
    }
    for(i=0;i<battleEnemyCount;i++){
        if(battleEnemies[i].dead)continue;
        BattleEnemy*e=&battleEnemies[i];
        int ex=e->x,ey=e->y;
        gradRect(ex-20,ey-30,40,60,K_RED,K_RED2);
        gradRect(ex-15,ey-25,30,50,K_RED2,RGB(160,20,20));
        bar(ex-20,ey-40,40,4,e->hp,e->enemy.maxHp,K_RED);
        drawTextCenter(e->enemy.name,ex,ey+40,K_WHITE);
        if(e->flash>0){
            e->flash--;
            rect(ex-20,ey-30,40,60,K_WHITE);
        }
    }
    for(i=0;i<partySize;i++){
        Character*c=&party[i];
        int px2=80+i*120,py2=180;
        gradRect(px2-15,py2-25,30,50,c==&party[battlePlayerIndex]?K_CYAN:K_BLUE,K_BLUE2);
        gradRect(px2-10,py2-20,20,40,K_BLUE2,RGB(20,60,160));
        bar(px2-15,py2-35,30,3,c->hp,c->maxHp,K_GREEN);
        bar(px2-15,py2-30,30,3,c->mp,c->maxMp,K_BLUE);
        drawTextCenter(c->name,px2,py2+35,K_WHITE);
        char buf[32];
        snprintf(buf,sizeof buf,"%d/%d",c->hp,c->maxHp);
        drawTextCenter(buf,px2,py2+45,K_DIM);
        snprintf(buf,sizeof buf,"MP:%d/%d",c->mp,c->maxMp);
        drawTextCenter(buf,px2,py2+55,K_DIM);
    }
    if(battleState==0){
        win(4,200,200,68);
        const char*opts[4]={"АТАКА","НАВЫК","ПРЕДМЕТ","ЗАЩИТА"};
        for(i=0;i<4;i++){
            drawText(opts[i],20,210+i*14,battleMenu==i?K_GOLD:K_WHITE);
            if(battleMenu==i)cursor(10,212+i*14,K_GOLD);
        }
        drawText("△ ПАР",20,270,K_CYAN);
        drawText("□ УКЛ",80,270,K_CYAN);
    }else if(battleState==1){
        Character*c=&party[battlePlayerIndex];
        win(4,200,300,68);
        for(i=0;i<3;i++){
            int skillIdx=c->skills[i];
            if(skillIdx<0)continue;
            Skill*s=&skills[skillIdx];
            char buf[64];
            snprintf(buf,sizeof buf,"%s (%d MP)",s->name,s->mpCost);
            drawText(buf,20,210+i*14,battleSubmenu==i?K_GOLD:K_WHITE);
            if(battleSubmenu==i)cursor(10,212+i*14,K_GOLD);
            drawText(s->desc,100,210+i*14,K_DIM);
        }
    }else if(battleState==2){
        win(4,200,300,68);
        const char*opts[2]={"ЗЕЛЬЕ","ЭФИР"};
        int counts[2]={items[0].count,items[1].count};
        for(i=0;i<2;i++){
            char buf[64];
            snprintf(buf,sizeof buf,"%s x%d",opts[i],counts[i]);
            drawText(buf,20,210+i*14,battleSubmenu==i?K_GOLD:K_WHITE);
            if(battleSubmenu==i)cursor(10,212+i*14,K_GOLD);
        }
    }else if(battleState==3){
        win(4,200,472,68);
        drawTextCenter("ВЫБЕРИ ЦЕЛЬ",240,210,K_GOLD);
        for(i=0;i<battleEnemyCount;i++){
            if(battleEnemies[i].dead)continue;
            char buf[64];
            snprintf(buf,sizeof buf,"%s HP:%d/%d",battleEnemies[i].enemy.name,battleEnemies[i].hp,battleEnemies[i].enemy.maxHp);
            drawText(buf,20,230+i*14,battleSubmenu==i?K_GOLD:K_WHITE);
            if(battleSubmenu==i)cursor(10,232+i*14,K_GOLD);
        }
    }
    if(parryWindow>0){
        int barY=160;
        rect(100,barY,280,20,K_BG2);
        frame(100,barY,280,20,K_BORDER);
        int zoneX=100+parryZone*280/100;
        rect(zoneX-10,barY,20,20,K_GOLD);
        int cursorX=100+(100-parryWindow)*280/60;
        rect(cursorX-2,barY-5,4,30,K_CYAN);
        drawTextCenter("ПАР",240,barY+25,K_CYAN);
    }
    if(battleResult==1){
        drawTextBigCenter("ПОБЕДА!",240,120,3,K_GOLD,K_SHADOW);
        char buf[64];
        snprintf(buf,sizeof buf,"ПОЛУЧЕНО ЗОЛОТО: %d",gold);
        drawTextCenter(buf,240,160,K_WHITE);
    }else if(battleResult==2){
        drawTextBigCenter("ПОРАЖЕНИЕ",240,120,3,K_RED,K_SHADOW);
    }
    drawEffects();
}

/* ── Отрисовка меню ────────────────────────────────────────────────────── */
static void drawMenu(void){
    if(menuState==0)return;
    int i;
    if(menuState==1){
        win(160,40,160,200);
        const char*opts[7]={"ПРОДОЛЖИТЬ","ИНВЕНТАРЬ","НАВЫКИ","КВЕСТЫ","ПЕРСОНАЖИ","СОХРАНИТЬ","ВЫХОД"};
        for(i=0;i<7;i++){
            drawText(opts[i],180,60+i*20,menuCursor==i?K_GOLD:K_WHITE);
            if(menuCursor==i)cursor(170,62+i*20,K_GOLD);
        }
    }else if(menuState==2){
        win(40,20,400,232);
        drawTextCenter("ИНВЕНТАРЬ",240,30,K_GOLD);
        for(i=0;i<itemCount;i++){
            char buf[64];
            snprintf(buf,sizeof buf,"%s x%d",items[i].name,items[i].count);
            drawText(buf,60,60+i*20,menuSubCursor==i?K_GOLD:K_WHITE);
            if(menuSubCursor==i)cursor(50,62+i*20,K_GOLD);
        }
    }else if(menuState==3){
        win(40,20,400,232);
        drawTextCenter("НАВЫКИ",240,30,K_GOLD);
        Character*c=&party[0];
        for(i=0;i<6;i++){
            int skillIdx=c->skills[i];
            if(skillIdx<0)continue;
            Skill*s=&skills[skillIdx];
            char buf[64];
            snprintf(buf,sizeof buf,"%s (%d MP)",s->name,s->mpCost);
            drawText(buf,60,60+i*20,menuSubCursor==i?K_GOLD:K_WHITE);
            if(menuSubCursor==i)cursor(50,62+i*20,K_GOLD);
            drawText(s->desc,200,60+i*20,K_DIM);
        }
    }else if(menuState==4){
        win(40,20,400,232);
        drawTextCenter("КВЕСТЫ",240,30,K_GOLD);
        for(i=0;i<questCount;i++){
            char buf[64];
            snprintf(buf,sizeof buf,"%s [%s]",quests[i].name,quests[i].completed?"ВЫПОЛНЕН":"АКТИВЕН");
            drawText(buf,60,60+i*20,menuSubCursor==i?K_GOLD:K_WHITE);
            if(menuSubCursor==i)cursor(50,62+i*20,K_GOLD);
            drawText(quests[i].description,60,80+i*20,K_DIM);
        }
    }else if(menuState==5){
        win(40,20,400,232);
        drawTextCenter("ПЕРСОНАЖИ",240,30,K_GOLD);
        for(i=0;i<MAX_CHARS;i++){
            char buf[64];
            snprintf(buf,sizeof buf,"%s %s",chars[i].name,chars[i].unlocked?"":"[ЗАБЛОКИРОВАН]");
            drawText(buf,60,60+i*20,menuSubCursor==i?K_GOLD:K_WHITE);
            if(menuSubCursor==i)cursor(50,62+i*20,K_GOLD);
        }
    }
}
static void updateMenu(void){
    if(menuState==0)return;
    int d=dirPressed();
    int ok=pressed(PSP_CTRL_CROSS);
    int cancel=pressed(PSP_CTRL_CIRCLE);
    if(menuState==1){
        if(d==1)menuCursor=(menuCursor+6)%7;
        if(d==2)menuCursor=(menuCursor+1)%7;
        if(cancel){menuState=0;playSfx(SFX_CANCEL);}
        if(ok){
            if(menuCursor==0){menuState=0;playSfx(SFX_OK);}
            else if(menuCursor==1){menuState=2;menuSubCursor=0;playSfx(SFX_OK);}
            else if(menuCursor==2){menuState=3;menuSubCursor=0;playSfx(SFX_OK);}
            else if(menuCursor==3){menuState=4;menuSubCursor=0;playSfx(SFX_OK);}
            else if(menuCursor==4){menuState=5;menuSubCursor=0;playSfx(SFX_OK);}
            else if(menuCursor==5){saveGame(0);addFloatText(240,136,"СОХРАНЕНО",K_GREEN,1);playSfx(SFX_OK);}
            else if(menuCursor==6){sceKernelExitGame();}
        }
    }else if(menuState==2||menuState==3||menuState==4||menuState==5){
        if(d==1)menuSubmenu=(menuSubmenu+5)%6;
        if(d==2)menuSubmenu=(menuSubmenu+1)%6;
        if(cancel){menuState=1;playSfx(SFX_CANCEL);}
    }
}

/* ── Отрисовка катсцен ─────────────────────────────────────────────────── */
static void drawCutscene(void){
    if(!cutsceneActive)return;
    gradRect(0,0,SW,SH,K_SHADOW,K_BG);
    int i;
    for(i=0;i<3;i++){
        int x=100+i*140;
        int y=150+(int)(30*sinf(tick*0.03+i*2));
        circleGrad(x,y,40+i*10,K_PURPLE,K_PURPLE2);
    }
    for(i=0;i<4&&i<cutsceneMax;i++){
        drawTextCenter(cutsceneText[i],240,80+i*30,K_WHITE);
    }
    if((tick/20)%2)drawTextCenter("▼",240,240,K_GOLD);
}
static void updateCutscene(void){
    if(!cutsceneActive)return;
    cutsceneFrame++;
    if(pressed(PSP_CTRL_CROSS)||pressed(PSP_CTRL_CIRCLE)){
        cutsceneLine++;
        if(cutsceneLine>=cutsceneMax){
            cutsceneActive=0;cutsceneLine=0;cutsceneFrame=0;
        }
        playSfx(SFX_OK);
    }
}

/* ── Отрисовка титульного экрана ───────────────────────────────────────── */
static void drawTitle(void){
    gradRect(0,0,SW,SH,K_BG,K_BG2);
    int i;
    for(i=0;i<8;i++){
        int x=30+i*60;
        int y=100+(int)(40*sinf(tick*0.02+i*0.5));
        circleGrad(x,y,50+i*8,K_PURPLE,K_PURPLE2);
    }
    for(i=0;i<5;i++){
        int x=100+i*80;
        int y=180+(int)(20*cosf(tick*0.03+i));
        circle(x,y,20,K_CYAN);
    }
    drawTextBigCenter("CLAIR OBSCUR",240,40,3,K_GOLD,K_SHADOW);
    drawTextBigCenter("EXPEDITION 33",240,80,2,K_WHITE,K_SHADOW);
    drawTextCenter("PSP MAXIMUM DEMAKE",240,110,K_DIM);
    drawTextCenter("6 персонажей, 12 локаций, 10 боссов",240,130,K_DIM2);
    drawTextCenter("15 квестов, торговцы, секреты",240,145,K_DIM2);
    const char*opts[3]={"НОВАЯ ИГРА","ЗАГРУЗИТЬ","ВЫХОД"};
    for(i=0;i<3;i++){
        drawTextCenter(opts[i],240,180+i*30,titleCursor==i?K_GOLD:K_WHITE);
        if(titleCursor==i)cursor(140,182+i*30,K_GOLD);
    }
    drawTextCenter("НАЖМИ X ДЛЯ ВЫБОРА",240,250,K_DIM);
    char buf[64];
    snprintf(buf,sizeof buf,"ВРЕМЯ ИГРЫ: %d:%02d",playTime/3600,(playTime/60)%60);
    drawTextCenter(buf,240,265,K_DIM2);
}
static void updateTitle(void){
    int d=dirPressed();
    int ok=pressed(PSP_CTRL_CROSS);
    if(d==1)titleCursor=(titleCursor+2)%3;
    if(d==2)titleCursor=(titleCursor+1)%3;
    if(ok){
        if(titleCursor==0){
            initData();
            currentRoom=0;playerX=8;playerY=10;
            gold=100;playTime=0;
            memset(gameFlags,0,sizeof gameFlags);
            currentQuest=0;
            playSfx(SFX_OK);
            burst(240,136,K_GOLD,30,6,40);
        }else if(titleCursor==1){
            if(loadGame(0)){
                playSfx(SFX_OK);
                burst(240,136,K_GREEN,30,6,40);
            }else{
                addFloatText(240,136,"НЕТ СОХРАНЕНИЯ",K_RED,1);
                playSfx(SFX_CANCEL);
            }
        }else if(titleCursor==2){
            sceKernelExitGame();
        }
    }
}

/* ── GU ────────────────────────────────────────────────────────────────── */
struct V{unsigned short u,v;u32 c;float x,y,z;};
static void guInit(void){
    sceGuInit();
    sceGuStart(GU_DIRECT,dlist);
    sceGuDrawBuffer(GU_PSM_8888,(void*)0,TW);
    sceGuDispBuffer(SW,SH,(void*)(TW*SH*4),TW);
    sceGuDepthBuffer((void*)(TW*SH*8),TW);
    sceGuOffset(2048-SW/2,2048-SH/2);
    sceGuViewport(2048,2048,SW,SH);
    sceGuDepthRange(0xc350,0x2710);
    sceGuScissor(0,0,SW,SH);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_BLEND);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuClearColor(0xFF000000);
    sceGuFinish();sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}
static void guBlit(void){
    int ox=0,oy=0;
    if(shakeTime>0&&shakeMax>0){
        int m=shakeAmp*shakeTime/shakeMax;
        if(m>0){ox=rngInt(m*2+1)-m;oy=rngInt(m*2+1)-m;}
    }
    sceKernelDcacheWritebackRange(fb,TW*SH*4);
    sceGuStart(GU_DIRECT,dlist);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888,0,0,GU_FALSE);
    sceGuTexImage(0,TW,TW,TW,fb);
    sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST,GU_NEAREST);
    sceGuTexScale(1.0f,1.0f);
    sceGuTexOffset(0.0f,0.0f);
    sceGuAmbientColor(0xFFFFFFFF);
    struct V*v=(struct V*)sceGuGetMemory(2*sizeof(struct V));
    v[0].u=(unsigned short)ox;v[0].v=(unsigned short)oy;
    v[0].c=0xFFFFFFFF;v[0].x=0;v[0].y=0;v[0].z=0;
    v[1].u=(unsigned short)(SW+ox);v[1].v=(unsigned short)(SH+oy);
    v[1].c=0xFFFFFFFF;v[1].x=SW;v[1].y=SH;v[1].z=0;
    sceGuDrawArray(GU_SPRITES,GU_TEXTURE_16BIT|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,v);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuFinish();sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

/* ── Главный цикл ──────────────────────────────────────────────────────── */
static int exitCb(int a,int b,void*c){(void)a;(void)b;(void)c;audRun=0;sceKernelExitGame();return 0;}
static int cbThread(SceSize args,void*argp){
    int id=sceKernelCreateCallback("exit",exitCb,NULL);
    (void)args;(void)argp;
    sceKernelRegisterExitCallback(id);
    sceKernelSleepThreadCB();
    return 0;
}
int main(int argc,char**argv){
    int th;
    (void)argc;(void)argv;
    th=sceKernelCreateThread("cb",cbThread,0x11,0xFA0,0,0);
    if(th>=0)sceKernelStartThread(th,0,0);
    scePowerSetClockFrequency(333,166,83);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    guInit();
    audCh=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,256,PSP_AUDIO_FORMAT_STEREO);
    if(audCh>=0){
        SceUID at=sceKernelCreateThread("aud",audioThread,0x12,0x4000,0,NULL);
        if(at>=0)sceKernelStartThread(at,0,NULL);
    }
    memset(&pad,0,sizeof pad);
    memset(&oldPad,0,sizeof oldPad);
    initData();
    while(1){
        tick++;
        oldPad=pad;
        sceCtrlReadBufferPositive(&pad,1);
        playTime++;
        updateEffects();
        rect(0,0,SW,SH,K_BG);
        if(battleActive){
            updateBattle();
            drawBattle();
            if(battleResult!=0){
                if(pressed(PSP_CTRL_CROSS)){
                    if(battleResult==1){battleActive=0;battleResult=0;}
                    else if(battleResult==2){sceKernelExitGame();}
                }
            }
        }else if(shopActive){
            drawRoom();
            updateShop();
            drawShop();
        }else if(cutsceneActive){
            drawRoom();
            updateCutscene();
            drawCutscene();
        }else if(dialogActive){
            drawRoom();
            updateDialog();
            drawDialog();
        }else if(menuState>0){
            drawRoom();
            updateMenu();
            drawMenu();
        }else if(titleState==0){
            updateTitle();
            drawTitle();
            if(pressed(PSP_CTRL_CROSS)){
                titleState=1;
                playSfx(SFX_OK);
            }
        }else{
            updateRoom();
            drawRoom();
            if(pressed(PSP_CTRL_START)){menuState=1;menuCursor=0;playSfx(SFX_OK);}
        }
        drawEffects();
        if(flashTime>0&&flashMax>0){
            int alpha=flashTime*180/flashMax;
            if(alpha>0){
                int i,j;
                for(j=0;j<SH;j++){
                    u32*p=fb+j*TW;
                    for(i=0;i<SW;i++){
                        u32 c=p[i];
                        p[i]=0xFF000000|((((flashColor>>16)&255)*alpha+((c>>16)&255)*(255-alpha))/255)<<16
                                   |((((flashColor>>8)&255)*alpha+((c>>8)&255)*(255-alpha))/255)<<8
                                   |(((flashColor&255)*alpha+((c)&255)*(255-alpha))/255);
                    }
                }
            }
        }
        frame(0,0,SW,SH,K_BORDER);
        guBlit();
    }
    return 0;
}

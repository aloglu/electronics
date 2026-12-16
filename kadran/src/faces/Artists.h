#pragma once
#include "../Paint.h"
#include "../Caption.h"
#include "Art.h"
namespace deck {
// Five paintings that tell the time. Art.h holds the pictures and the letters.
// Places and sizes are in the units of the design, where the dial is 780 wide.
constexpr float dialUnit=240/780.f;

inline void painting(const Painting& p){
  for(int y=0;y<bandHeight;y++){
    const uint8_t* from=p.px+(topY+y)*240;
    uint16_t* to=pixels+y*240;
    for(int x=0;x<240;x++)to[x]=p.color[from[x]];
  }
}
// Paint from one sheet of letters. The shaded ones have a dark and a light end.
struct Ink {
  const uint8_t* px;
  bool shaded;
  int dark,light;
};
// Draw one letter with its anchor at (x, y). sx and sy turn its stored pixels into screen pixels.
// Each screen pixel is the mean of some points in the letter, so small letters stay smooth.
inline void stamp(const Ink& ink,const Cut& c,float x,float y,float sx,float sy,float angle=0,float strength=1){
  float co=cosf(angle),si=sinf(angle);
  float l=-c.ax*sx,r=(c.w-c.ax)*sx,t=-c.ay*sy,b=(c.h-c.ay)*sy;
  float left=fminf(l*co,r*co)-fmaxf(t*si,b*si),right=fmaxf(l*co,r*co)-fminf(t*si,b*si);
  float top=fminf(l*si,r*si)+fminf(t*co,b*co),low=fmaxf(l*si,r*si)+fmaxf(t*co,b*co);
  int y0=hi(topY,int(floorf(y+top))),y1=lo(topY+bandHeight-1,int(y+low));
  int x0=hi(0,int(floorf(x+left))),x1=lo(239,int(x+right));
  if(y0>y1 || x0>x1)return;
  const int n=clamp(int(ceilf(1/fminf(sx,sy)-0.01f)),2,5);
  const float step=1.f/n;
  const uint8_t* px=ink.px+c.at;
  for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
    int cover=0,shade=0;
    for(int v=0;v<n;v++)for(int u=0;u<n;u++){
      float dx=i+(u+0.5f)*step-x,dy=j+(v+0.5f)*step-y;
      int a=int(floorf((dx*co+dy*si)/sx+c.ax)),e=int(floorf((dy*co-dx*si)/sy+c.ay));
      if(unsigned(a)>=c.w || unsigned(e)>=c.h)continue;
      int at=e*c.w+a;
      if(ink.shaded){int s=px[at]>>4;cover+=s;shade+=s*(px[at]&15);}
      else cover+=at&1?px[at>>1]&15:px[at>>1]>>4;
    }
    if(!cover)continue;
    int color=ink.shaded?mix(ink.dark,ink.light,shade*17/cover):ink.dark;
    tint(i,j,color,int(strength*cover*17/(n*n)+0.5f));
  }
}
// The hour without a zero in front, and the minutes
struct Hands {
  char h[3],m[3];
  explicit Hands(const Moment& t){
    snprintf(h,sizeof h,"%d",clamp(t.twelve?(t.hour+11)%12+1:t.hour,0,23));
    snprintf(m,sizeof m,"%02d",clamp(t.minute,0,59));
  }
};

// ---------- Masterpiece. She says the hour, and Brad says the minutes.
inline const Comic* comic(char ch,int bold,int n){
  const Comic* first=nullptr;
  int count=0;
  for(const Comic& c:comics)if(c.ch==ch && c.bold==bold){if(!first)first=&c;count++;}
  return first?first+n%count:nullptr;
}
// One line of lettering. size is the height of a capital letter, and room is the widest it can be.
inline void comicLine(const char* text,int bold,float size,float cx,float base,float room){
  constexpr int black=rgb(16,16,16);
  static const Ink ink={comicPx,false,black,black};
  const float stored=2*dialUnit*(bold?.8f:.4f);
  float wide=0,s=1;
  for(int draw=0;draw<2;draw++){
    const float k=size/100*s*dialUnit;   // screen pixels for 1/100 of a capital letter
    float x=cx*dialUnit-wide*s*dialUnit/2;
    if(!draw)x=0;
    int n=0;
    for(const char* p=text;*p;++p){
      n++;
      if(*p==' '){x+=34*k;continue;}
      if(*p=='-'){
        if(draw)seg(x+9*k-.5f,base*dialUnit-40*k-.5f,x+27*k-.5f,base*dialUnit-40*k-.5f,(bold?6.5f:4)*k,black);
        x+=40*k;continue;
      }
      auto period=[&](const Comic* c){
        float px=x+(c->wide/2.f+2)*k-.5f,py=base*dialUnit-8*k-.5f;
        if(draw)seg(px,py,px,py,(bold?9:6)*k,black);
      };
      if(*p=='.'){const Comic* c=comic('.',bold,0);period(c);x+=(c->wide+1)*k;continue;}
      const Comic* c=comic(*p,bold,*p=='!'?0:n);
      if(!c)continue;
      float up=50,at=x;   // from the line to the middle of the letter
      if(*p=='!'){period(comic('.',bold,0));up=20+c->high/2.f;at+=8*k;}
      if(*p==',')up=c->high/2.f-12;
      if(*p=='\'')up=70+c->high/2.f;
      if(draw)stamp(ink,comicCut[c->cut],at,base*dialUnit-up*k,k/stored,k/stored);
      x+=(c->wide+(*p=='!'?12:*p=='\'' || *p==','?-4:1))*k;
    }
    if(!draw){wide=x/dialUnit;s=fminf(1,room/wide);}
  }
}
void drawLichtenstein(const Moment& t){
  static const char* const ones[20]={"TWELVE","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT","NINE","TEN","ELEVEN","TWELVE",
    "THIRTEEN","FOURTEEN","FIFTEEN","SIXTEEN","SEVENTEEN","EIGHTEEN","NINETEEN"};
  static const char* const tens[6]={"","","TWENTY","THIRTY","FORTY","FIFTY"};
  painting(artMasterpiece);
  char line[28];
  snprintf(line,sizeof line,caption.who[0]?"%s, IT'S":"%sIT'S",caption.who);
  comicLine(line,0,29,388,90,420);
  // People do not say "twenty-two", so the hour is always from one to twelve
  snprintf(line,sizeof line,"%s!",ones[t.hour%12]);
  comicLine(line,1,80,352,188,352);
  char a[14],b[14]="";
  int m=t.minute;
  if(m==0)strcpy(a,"SHARP.");
  else if(m<10){strcpy(a,"OH");snprintf(b,sizeof b,"%s.",ones[m]);}
  else if(m<20)snprintf(a,sizeof a,"%s.",ones[m]);
  else if(m%10){snprintf(a,sizeof a,"%s-",tens[clamp(m/10,0,5)]);snprintf(b,sizeof b,"%s.",ones[m%10]);}
  else snprintf(a,sizeof a,"%s.",tens[clamp(m/10,0,5)]);
  if(!b[0])comicLine(a,1,60,462,699,268);
  else{comicLine(a,1,52,462,663,250);comicLine(b,1,52,462,725,240);}
}

// ---------- Sunflowers. The time is on the vase, in the blue of the signature.
void drawVanGogh(const Moment& t){
  static const Ink ink={vincentPx,true,vincentDark,vincentLight};
  painting(artSunflowers);
  Hands now(t);
  char text[6];
  snprintf(text,sizeof text,"%s.%s",now.h,now.m);
  constexpr float k=88/200.f,gap=8,cx=403,base=657,room=232;
  float all=-gap;
  for(int i=0;text[i];i++)all+=vincentWide[text[i]=='.'?10:text[i]-'0'][i&1]*k+gap;
  float s=fminf(1,room/all),x=0;
  for(int i=0;text[i];i++){
    int which=text[i]=='.'?10:text[i]-'0';
    float w=vincentWide[which][i&1]*k,mid=(x+w/2-all/2)*s;
    // The line follows the round side of the vase
    stamp(ink,vincentCut[which*2+(i&1)],(cx+mid)*dialUnit,(base-mid*mid/2600)*dialUnit,s/2,s/2,-mid/1300);
    x+=w+gap;
  }
}

// ---------- The Treachery of Images. This is not the time.
void drawMagritte(const Moment& t){
  constexpr int black=rgb(30,26,24);
  static const Ink ink={renePx,false,black,black};
  painting(artPipe);
  Hands now(t);
  char text[8];
  snprintf(text,sizeof text,"%s h %s",now.h,now.m);
  constexpr float k=96/200.f,gap=9,space=96*.3f,cx=386,base=664,room=400;
  auto which=[](char c){return c=='h'?10:c-'0';};
  float all=-gap;
  for(const char* p=text;*p;++p)all+=*p==' '?space:reneWide[which(*p)]*k+gap;
  float s=fminf(1,room/all),x=0;
  for(const char* p=text;*p;++p){
    if(*p==' '){x+=space;continue;}
    float w=reneWide[which(*p)]*k;
    stamp(ink,reneCut[which(*p)],(cx+(x+w/2-all/2)*s)*dialUnit,base*dialUnit,s/2,s/2);
    x+=w+gap;
  }
  float end=(cx+all*s/2+20)*dialUnit-.5f,low=658*dialUnit-.5f;
  seg(end,low,end,low,6.5f*dialUnit,black);
}

// ---------- Impression, Sunrise. The reflection of the sun is the time.
constexpr int monetStep=100;   // milliseconds between two pictures
inline float chance(int a,int b){return noise(unsigned(a)*7919u+unsigned(b)*104729u+77u)%1000/1000.f;}
inline void dab(float x,float y,float len,float sd,float strength,float time){
  static const Ink ink={dabPx,true,dabDark,dabLight};
  int best=0;
  for(int i=1;i<5;i++)if(fabsf(dabLong[i]-len)<fabsf(dabLong[best]-len))best=i;
  if(!visible(int(y*dialUnit)-6) && !visible(int(y*dialUnit)+6))return;
  x+=sinf(time*1.25f+y*.06f)*1.7f+sinf(time*2.3f+sd*30)*.9f;
  strength*=.9f+.1f*sinf(time*2.1f+sd*40);
  stamp(ink,dabCut[best*6+int(sd*6)],x*dialUnit,y*dialUnit,(len+3)/dabLong[best]/2,(.92f+sd*.25f)/2,0,strength);
}
inline void mirrored(const char* text,float cx,float top,float high,float time){
  const float k=high/200;
  auto cell=[](char c){return c=='1'?104:142;};
  float x=cx;
  for(const char* p=text;*p;++p)x-=cell(*p)*k/2;
  for(int i=0;text[i];i++){
    int digit=text[i]-'0',w=cell(text[i]);
    for(const Dab& d:reflection){
      if(d.digit!=digit)continue;
      float sd=chance(d.row*7+d.mid,i+digit);
      int n=d.len>86?2:1;
      for(int j=0;j<n;j++)
        dab(x+(d.mid-80+w/2.f+(n>1?(j-.5f)*d.len/2.f:0))*k+(sd-.5f)*11,top+(9+d.row*15.2f)*k+(chance(d.mid,d.row)-.5f)*5,
            float(d.len)/n*k*(.82f+sd*.42f),chance(d.row+j*3,d.mid),1,time);
    }
    x+=w*k;
  }
}
void drawMonet(const Moment& t){
  painting(artSunrise);
  float time=t.motion?t.dayMs()/monetStep*(monetStep/1000.f):0;
  Hands now(t);
  constexpr float cx=421;
  for(int i=0;i<5;i++)dab(cx+(chance(i,3)-.5f)*20,322+i*9,20+chance(i,1)*28+i*4,chance(i,5),.85f,time);
  mirrored(now.h,cx,378,142,time);
  mirrored(now.m,cx,540,142,time);
  for(int i=0;i<4;i++)dab(cx+(chance(i,8)-.5f)*54,698+i*14,30-i*5,chance(i,6),.8f-.12f*i,time);
}
inline int restMonet(const Moment& t){
  return t.motion?monetStep-t.ms%monetStep:60000-t.s*1000-t.ms;
}

// ---------- The Great Wave. The time is in a title box in the sky.
void drawHokusai(const Moment& t){
  constexpr int blue=rgb(34,40,71);
  static const Ink ink={hokusaiPx,false,blue,blue};
  painting(artWave);
  Hands now(t);
  const char* text[2]={now.h,now.m};
  for(int i=0;i<2;i++){
    float w=-5;
    for(const char* p=text[i];*p;++p)w+=hokusaiWide[*p-'0']*.45f+5;
    float x=605-w/2;
    for(const char* p=text[i];*p;++p){
      float own=hokusaiWide[*p-'0']*.45f;
      stamp(ink,hokusaiCut[*p-'0'],(x+own/2)*dialUnit,(i?323:179)*dialUnit,.5f,.5f);
      x+=own+5;
    }
  }
}
}

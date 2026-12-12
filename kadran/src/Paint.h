#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <glcdfont.c>  // Classic 5x7 font from the installed Adafruit GFX library

namespace deck {
constexpr float tau=6.28318530718f;
constexpr int bandHeight=80;
static uint16_t pixels[240*bandHeight];
static int topY;
inline int lo(int a,int b){return a<b?a:b;}
inline int hi(int a,int b){return a>b?a:b;}
inline int clamp(int a,int b,int c){return hi(b,lo(a,c));}
inline int mix(int a,int b,int p){
  p=clamp(p,0,255);
  int q=255-p;
  return ((((a>>11)*q+(b>>11)*p)/255)<<11) |
         (((((a>>5)&63)*q+((b>>5)&63)*p)/255)<<5) |
         (((a&31)*q+(b&31)*p)/255);
}
inline bool visible(int y){return unsigned(y-topY)<bandHeight;}
inline void dot(int x,int y,int c){
  if(unsigned(x)<240 && visible(y)) pixels[(y-topY)*240+x]=c;
}
inline void box(int x,int y,int w,int h,int c){
  int x1=lo(240,x+w), y1=lo(topY+bandHeight,y+h);
  for(int j=hi(topY,y);j<y1;j++)
    for(int i=hi(0,x);i<x1;i++) pixels[240*(j-topY)+i]=c;
}
inline void line(int x,int y,int X,int Y,int c){
  int dx=abs(X-x),dy=-abs(Y-y),sx=x<X?1:-1,sy=y<Y?1:-1,err=dx+dy;
  while(true){
    dot(x,y,c);
    if(x==X && y==Y) break;
    int e=err*2;
    if(e>=dy){err+=dy;x+=sx;}
    if(e<=dx){err+=dx;y+=sy;}
  }
}
inline void disc(int x,int y,int r,int c){
  for(int i=hi(-r,topY-y);i<=lo(r,topY+79-y);i++){
    int w=int(sqrtf(r*r-i*i));
    box(x-w,y+i,2*w+1,1,c);
  }
}
inline void ring(int x,int y,int r,int c){
  int a=r,b=0,e=1-r;
  while(a>=b){
    for(int u=-1;u<=1;u+=2)for(int v=-1;v<=1;v+=2){
      dot(x+u*a,y+v*b,c);dot(x+u*b,y+v*a,c);
    }
    ++b;
    if(e<0)e+=2*b+1;
    else {--a;e+=2*(b-a)+1;}
  }
}
inline bool ink(char ch,int col,int row){
  return (font[5*(uint8_t)ch+col]>>row)&1;
}
inline void label(int x,int y,const char* text,int scale,int spacing,int color){
  int step=6*scale+spacing;
  x-=(int(strlen(text))*step-spacing-scale)/2;
  for(;*text;++text,x+=step)
    for(int j=0;j<7;j++)for(int i=0;i<5;i++)
      if(ink(*text,i,j))box(x+i*scale,y+j*scale,scale,scale,color);
}
inline unsigned noise(unsigned v){
  v^=v>>16;v*=0x7feb352dU;v^=v>>15;v*=0x846ca68bU;return v^(v>>16);
}
inline void stars(int count,int color){
  for(int i=0;i<count;i++)dot(noise(i)%240,noise(i+238)%240,color);
}
struct Moment {
  char hm[6], date[11], sec[3], previous[6], full[9];
  int s, hour, minute, ms;
  bool twelve, motion;
  const char* period;
  Moment(const tm& t,int fraction,bool twelveHour,bool animate):
      s(t.tm_sec),hour(t.tm_hour),minute(t.tm_min),ms(fraction),
      twelve(twelveHour),motion(animate){
    period=twelve?(hour>=12?"PM":"AM"):"24 H";
    strftime(hm,sizeof hm,twelve?"%I:%M":"%H:%M",&t);
    strftime(date,sizeof date,"%a %d %b",&t);
    for(char* p=date;*p;++p)*p=toupper(*p);
    strftime(sec,sizeof sec,"%S",&t);
    snprintf(full,sizeof full,"%s:%s",hm,sec);
    tm old=t;
    old.tm_min=(minute+59)%60;
    old.tm_hour=(hour+(minute==0?23:0))%24;
    strftime(previous,sizeof previous,twelve?"%I:%M":"%H:%M",&old);
  }
  int phase(int periodMs) const {
    return motion?(((hour*60+minute)*60+s)*1000+ms)%periodMs:0;
  }
};
constexpr int amber=0xFDA9, aqua=0x86F9, green=0x8FF2, dim=0x448B, night=0x0862, crt=0x0041;
} // namespace deck

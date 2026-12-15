#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <glcdfont.c>  // Classic 5x7 font from the installed Adafruit GFX library

// Drawing is most of the work, so ask the compiler for speed here. Arduino asks for small code.
#pragma GCC optimize("O2")

namespace deck {
constexpr float tau=6.28318530718f;
constexpr int bandHeight=80;
static uint16_t pixels[240*bandHeight];
static int topY;
// Work space for one step at a time: a face that draws, or the code that sends the picture.
// Nothing here stays valid after that step. Sharing it leaves more memory for Wi-Fi.
static union {float f[3110];uint16_t w[240*8];uint8_t b[2*8*240];} scratch;
inline int lo(int a,int b){return a<b?a:b;}
inline int hi(int a,int b){return a>b?a:b;}
inline int clamp(int a,int b,int c){return hi(b,lo(a,c));}
inline int mix(int a,int b,int p){
  if(p<=0)return a;
  if(p>=255)return b;
  int q=255-p;
  // 127 rounds to the nearest level. Without it, dark blends turn green.
  // For these small numbers, (v+1+(v>>8))>>8 is exactly v/255, without a slow division.
  unsigned r=(a>>11)*q+(b>>11)*p+128,g=((a>>5)&63)*q+((b>>5)&63)*p+128,l=(a&31)*q+(b&31)*p+128;
  return ((r+((r-1)>>8))>>8)<<11 | ((g+((g-1)>>8))>>8)<<5 | ((l+((l-1)>>8))>>8);
}
inline bool visible(int y){return unsigned(y-topY)<bandHeight;}
inline void dot(int x,int y,int c){
  if(unsigned(x)<240 && visible(y)) pixels[(y-topY)*240+x]=c;
}
inline void box(int x,int y,int w,int h,int c){
  int x0=hi(0,x),x1=lo(240,x+w),y1=lo(topY+bandHeight,y+h);
  for(int j=hi(topY,y);j<y1;j++){
    uint16_t* row=pixels+240*(j-topY);
    for(int i=x0;i<x1;i++)row[i]=c;
  }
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
inline void thickLine(int x0,int y0,int x1,int y1,int r,int c){
  int dx=abs(x1-x0),dy=abs(y1-y0),steps=hi(dx,dy);
  if(steps<=0){disc(x0,y0,r,c);return;}
  for(int i=0;i<=steps;i++){
    int x=x0+(x1-x0)*i/steps;
    int y=y0+(y1-y0)*i/steps;
    if(r<=1)box(x-r,y-r,r*2+1,r*2+1,c);
    else disc(x,y,r,c);
  }
}
inline int oneX(int w,int t){return (w-t+t*3/4)/2;}
// Sleek geometric bold numeral (0-9) for Flip Clock, Rain, Arcade
inline void bigDigit(int x,int y,int w,int h,char ch,int c,int thick=5){
  if(ch<'0' || ch>'9')return;
  static const uint8_t segs[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
  uint8_t m=segs[ch-'0'];
  int t=clamp(thick,2,lo(w/3,h/5));
  int mid=h/2;
  // The 1 has its own shape in the middle of the cell. Plain segments push it to the right.
  if(ch=='1'){box(x+oneX(w,t),y,t,h,c);box(x+oneX(w,t)-t*3/4,y,t*3/4,t,c);return;}
  if(m&1)  box(x+1,y,w-2,t,c);                   // top
  if(m&2)  box(x+w-t,y+1,t,mid-1,c);             // top-right
  if(m&4)  box(x+w-t,y+mid,t,h-mid-1,c);         // bot-right
  if(m&8)  box(x+1,y+h-t,w-2,t,c);               // bottom
  if(m&16) box(x,y+mid,t,h-mid-1,c);             // bot-left
  if(m&32) box(x,y+1,t,mid-1,c);                 // top-left
  if(m&64) box(x+1,y+mid-t/2,w-2,t,c);           // middle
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
  char hm[6], date[11], dateBefore[11], sec[3], previous[6], full[9];
  int s, hour, minute, ms, yday, day, month, year;  // month is 0 to 11
  bool twelve, motion;
  const char* period;
  uint8_t theme=0, opt=0;
  char tag[4]={'I','S','T',0};
  char brand[11]={'K','A','D','R','A','N',0};
  Moment(const tm& t,int fraction,bool twelveHour,bool animate,uint8_t th=0,uint8_t op=0,const char* code="IST",const char* br="KADRAN"):
      s(t.tm_sec),hour(t.tm_hour),minute(t.tm_min),ms(fraction),yday(t.tm_yday),
      day(t.tm_mday),month(t.tm_mon),year(t.tm_year+1900),
      twelve(twelveHour),motion(animate),theme(th),opt(op){
    if(code){strncpy(tag,code,3);tag[3]=0;}
    if(br){strncpy(brand,br,10);brand[10]=0;}
    period=twelve?(hour>=12?"PM":"AM"):"24 H";
    strftime(hm,sizeof hm,twelve?"%I:%M":"%H:%M",&t);
    strftime(date,sizeof date,"%a %d %b",&t);
    for(char* p=date;*p;++p)*p=toupper(*p);
    strcpy(dateBefore,date);
    if(hour==0 && minute==0){
      // The date one minute ago, for faces that show the change
      tm eve=t;
      eve.tm_mday--;eve.tm_hour=12;eve.tm_isdst=-1;mktime(&eve);
      strftime(dateBefore,sizeof dateBefore,"%a %d %b",&eve);
      for(char* p=dateBefore;*p;++p)*p=toupper(*p);
    }
    strftime(sec,sizeof sec,"%S",&t);
    snprintf(full,sizeof full,"%s:%s",hm,sec);
    tm old=t;
    old.tm_min=(minute+59)%60;
    old.tm_hour=(hour+(minute==0?23:0))%24;
    strftime(previous,sizeof previous,twelve?"%I:%M":"%H:%M",&old);
  }
  // Seconds into the minute, smooth when motion is on
  float seconds() const {return s+(motion?ms/1000.f:0.f);}
  int dayMs() const {return ((hour*60+minute)*60+s)*1000+(motion?ms:0);}
  // "MON 14 DEC", with AM or PM after it on the 12-hour clock. out needs 14 chars.
  void dateLine(char* out) const {snprintf(out,14,twelve?"%.10s %.2s":"%.10s",date,period);}
  int phase(int periodMs) const {
    return motion?(((hour*60+minute)*60+s)*1000+ms)%periodMs:0;
  }
};
constexpr int rgb(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
// Blend one pixel toward c. p is 0 to 255.
inline void tint(int x,int y,int c,int p){
  if(p>0 && unsigned(x)<240 && visible(y)){
    uint16_t& px=pixels[(y-topY)*240+x];
    px=mix(px,c,p);
  }
}
// Soft round glow that fades to nothing at radius r
inline void glow(int x,int y,int r,int c,float strength){
  for(int j=hi(-r,topY-y);j<=lo(r,topY+bandHeight-1-y);j++)
    for(int i=-r;i<=r;i++){
      float d=sqrtf(float(i*i+j*j))/r;
      if(d<1)tint(x+i,y+j,c,int(strength*(1-d)*(1-d)));
    }
}
// Line with round ends and smooth edges. It can sit between pixels.
inline void seg(float x0,float y0,float x1,float y1,float r,int c){
  float dx=x1-x0,dy=y1-y0,len=dx*dx+dy*dy;
  if(len<1e-6f)len=1e-6f;
  int left=hi(0,int(floorf(fminf(x0,x1)-r-1))),right=lo(239,int(fmaxf(x0,x1)+r+1));
  int low=lo(topY+bandHeight-1,int(fmaxf(y0,y1)+r+1));
  for(int y=hi(topY,int(floorf(fminf(y0,y1)-r-1)));y<=low;y++)for(int x=left;x<=right;x++){
    float u=fminf(1,fmaxf(0,((x-x0)*dx+(y-y0)*dy)/len));
    float ex=x-x0-u*dx,ey=y-y0-u*dy,d2=ex*ex+ey*ey;
    if(d2<(r+0.5f)*(r+0.5f))tint(x,y,c,int((r+0.5f-sqrtf(d2))*255));
  }
}
// True if bigDigit(0,0,w,h,ch,...,t) would paint the pixel at (x,y)
inline bool digitInk(char ch,int x,int y,int w,int h,int t){
  if(ch<'0' || ch>'9' || x<0 || y<0 || x>=w || y>=h)return false;
  static const uint8_t segs[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
  uint8_t m=segs[ch-'0'];
  int mid=h/2;
  if(ch=='1'){int d=x-oneX(w,t);return d<t && (d>=0 || (d>=-(t*3/4) && y<t));}
  bool inX=x>=1 && x<w-1, upper=y>=1 && y<mid, lower=y>=mid && y<h-1;
  return ((m&1) && y<t && inX) || ((m&8) && y>=h-t && inX) ||
         ((m&64) && y>=mid-t/2 && y<mid-t/2+t && inX) ||
         (x>=w-t && (((m&2) && upper) || ((m&4) && lower))) ||
         (x<t && (((m&32) && upper) || ((m&16) && lower)));
}
// Moon of radius r at (x,y) with the real phase from sky (Sky.h).
// mirror shows the view from the southern half of the earth.
struct MoonInk{int lit,crater,dark,rim;};
inline void moonDisc(int x,int y,int r,float lit,bool waxing,bool mirror,const MoonInk& ink){
  // cos of the phase angle: 1 at new moon, -1 at full moon
  float c=1-2*lit;
  bool right=waxing!=mirror;
  for(int j=-r;j<=r;j++){
    if(!visible(y+j))continue;
    float w=sqrtf(float(r*r-j*j));
    for(int i=-int(w);i<=int(w);i++){
      float u=right?i:-i;
      bool on=u+0.5f>c*w;
      int col=on?ink.lit:ink.dark;
      if(on){
        int a=i+r/3,b=j+r/4,d=i-r/3,e=j-r/3;
        if(a*a+b*b<=r*r/9 || d*d+e*e<=r*r/20)col=ink.crater;
      }
      if(i*i+j*j>(r-1)*(r-1))col=on?mix(ink.lit,ink.rim,140):ink.rim;
      dot(x+i,y+j,col);
    }
  }
}
// 1/sqrt(v) with four correct digits. Much faster than sqrtf on the board.
// Plain memcpy would be a real function call there.
inline float root(float v){
  uint32_t bits;
  __builtin_memcpy(&bits,&v,4);
  bits=0x5f3759df-(bits>>1);
  float y;
  __builtin_memcpy(&y,&bits,4);
  y*=1.5f-0.5f*v*y*y;
  return y*(1.5f-0.5f*v*y*y);
}
// 1/v for v above 0, with four correct digits
inline float over(float v){
  uint32_t bits;
  __builtin_memcpy(&bits,&v,4);
  bits=0x7ef311c7-bits;
  float y;
  __builtin_memcpy(&y,&bits,4);
  y*=2-v*y;
  return y*(2-v*y);
}
constexpr int amber=0xFDA9, aqua=0x86F9, green=0x8FF2, dim=0x448B, night=0x0862, crt=0x0041;
} // namespace deck

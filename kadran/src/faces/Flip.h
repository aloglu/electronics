#pragma once
#include "../Paint.h"
namespace deck {

// Sleek geometric split-flap digit helper (clipped to top or bottom half)
inline void flipGeoHalf(int x,int y,int w,int h,char ch,int color,int clipY0,int clipY1,int thick){
  if(ch<'0' || ch>'9' || clipY1<=clipY0)return;
  static const uint8_t segs[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
  uint8_t m=segs[ch-'0'];
  int t=clamp(thick,2,lo(w/3,h/5));
  int mid=h/2;
  auto cbox=[&](int bx,int by,int bw,int bh){
    int y0=hi(by,clipY0), y1=lo(by+bh,clipY1);
    if(y1>y0)box(bx,y0,bw,y1-y0,color);
  };
  if(ch=='1'){cbox(x+oneX(w,t),y,t,h);cbox(x+oneX(w,t)-t*3/4,y,t*3/4,t);return;}
  if(m&1)  cbox(x+2,y,w-4,t);
  if(m&2)  cbox(x+w-t,y+2,t,mid-3);
  if(m&4)  cbox(x+w-t,y+mid+1,t,h-mid-3);
  if(m&8)  cbox(x+2,y+h-t,w-4,t);
  if(m&16) cbox(x,y+mid+1,t,h-mid-3);
  if(m&32) cbox(x,y+2,t,mid-3);
  if(m&64) cbox(x+2,y+mid-t/2,w-4,t);
}

inline void flipCard(int cx,int cy,int w,int h,char from,char to,int elapsed,
                     int topBg,int botBg,int fg,int hinge,int groove,int thick){
  int x0=cx-w/2, y0=cy-h/2;
  // Drop shadow & matte two-tone card
  box(x0+2,y0+3,w,h,groove);
  box(x0,y0,w,h/2,topBg);
  box(x0,cy,w,h/2,botBg);
  // Subtle top bevel highlight
  box(x0+1,y0,w-2,1,mix(topBg,0xFFFF,45));

  int dx=x0+6, dw=w-12, dy=y0+7, dh=h-14;
  bool turn=(from!=to && elapsed<360);
  flipGeoHalf(dx,dy,dw,dh,to,fg,y0,cy-1,thick);
  flipGeoHalf(dx,dy,dw,dh,turn?from:to,mix(fg,botBg,24),cy+1,y0+h,thick);

  if(turn){
    bool lower=elapsed>=180;
    int frac=abs(180-elapsed); // 180 -> 0 -> 180
    int fh=frac*(h/2)/180;
    if(fh>1){
      int flapBg=lower?mix(botBg,topBg,80):mix(topBg,groove,60);
      int fy=lower?cy+1:cy-fh;
      box(x0,fy,w,fh,flapBg);
      int shaded=mix(groove,fg,clamp(80+frac,0,255));
      flipGeoHalf(dx,dy,dw,dh,lower?to:from,shaded,fy,fy+fh,thick);
    }
  }
  // Center split groove & metallic side pins
  box(x0,cy-1,w,2,groove);
  box(x0-1,cy-4,3,8,hinge);
  box(x0+w-2,cy-4,3,8,hinge);
}

void drawFlip(const Moment& t){
  // Themes: 0=Charcoal, 1=Dieter Cream, 2=Vermilion, 3=Midnight
  struct Pal{int bg,topC,botC,fg,acc,hinge,groove;};
  static const Pal pals[4]={
    {0x0841,0x2966,0x2125,0xFF9C,0xFDA5,0x7BEF,0x0000}, // Charcoal + Ivory
    {0xE71A,0xFFFF,0xEF5C,0x18E3,0xE224,0x8C71,0xB596}, // Dieter Cream + Ink
    {0x0841,0x2104,0x18C3,0xFFFF,0xE224,0xE224,0x0000}, // Matte Black + Vermilion
    {0x00A4,0x11A8,0x0946,0xE7FF,0x3E9F,0x53B3,0x0041}, // Midnight Blue + Cyan
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);
  ring(120,120,114,mix(p.bg,p.hinge,90));

  bool minimal=(t.opt&1)==1;
  int cy=minimal?120:104;

  label(120,minimal?38:28,t.date,2,1,p.acc);

  int phase=t.motion?t.ms:400;
  int xs[4]={39,85,155,201};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    flipCard(xs[i],cy,42,74,t.previous[idx],t.hm[idx],t.s==0?phase:400,
             p.topC,p.botC,p.fg,p.hinge,p.groove,5);
  }
  // Crisp vertical colon dots
  disc(120,cy-14,3,p.acc);
  disc(120,cy+14,3,p.acc);

  if(!minimal){
    int prev=(t.s+59)%60;
    flipCard(103,176,28,42,'0'+prev/10,t.sec[0],phase,p.topC,p.botC,p.fg,p.hinge,p.groove,3);
    flipCard(137,176,28,42,'0'+prev%10,t.sec[1],phase,p.topC,p.botC,p.fg,p.hinge,p.groove,3);
    drawBrand(120,210,t.brand,3,p.hinge);
  }else{
    label(120,186,t.period,2,2,p.hinge);
  }
}
}

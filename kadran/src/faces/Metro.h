#pragma once
#include "../Paint.h"
namespace deck {

inline void solariCell(int x,int y,int w,int h,char c,bool flipping,int tileTop,int tileBot,int fg,int pin){
  box(x+1,y+2,w,h,0x0000);
  box(x,y,w,h/2,tileTop);
  box(x,y+h/2,w,h-h/2,tileBot);
  if(flipping){
    box(x+1,y+h/2-2,w-2,4,mix(tileTop,fg,60));
  }else if(c && c!=' '){
    char g[2]={c,0};
    int scale=(w>=24)?3:2;
    int ty=y+(h-7*scale)/2;
    label(x+w/2,ty,g,scale,0,fg);
  }
  box(x,y+h/2,w,1,0x0000);
  dot(x,y+h/2,pin);dot(x+w-1,y+h/2,pin);
}

void drawMetro(const Moment& t){
  // Themes: 0=Classic Gold, 1=Swiss Red, 2=Lufthansa Blue, 3=Warm Cream
  struct Pal{int bg,hdrBg,hdrFg,tileT,tileB,fgMain,fgSub,acc,pin;};
  static const Pal pals[4]={
    {0x0841,0xFE25,0x1081,0x2125,0x18C3,0xFE25,0xE71C,0xFE25,0x7BEF}, // Classic Solari Gold
    {0x1082,0xD8E4,0xFFFF,0x2945,0x18E3,0xFFFF,0xF7BE,0xD8E4,0x94B2}, // Swiss Red
    {0x0083,0x01AF,0xFE25,0x1147,0x08E5,0xFFFF,0xFE25,0xFE25,0x53B3}, // Lufthansa Blue
    {0x2104,0x3986,0xF759,0xF759,0xE6D6,0x18C3,0x4208,0xE224,0x8C51}, // Warm Cream
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  // Airport departure header strip
  box(0,0,240,48,p.hdrBg);
  label(120,22,"DEPARTURES",2,1,p.hdrFg);
  box(16,52,208,1,p.acc);

  // Row 1: Big HH : MM split-flap tiles
  label(120,58,"LOCAL TIME",1,2,p.acc);
  int phase=t.motion?t.ms:500;
  bool minFlip=(t.s==0 && phase<240);
  int tx[4]={24,62,138,176};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    bool fl=minFlip && (t.previous[idx]!=t.hm[idx]);
    solariCell(tx[i],72,34,46,t.hm[idx],fl,p.tileT,p.tileB,p.fgMain,p.pin);
  }
  // Blinking boarding colon
  bool blink=!t.motion || ((t.ms/500)&1)==0;
  disc(118,88,3,blink?p.acc:p.tileT);
  disc(118,103,3,blink?p.acc:p.tileT);

  // Row 2: City Code (or Gate) + Seconds flap tiles
  box(18,126,204,1,mix(p.bg,p.acc,110));
  int mode=t.opt%3;
  const char* leftHdr=(mode==0)?"GATE":(mode==1)?"ORIGIN":"FLIGHT";
  label(66,132,leftHdr,1,2,p.acc);
  label(172,132,"SEC",1,2,p.acc);

  char leftTxt[4]={'I','S','T',0};
  if(mode==0){
    // Day-of-month gate code e.g. G13
    leftTxt[0]='G';leftTxt[1]=t.date[4];leftTxt[2]=t.date[5];
  }else{
    leftTxt[0]=t.tag[0]?t.tag[0]:'I';
    leftTxt[1]=t.tag[1]?t.tag[1]:'S';
    leftTxt[2]=t.tag[2]?t.tag[2]:'T';
  }
  bool secFlip=(t.motion && t.ms<180);
  for(int i=0;i<3;i++){
    bool fl=(t.motion && t.s==0 && t.ms>i*80 && t.ms<i*80+140);
    solariCell(24+i*27,145,23,30,leftTxt[i],fl,p.tileT,p.tileB,p.fgSub,p.pin);
  }
  solariCell(148,145,25,30,t.sec[0],secFlip && (t.s%10==0),p.tileT,p.tileB,p.fgMain,p.pin);
  solariCell(177,145,25,30,t.sec[1],secFlip,p.tileT,p.tileB,p.fgMain,p.pin);

  // Bottom date strip + boarding progress bar
  box(34,183,172,1,mix(p.bg,p.acc,110));
  label(120,191,t.date,2,0,p.acc);
  int barW=110;
  int bx=65, filled=(t.s*barW)/60;
  box(bx,212,barW,3,p.tileT);
  box(bx,212,filled,3,p.acc);
}
}

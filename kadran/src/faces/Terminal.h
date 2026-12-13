#pragma once
#include "../Paint.h"
namespace deck {

void drawTerminal(const Moment& t){
  // Themes: 0=CRT Green, 1=Amber P3, 2=Ice Cyan, 3=Paper White
  struct Pal{int bg,fg,dimC,scan;};
  static const Pal pals[4]={
    {0x0041,0x8FF2,0x448B,0x4D4B}, // CRT Green
    {0x1020,0xFDA9,0x7A42,0x9B24}, // Amber P3
    {0x0063,0x86F9,0x2B4D,0x44B4}, // Ice Cyan
    {0x0841,0xFFFF,0x8410,0xA514}, // Paper White
  };
  const Pal& p=pals[t.theme&3];
  bool scanlines=(t.opt&1)==0;
  box(0,topY,240,bandHeight,p.bg);

  int band=topY/80;
  if(band==0){
    label(120,24,"LOCAL",2,3,p.dimC);
    box(46,46,148,1,p.dimC);
    label(120,56,t.date,2,2,p.fg);
  }
  if(band==1){
    label(120,90,t.hm,7,0,p.fg);
    if(scanlines){
      for(int y=92;y<140;y+=3)
        for(int x=12;x<228;++x)
          if(pixels[(y-topY)*240+x]==p.fg)box(x,y,1,1,p.scan);
    }
    box(24,151,192,2,p.dimC);
  }
  if(band==2){
    label(78,169,"SEC",2,1,p.dimC);
    label(138,162,t.sec,4,0,p.fg);
    // Blinking terminal block cursor
    if(!t.motion || ((t.ms/500)&1)==0){
      box(176,164,10,24,p.fg);
    }
    label(120,204,t.period,1,2,p.dimC);
  }
}
}

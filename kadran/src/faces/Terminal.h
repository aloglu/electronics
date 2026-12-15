#pragma once
#include "../Paint.h"
#include "../Sky.h"
namespace deck {

// A shell session. The date, the time and the sky are the output of commands.
// Everything that changes each second is in the lowest band, so the sketch can redraw only that.
void drawTerminal(const Moment& t){
  // Themes: 0=CRT Green, 1=Amber, 2=Ice, 3=Paper
  struct Pal{int bg,fg,dimC;};
  static const Pal pals[4]={
    {rgb(4,14,8),rgb(140,255,150),rgb(70,160,90)},
    {rgb(16,8,2),rgb(255,180,80),rgb(176,108,40)},
    {rgb(2,10,18),rgb(140,230,255),rgb(70,140,180)},
    {rgb(236,232,222),rgb(30,30,34),rgb(110,106,98)},
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);
  // Left-aligned text in the large size. All rows start at the same column.
  auto text=[&](int y,const char* s,int c){
    for(int x=47;*s;++s,x+=12){char g[2]={*s,0};label(x,y,g,2,0,c);}
  };
  char row[32];
  text(36,"$ date",p.dimC);
  t.dateLine(row);text(56,row,p.fg);
  label(129,80,t.hm,6,0,p.fg);

  text(130,"$ sky",p.dimC);
  if(sky.located && !sky.polar){
    // Up arrow, sunrise, down arrow, sunset in the 5x7 font
    char rise[6],set[6];
    Sky::clock(rise,sky.rise,t.twelve);Sky::clock(set,sky.set,t.twelve);
    snprintf(row,sizeof row,"\x18%s \x19%s",rise,set);
  }else if(sky.located)strcpy(row,sky.polar>0?"sun all day":"no sun today");
  else strcpy(row,sky.waxing?"moon waxing":"moon waning");
  text(150,row,p.fg);
  snprintf(row,sizeof row,"moon %d%%",int(sky.moonLit*100+0.5f));
  text(170,row,p.fg);

  // The prompt waits for the next minute
  int n=snprintf(row,sizeof row,"$ sleep %d",60-t.s);
  text(191,row,p.dimC);
  if(!t.motion || t.ms<500)box(42+n*12,190,10,16,p.fg);

  // Opt 0 = scanlines, Opt 1 = clean
  if((t.opt&1)==0)
    for(int y=(topY+2)/3*3;y<topY+bandHeight;y+=3)
      for(int x=0;x<240;x++){
        uint16_t& px=pixels[(y-topY)*240+x];
        if(px!=p.bg)px=mix(px,p.bg,60);
      }
}
}

#pragma once
#include "../Paint.h"
namespace deck {

void drawMatrix(const Moment& t){
  // Themes: 0=Classic Green, 1=Red Pill, 2=Gold, 3=Cyan
  struct Pal{int bg,head,bright,mid,tail,fg;};
  static const Pal pals[4]={
    {0x0020,0xDFDD,0x07E8,0x04A4,0x01C1,0xEFFF}, // Classic Matrix Green
    {0x1000,0xFD96,0xF842,0x9001,0x3800,0xFFF6}, // Red Pill
    {0x0820,0xFFF0,0xFEA4,0x9B41,0x4160,0xFFFF}, // Gold
    {0x0042,0xE7FF,0x3F3F,0x1B94,0x0987,0xFFFF}, // Cyan
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  // 20 vertical glyph streams (Opt 0=Dense, Opt 1=Sparse)
  int stepCol=(t.opt&1)?2:1;
  int tick=t.phase(60000)/110;
  for(int col=0;col<20;col+=stepCol){
    int x=6+col*12;
    int speed=1+(noise(col+17)%3);
    int len=6+(noise(col+53)%7);
    int headRow=((noise(col+91)%26)+(tick*speed)/2)%28;
    for(int r=0;r<22;r++){
      int y=6+r*11;
      if(y+8<topY || y>topY+bandHeight)continue;
      int dist=(headRow-r+28)%28;
      if(dist>=len)continue;
      char ch=char(33+(noise(col*37+r*13+(tick/(2+col%3)))%90));
      char g[2]={ch,0};
      int c=(dist==0)?p.head:(dist<3)?p.bright:(dist<len-2)?p.mid:p.tail;
      label(x+3,y,g,1,0,c);
    }
  }

  // Carved-out glowing time window
  box(26,82,188,76,p.bg);
  box(26,82,188,1,p.mid);
  box(26,157,188,1,p.mid);
  int dx[4]={34,76,132,174};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    bigDigit(dx[i],90,32,58,t.hm[idx],p.bright,5);
    bigDigit(dx[i]+1,91,30,56,t.hm[idx],p.fg,3);
  }
  disc(120,108,3,p.head);
  disc(120,132,3,p.head);

  box(68,54,104,16,p.bg);
  label(120,58,t.date,1,2,p.bright);
  box(96,170,48,16,p.bg);
  label(120,174,t.sec,2,1,p.head);
}
}

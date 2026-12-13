#pragma once
#include "../Paint.h"
namespace deck {

void drawLavaLamp(const Moment& t){
  // Themes: 0=Sunset, 1=Acid Lime, 2=Deep Ocean, 3=Ultraviolet
  struct Pal{int bg,glow,mid,core,fg;};
  static const Pal pals[4]={
    {0x1002,0x7063,0xE224,0xFE67,0xFFFF}, // Sunset
    {0x0062,0x0A83,0x3EE5,0xDFC7,0xFFFF}, // Acid Lime
    {0x0044,0x016B,0x1B9B,0x8EFF,0xFFFF}, // Deep Ocean
    {0x1004,0x506D,0xB137,0xFB9E,0xFFFF}, // Ultraviolet
  };
  const Pal& p=pals[t.theme&3];

  // 5 gently drifting metaballs (Opt 0=Calm, Opt 1=Energetic)
  int period=(t.opt&1)?9000:22000;
  float ph=t.phase(period)*tau/float(period);
  int bx[5], by[5], br2[5]={1150,900,1350,800,1050};
  bx[0]=120+int(58.f*sinf(ph*1.0f));
  by[0]=120+int(62.f*cosf(ph*1.0f+0.6f));
  bx[1]=120+int(64.f*cosf(ph*2.0f+1.3f));
  by[1]=120+int(54.f*sinf(ph*1.0f+2.1f));
  bx[2]=120+int(48.f*sinf(ph*2.0f+3.0f));
  by[2]=120+int(66.f*cosf(ph*2.0f+0.2f));
  bx[3]=120+int(68.f*cosf(ph*1.0f+4.2f));
  by[3]=120+int(46.f*sinf(ph*3.0f+1.1f));
  bx[4]=120+int(52.f*sinf(ph*3.0f+2.4f));
  by[4]=120+int(58.f*cosf(ph*1.0f+3.7f));

  // Render on 4x4 grid (60x20 per band -> ultra-fast, organic look)
  for(int y=topY;y<topY+bandHeight;y+=4){
    int dyc=y+2-120;
    for(int x=0;x<240;x+=4){
      int dxc=x+2-120;
      if(dxc*dxc+dyc*dyc>14400){
        box(x,y,4,4,p.bg);
        continue;
      }
      int field=0;
      for(int k=0;k<5;k++){
        int dx=(x+2)-bx[k], dy=(y+2)-by[k];
        int d2=dx*dx+dy*dy+64;
        field+=(br2[k]*256)/d2;
      }
      int col=p.bg;
      if(field>420) col=p.core;
      else if(field>275) col=mix(p.mid,p.core,(field-275)*255/145);
      else if(field>175) col=mix(p.glow,p.mid,(field-175)*255/100);
      else if(field>105) col=mix(p.bg,p.glow,(field-105)*255/70);
      box(x,y,4,4,col);
    }
  }

  // Floating crisp minimal clock with subtle shadow
  int dx[4]={28,72,134,178};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    bigDigit(dx[i]+2,90,34,60,t.hm[idx],0x0000,6);
    bigDigit(dx[i],88,34,60,t.hm[idx],p.fg,6);
  }
  disc(121,106,4,0x0000);disc(121,130,4,0x0000);
  disc(120,105,3,p.fg);disc(120,129,3,p.fg);

  label(121,169,t.date,1,2,0x0000);
  label(120,168,t.date,1,2,p.fg);
}
}

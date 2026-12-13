#pragma once
#include "../Paint.h"
namespace deck {

void drawSwissRail(const Moment& t){
  // Themes: 0=Classic White, 1=Inverted Black, 2=Vintage Cream, 3=Bauhaus Yellow
  struct Pal{int bg,inkC,sub,secC,bezel;};
  static const Pal pals[4]={
    {0xF79E,0x1082,0x738E,0xD8E4,0xC618}, // Classic Mondaine White
    {0x0841,0xF79E,0x738E,0xE8E4,0x2945}, // Inverted Black
    {0xF739,0x2104,0x732C,0xDF44,0xCE76}, // Vintage Cream
    {0xED85,0x1082,0x62C3,0xD8E4,0xC503}, // Bauhaus Yellow
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);
  ring(120,120,116,p.bezel);

  // 60 minute ticks & bold Swiss baton hour indices
  for(int i=0;i<60;i++){
    float a=i*tau/60.f;
    float sa=sinf(a), ca=-cosf(a);
    bool hr=(i%5==0);
    int r0=hr?88:102, r1=112;
    int x0=120+int(r0*sa), y0=120+int(r0*ca);
    int x1=120+int(r1*sa), y1=120+int(r1*ca);
    if(hr) thickLine(x0,y0,x1,y1,(i%15==0)?3:2,p.inkC);
    else line(x0,y0,x1,y1,p.inkC);
  }

  // Minimal dial wordmark (text or emoji sprite) + date window at 6 o'clock
  drawBrand(120,66,t.brand,2,p.sub);
  char dayBuf[7];
  snprintf(dayBuf,sizeof dayBuf,"%.6s",t.date+4); // "13 DEC"
  box(92,158,56,16,mix(p.bg,p.bezel,120));
  label(120,162,dayBuf,1,1,p.inkC);

  // Hour & minute hands
  float mAngle=(t.minute+t.s/60.f)*tau/60.f;
  float hAngle=((t.hour%12)+t.minute/60.f)*tau/12.f;

  // Hour hand (thick baton with counterweight)
  thickLine(120-int(14*sinf(hAngle)),120+int(14*cosf(hAngle)),
            120+int(58*sinf(hAngle)),120-int(58*cosf(hAngle)),4,p.inkC);
  // Minute hand (long crisp baton with counterweight)
  thickLine(120-int(18*sinf(mAngle)),120+int(18*cosf(mAngle)),
            120+int(84*sinf(mAngle)),120-int(84*cosf(mAngle)),3,p.inkC);

  // Signature red lollipop second hand (Opt 0=Smooth sweep, Opt 1=Tick)
  float sVal=(t.opt&1)?float(t.s):(t.s+(t.motion?t.ms/1000.f:0.f));
  float sAngle=sVal*tau/60.f;
  thickLine(120-int(22*sinf(sAngle)),120+int(22*cosf(sAngle)),
            120+int(78*sinf(sAngle)),120-int(78*cosf(sAngle)),1,p.secC);
  disc(120+int(76*sinf(sAngle)),120-int(76*cosf(sAngle)),7,p.secC);
  disc(120,120,5,p.secC);
  disc(120,120,2,p.bg);
}
}

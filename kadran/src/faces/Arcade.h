#pragma once
#include "../Paint.h"
namespace deck {

void drawArcade(const Moment& t){
  // Themes: 0=Classic Yellow, 1=Neon Pink, 2=Mint, 3=Amber
  struct Pal{int bg,wall,dotC,hero,fg,sub;};
  static const Pal pals[4]={
    {0x0022,0x19BF,0xFDA9,0xFFE0,0xFFFF,0x3E9F}, // Classic Pac Yellow + Maze Blue
    {0x1004,0x061E,0xFF9E,0xF81B,0xFFFF,0x3F3F}, // Neon Pink + Cyan
    {0x0042,0x781B,0xE7FF,0x3FE9,0xFFFF,0x8FF2}, // Mint + Purple
    {0x1020,0x52AA,0xFED4,0xFDA5,0xFFF6,0xE224}, // Amber + Slate
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  // Concentric neon arcade maze walls
  ring(120,120,114,p.wall);
  ring(120,120,113,p.wall);
  ring(120,120,90,p.wall);
  ring(120,120,89,p.wall);

  // 60 pellets around r=102 track; chomper eats them each second!
  float sPos=t.s+(t.motion?t.ms/1000.f:0.f);
  bool rainbow=(t.opt&1)==1;
  for(int i=0;i<60;i++){
    if(!rainbow && i<t.s)continue; // eaten!
    float a=i*tau/60.f;
    int px=120+int(102.f*sinf(a));
    int py=120-int(102.f*cosf(a));
    bool power=(i%15==0);
    int c=p.dotC;
    if(rainbow && i<t.s){
      static const int rb[4]={0xF800,0xFFE0,0x07E0,0x07FF};
      c=rb[(i/2)&3];
    }
    disc(px,py,power?3:1,c);
  }

  // Animated chomping arcade hero at current second position
  float ha=sPos*tau/60.f;
  int hx=120+int(102.f*sinf(ha));
  int hy=120-int(102.f*cosf(ha));
  disc(hx,hy,8,p.hero);
  // Open/close mouth wedge facing forward tangent
  bool mouthOpen=!t.motion || ((t.ms/160)&1)==0;
  if(mouthOpen){
    float dir=ha+tau*0.25f; // tangent clockwise
    for(int d=-2;d<=2;d++){
      float ma=dir+d*0.18f;
      line(hx,hy,hx+int(9.f*sinf(ma)),hy-int(9.f*cosf(ma)),p.bg);
    }
  }

  // Retro arcade score/date header & big center time
  label(120,56,"1UP",1,2,p.hero);
  label(120,69,t.date,1,1,p.sub);

  int dx[4]={42,78,128,164};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    bigDigit(dx[i],92,30,54,t.hm[idx],p.fg,5);
  }
  disc(120,108,3,p.hero);
  disc(120,130,3,p.hero);

  char lvl[10];
  snprintf(lvl,sizeof lvl,"SEC %s",t.sec);
  label(120,162,lvl,1,2,p.sub);
}
}

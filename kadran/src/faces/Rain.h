#pragma once
#include "../Paint.h"
namespace deck {

void drawRain(const Moment& t){
  // Themes: 0=Neon City, 1=Midnight Blue, 2=Streetlamp Amber, 3=Storm Mono
  struct Pal{int skyTop,skyMid,bldg,win,bokehA,bokehB,drop,dropHi,fg,sub;};
  static const Pal pals[4]={
    {0x0806,0x31F0,0x0866,0x2270,0xF9F3,0x273F,0x5395,0x97BF,0xFFFF,0x96FF}, // Neon City
    {0x0024,0x09AE,0x0045,0x12D3,0x3E9F,0x86FF,0x4B57,0xCE7F,0xFFFF,0x7DFF}, // Midnight Blue
    {0x1041,0x4163,0x1042,0x5223,0xFDA5,0xE224,0x7369,0xFED4,0xFFF6,0xFDA9}, // Streetlamp Amber
    {0x0841,0x2966,0x1082,0x4228,0x94B2,0xC618,0x632C,0xE71C,0xFFFF,0xBDF7}, // Storm Mono
  };
  const Pal& p=pals[t.theme&3];

  // Atmospheric gradient sky
  for(int y=topY;y<topY+80;y++){
    box(0,y,240,1,mix(p.skyTop,p.skyMid,hi(0,230-abs(128-y)*2)));
  }
  // Distant skyline silhouettes & lit windows
  for(int i=0;i<24;i++){
    int x=i*10, y=48+noise(i)%84;
    box(x,y,10,112,p.bldg);
    for(int j=0;j<12;j++)
      if(noise(i*12+j)%3==0)box(x+2,y+4+j*8,3,3,p.win);
  }
  // Glowing bokeh lights & wet street reflections
  for(int i=0;i<9;i++){
    int x=13+i*27, y=72+noise(i+4)%78, c=(i&1)?p.bokehA:p.bokehB;
    for(int r=10;r>0;r-=2)disc(x,y,r,mix(p.bldg,c,210-r*18));
    for(int j=0;j<24;j++){
      int offset=noise(i*91+j+t.phase(4200)/200)%13;
      box(x-9+offset,164+j*3,3+(j%8),1,mix(p.skyTop,c,140-j*5));
    }
  }
  // Falling angled rain streaks (Opt 0=Downpour, 1=Drizzle)
  int drops=(t.opt&1)?36:80;
  for(int i=0;i<drops;i++){
    int y=(noise(i)%258+t.phase(7200)*(1+i%4)*258/7200)%258-10;
    int x=(noise(809+i)%262)-y/9;
    line(x,y,x-1,y+7,p.drop);
    if(i%4==0){disc(x-1,y+8,2,p.bldg);dot(x-2,y+7,p.dropHi);}
  }

  // Clean floating typography — no heavy black boxes!
  // Subtle dark shadow behind bold geometric numerals for crisp legibility
  int dx[4]={28,72,134,178};
  for(int i=0;i<4;i++){
    int idx=i+(i>=2);
    bigDigit(dx[i]+2,88,34,62,t.hm[idx],0x0000,6);
    bigDigit(dx[i],86,34,62,t.hm[idx],p.fg,6);
  }
  disc(120+1,105+1,4,0x0000);disc(120+1,129+1,4,0x0000);
  disc(120,105,3,p.sub);disc(120,129,3,p.sub);

  // Clean date above and subtle seconds below
  label(121,57,t.date,1,3,0x0000);
  label(120,56,t.date,1,3,p.sub);

  label(121,167,t.sec,2,3,0x0000);
  label(120,166,t.sec,2,3,p.fg);
}
}

#pragma once
#include "../Paint.h"
namespace deck {

void drawRadar(const Moment& t){
  // Themes: 0=Classic Green, 1=Amber Sonar, 2=Sub Red, 3=Ice Cyan
  struct Pal{int bg,sweepLo,sweepHi,ringC,tick,blipHi,blipLo,pingHi,fg,sub;};
  static const Pal pals[4]={
    {0x0041,0x0081,0x04C6,0x0226,0x03AB,0x078A,0x0162,0x9FF4,0xBFF5,0x87F0}, // Classic Green
    {0x1020,0x2040,0x9300,0x4180,0x6280,0xFDA5,0x4160,0xFFF0,0xFFE8,0xFDA9}, // Amber Sonar
    {0x1000,0x2000,0x9000,0x4000,0x6800,0xF8A2,0x4000,0xFDB6,0xFDE8,0xFB2C}, // Sub Red
    {0x0063,0x00C6,0x04B5,0x024A,0x03D3,0x5FBF,0x01A8,0xCFFF,0xE7FF,0x86F9}, // Ice Cyan
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  // Opt 0 = Fast 6s sweep, Opt 1 = Real-time 60s second-hand sweep
  int angle=(t.opt&1)
    ? ((t.s*1000+(t.motion?t.ms:0))*360/60000)
    : (t.phase(6000)*360/6000);

  for(int i=79;i>=0;i--){
    float a=(angle-i)*tau/360;
    line(120,120,120+110*sinf(a),120-110*cosf(a),mix(p.sweepLo,p.sweepHi,(80-i)*3));
  }
  for(int r=22;r<=110;r+=22) ring(120,120,r,p.ringC);
  for(int i=0;i<60;i++){
    float a=i*tau/60;
    int r=i%5?110:0;
    line(120+r*sinf(a),120-r*cosf(a),120+114*sinf(a),120-114*cosf(a),i%5?p.tick:p.ringC);
  }
  for(int i=0;i<10;i++){
    int bearing=(i*137+15)%360, r=59+noise(i)%44;
    float a=bearing*tau/360;
    int x=120+r*sinf(a), y=120-r*cosf(a), age=(angle-bearing+360)%360;
    disc(x,y,2,mix(p.blipHi,p.blipLo,lo(255,age)));
    if(age<70)ring(x,y,4+age/12,mix(p.pingHi,p.ringC,age*3));
  }
  box(33,94,174,52,p.bg);
  box(34,94,172,1,p.tick);box(34,145,172,1,p.tick);
  label(120,103,t.hm,5,1,p.fg);
  box(84,58,72,16,p.bg);label(120,62,t.date,1,1,p.sub);
  disc(120,178,19,p.bg);ring(120,178,19,p.sweepHi);
  label(120,171,t.sec,2,1,p.fg);
}
}

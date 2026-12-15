#pragma once
#include "../Paint.h"
namespace deck {

// The sweep paints the time. Digits flare as the beam passes, then fade like phosphor.
void drawRadar(const Moment& t){
  // Themes: 0=P1 Green, 1=P3 Amber, 2=P7 Blue, 3=Ice
  struct Pal{int bg,lo,hot,ringC,beam,txt;};
  static const Pal pals[4]={
    {rgb(0,12,5),rgb(10,60,30),rgb(170,255,190),rgb(0,70,34),rgb(0,120,60),rgb(80,200,120)},
    {rgb(16,8,0),rgb(80,40,0),rgb(255,210,120),rgb(80,44,0),rgb(150,80,0),rgb(240,160,60)},
    {rgb(2,4,14),rgb(70,70,10),rgb(210,225,255),rgb(20,30,80),rgb(60,90,200),rgb(150,170,255)},
    {rgb(0,10,16),rgb(10,50,70),rgb(200,250,255),rgb(0,60,80),rgb(0,110,150),rgb(100,210,240)},
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  // Opt 0 = 4 s sweep, Opt 1 = 60 s sweep
  bool slow=t.opt&1;
  float ang=slow?t.seconds()*6:t.phase(4000)*0.09f;
  for(int i=70;i>=0;i--){
    float a=(ang-i)*tau/360;
    line(120,120,120+112*sinf(a),120-112*cosf(a),mix(p.bg,p.beam,int((70-i)*2.4f)));
  }
  for(int r=28;r<=112;r+=28)ring(120,120,r,p.ringC);
  if(visible(120))box(8,120,225,1,p.ringC);
  box(120,8,1,225,p.ringC);
  for(int i=0;i<60;i++){
    float a=i*tau/60,sa=sinf(a),ca=cosf(a);
    int r0=i%5?110:104;
    line(120+r0*sa,120-r0*ca,120+115*sa,120-115*ca,i<=t.s?p.txt:p.ringC);
  }

  // Digits as 2x2 phosphor dots, as bright as the time since the beam passed
  static const int xs[4]={40,78,132,170};
  for(int y=hi(92,topY);y<lo(146,topY+bandHeight);y++){
    if(y%3==2)continue;
    for(int k=0;k<5;k++){
      int x0=k<4?xs[k]:117,x1=k<4?xs[k]+30:124;
      for(int x=x0;x<x1;x++){
        if(x%3==2)continue;
        int d1=(x-120)*(x-120);
        bool on=k<4?digitInk(t.hm[k+(k>1)],x-x0,y-92,30,54,8)
                   :d1+(y-106)*(y-106)<=9 || d1+(y-132)*(y-132)<=9;
        if(!on)continue;
        float b=0.85f;
        if(t.motion || slow){
          float age=fmodf(ang-atan2f(x-120,120-y)*360/tau+720,360);
          float f=1-age/300;
          b=0.3f+(f>0?0.7f*f*f:0);
        }
        dot(x,y,mix(p.lo,p.hot,int(b*255)));
      }
    }
  }
  for(int i=0;i<9;i++){
    int bearing=(i*137+15)%360,r=40+noise(i)%66;
    // Keep the targets off the digits
    if(r>58 && r<80 && (bearing<70 || bearing>290 || (bearing>110 && bearing<250)))continue;
    float a=bearing*tau/360;
    int x=120+r*sinf(a),y=120-r*cosf(a),age=int(ang-bearing+360)%360;
    disc(x,y,2,mix(p.hot,p.lo,age));
    if(age<60)ring(x,y,4+age/10,mix(p.hot,p.bg,age*4));
  }
  char text[14];
  t.dateLine(text);label(120,62,text,1,1,p.txt);
  snprintf(text,sizeof text,"SEC %s",t.sec);label(120,168,text,1,2,p.txt);
}
}

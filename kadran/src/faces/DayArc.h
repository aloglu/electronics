#pragma once
#include "../Paint.h"
#include "../Sky.h"
namespace deck {

// The whole day as a ring. The sun rides it by day, and the moon by night.
// Without a saved location the ring shows daylight from 06:00 to 18:00.
void drawDayArc(const Moment& t){
  // Themes: 0=Dusk, 1=Daylight, 2=Mono, 3=Aurora
  struct Pal{int bg,d0,d1,n0,n1,fg,sub,acc,tick;};
  static const Pal pals[4]={
    {rgb(6,8,20),rgb(255,120,40),rgb(255,225,120),rgb(70,50,120),rgb(22,30,70),rgb(240,236,225),rgb(150,156,190),rgb(255,190,110),rgb(110,118,160)},
    {rgb(238,232,220),rgb(240,110,40),rgb(250,190,60),rgb(120,110,150),rgb(70,80,120),rgb(30,30,40),rgb(100,96,90),rgb(200,90,30),rgb(150,144,136)},
    {rgb(8,8,8),rgb(160,160,160),rgb(250,250,250),rgb(70,70,70),rgb(36,36,36),rgb(250,250,250),rgb(150,150,150),rgb(220,220,220),rgb(110,110,110)},
    {rgb(2,10,14),rgb(60,220,160),rgb(200,255,200),rgb(110,50,140),rgb(20,40,70),rgb(225,255,240),rgb(120,180,170),rgb(120,255,190),rgb(70,120,120)},
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  int rise=sky.located?sky.rise:360,set=sky.located?sky.set:1080,polar=sky.located?sky.polar:0;
  // Opt 0 = midnight at the bottom, Opt 1 = midnight at the top
  float turn=(t.opt&1)?0:tau/2;
  auto spot=[&](float minute,int r,int& x,int& y){
    float a=minute*tau/1440+turn;
    x=120+r*sinf(a);y=120-r*cosf(a);
  };
  auto up=[&](int m){
    if(polar)return polar>0;
    return rise<set?m>=rise && m<set:m>=rise || m<set;
  };
  auto gap=[](int a,int b){int d=abs(a-b);return lo(d,1440-d);};
  int now=t.hour*60+t.minute,x,y;
  for(int m=0;m<1440;m+=2){
    spot(m,102,x,y);
    if(y+5<topY || y-5>=topY+bandHeight)continue;
    int edge=polar?999:lo(gap(m,rise),gap(m,set));
    int c=up(m)?mix(p.d0,p.d1,edge*11/5):mix(p.n0,p.n1,edge*3);
    disc(x,y,5,mix(p.bg,c,m<=now?255:140));
  }
  for(int h=0;h<24;h++){
    spot(h*60,89,x,y);
    if(h%6)dot(x,y,p.tick);else disc(x,y,1,p.tick);
  }

  spot(now+t.s/60.f,102,x,y);
  if(up(now)){
    glow(x,y,16,p.d1,160);disc(x,y,6,mix(p.d1,0xFFFF,160));
  }else{
    glow(x,y,13,p.n0,140);
    static const MoonInk ink={rgb(240,238,225),rgb(200,200,200),rgb(20,24,40),rgb(80,90,120)};
    moonDisc(x,y,7,sky.moonLit,sky.waxing,sky.located && sky.lat<0,ink);
  }

  char text[24];
  label(120,92,t.hm,5,1,p.fg);
  t.dateLine(text);label(120,136,text,1,2,p.sub);
  if(!sky.located){
    snprintf(text,sizeof text,"MOON %d%%",int(sky.moonLit*100+0.5f));
    label(120,152,text,1,1,p.acc);
    return;
  }
  char a[6],b[6];
  Sky::clock(a,rise,t.twelve);Sky::clock(b,set,t.twelve);
  if(polar)strcpy(text,polar>0?"MIDNIGHT SUN":"POLAR NIGHT");
  else snprintf(text,sizeof text,"\x18%s  \x19%s",a,b);
  label(120,152,text,1,1,p.acc);
  int len=polar?(polar>0?1440:0):(set-rise+1440)%1440;
  snprintf(text,sizeof text,"%dH %02dM OF LIGHT",len/60,len%60);
  label(120,166,text,1,1,p.tick);
}
}

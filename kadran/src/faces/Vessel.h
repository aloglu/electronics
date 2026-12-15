#pragma once
#include "../Paint.h"
namespace deck {

// The hour and the minutes stand in a glass. The water level also shows the minutes.
// The water always covers the minutes and never reaches the date, so it cannot cut small
// text in two. The hour changes colour at the waterline.
void drawVessel(const Moment& t){
  // Themes: 0=Lagoon, 1=Ember, 2=Ink, 3=Matcha
  // dry is the text above the water, and sunk is the text below it.
  struct Pal{int bg,top,deep,foam,dry,sunk;};
  static const Pal pals[4]={
    {rgb(6,14,20),rgb(44,204,204),rgb(20,140,178),rgb(190,255,250),rgb(60,210,208),rgb(0,20,34)},
    {rgb(16,6,4),rgb(255,160,48),rgb(226,70,30),rgb(255,230,150),rgb(255,156,60),rgb(40,4,0)},
    {rgb(238,232,220),rgb(50,80,170),rgb(14,24,84),rgb(140,170,240),rgb(34,56,140),rgb(240,236,224)},
    {rgb(16,18,10),rgb(160,208,90),rgb(84,146,56),rgb(220,250,180),rgb(160,208,96),rgb(12,30,8)},
  };
  const Pal& p=pals[t.theme&3];

  // Opt 0 = fills over the hour, Opt 1 = drains over the hour
  float part=(t.minute+t.s/60.f)/60;
  if(t.opt&1)part=1-part;
  // A wave can move the surface by 5 pixels
  constexpr int empty=157,full=41;
  float level=empty-part*(empty-full);
  float w1=t.phase(3142)*tau/3142,w2=t.phase(4833)*tau/4833;

  // Put a pair of numerals in the middle. The 1 is narrow, so it gets less room.
  struct Pair{const char* s;int y,w,h,t,gap,x[2],cell[2];};
  Pair pairs[2]={{t.hm,48,72,102,19,14,{0,0},{0,0}},{t.hm+3,166,30,40,7,9,{0,0},{0,0}}};
  for(auto& q:pairs){
    for(int i=0;i<2;i++)q.cell[i]=q.s[i]=='1'?q.t*2:q.w;
    q.x[0]=120-(q.cell[0]+q.gap+q.cell[1])/2;
    q.x[1]=q.x[0]+q.cell[0]+q.gap;
  }
  char date[14];
  t.dateLine(date);
  constexpr int dateY=28,step=8;
  int dateW=int(strlen(date))*step,dateX=120-(dateW-3)/2;
  auto half=[](int y){return int(sqrtf(hi(0,14400-(y-120)*(y-120))));};
  auto inkAt=[&](int x,int y){
    for(auto& q:pairs)if(y>=q.y && y<q.y+q.h){
      for(int i=0;i<2;i++)if(digitInk(q.s[i],x-q.x[i],y-q.y,q.cell[i],q.h,q.t))return true;
      return false;
    }
    int d=x-dateX;
    return y>=dateY && y<dateY+7 && d>=0 && d<dateW && d%step<5 && ink(date[d/step],d%step,y-dateY);
  };

  int water[128];
  for(int i=0;i<128;i++)water[i]=mix(p.top,p.deep,i*2);
  for(int x=0;x<240;x++){
    int s=int(ceilf(level+3*sinf(x*0.05f+w1)+2*sinf(x*0.11f-w2)));
    for(int y=topY;y<topY+bandHeight;y++){
      int d=y-s;
      bool on=inkAt(x,y);
      dot(x,y,d<0?(on?p.dry:p.bg):on?p.sunk:d<2?p.foam:water[lo(d,127)]);
    }
  }
  if(t.motion)for(int i=0;i<6;i++){
    int clock=t.dayMs()+i*370;
    float age=(clock%2200)/2200.f;
    int x=60+noise(i+clock/2200*13)%120+int(sinf(age*9+i)*3),y=232-age*(232-level);
    if(y>level+4 && !inkAt(x,y))ring(x,y,1+(i&1),p.foam);
  }
  // A mark on the glass at each quarter of an hour
  for(int q=15;q<60;q+=15){
    int y=empty-q*(empty-full)/60;
    box(124-half(y),y,8,2,y<level?p.dry:p.sunk);
  }
}
}

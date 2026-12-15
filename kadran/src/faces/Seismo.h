#pragma once
#include "../Paint.h"
namespace deck {

// Ground movement. It is made up, but the same second always gives the same trace.
// Each second is a small tick. Each new minute is a quake, and the hour has the largest one.
// minute counts from the start of the year, and sec is 0 to 60.
inline float tremor(int minute,float sec){
  float shift=noise(minute)%628/100.f,part=sec-int(sec);
  float v=sinf(sec*9.1f+shift)*0.9f+(noise(minute*600+int(sec*10))%100/100.f-0.5f)*2.2f;
  if(part<0.3f)v+=(0.3f-part)*(int(sec)%5?9:20);
  // First waves arrive a moment before the minute changes
  if(sec>56.5f)v+=sinf(sec*24)*(sec-56)*1.5f;
  if(sec<22){
    float size=minute%60==0?52:minute%15==0?44:25+noise(minute+9)%12;
    v+=sinf(sec*25+shift+sinf(sec*3)*2)*size*expf(-sec*0.24f)*(0.72f+0.28f*sinf(sec*5.2f+shift));
  }
  // A small aftershock at a different moment in each minute
  float since=sec-26-noise(minute+5)%22;
  if(since>0 && since<7)v+=sinf(since*23)*(7+noise(minute+2)%8)*expf(-since*0.7f);
  return fminf(37,fmaxf(-37,v));
}

// A chart recorder. Paper moves under a pen, and each minute shakes it.
void drawSeismo(const Moment& t){
  // Themes: 0=Station, 1=Smoked, 2=Night, 3=Blueprint
  struct Pal{int body,paper,grid,trace,mark,txt,sub,arm;};
  static const Pal pals[4]={
    {rgb(22,50,50),rgb(246,240,224),rgb(222,210,188),rgb(26,28,40),rgb(206,48,38),rgb(246,240,224),rgb(150,190,180),rgb(196,200,196)},
    {rgb(16,15,15),rgb(48,44,42),rgb(66,61,58),rgb(246,242,234),rgb(255,150,60),rgb(246,242,234),rgb(170,160,150),rgb(150,146,140)},
    {rgb(3,7,16),rgb(8,20,38),rgb(18,40,66),rgb(90,235,255),rgb(255,120,90),rgb(210,244,255),rgb(96,150,180),rgb(110,140,160)},
    {rgb(12,40,104),rgb(28,74,164),rgb(58,104,192),rgb(246,249,255),rgb(255,214,84),rgb(246,249,255),rgb(160,190,236),rgb(190,206,236)},
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.body);

  constexpr int top=82,bottom=174,mid=124,tip=190;
  box(0,top,240,bottom-top,p.paper);
  box(0,top-2,240,2,mix(p.body,0,90));box(0,bottom,240,2,mix(p.body,0,90));

  // Opt 0 = slow paper (4 pixels each second), Opt 1 = fast paper (6 pixels)
  int speed=(t.opt&1)?6:4;
  // Columns are fixed to the paper, so the trace moves but does not shimmer
  int minuteNow=(t.yday+1)*1440+t.hour*60+t.minute;
  int into=int(t.seconds()*speed),perMinute=60*speed;
  // Distance from a column to the start of the year, in pixels of paper
  auto paperAt=[&](int x){return int64_t(minuteNow)*perMinute+into+(x-tip);};

  for(int x=0;x<240;x++){
    int at=int(paperAt(x)%perMinute);
    if(at%(5*speed)==0)box(x,top+10,1,bottom-top-20,p.grid);
    // Holes that pull the paper along
    if(at%12<4){box(x,top+3,1,4,p.body);box(x,bottom-7,1,4,p.body);}
  }
  for(int y=mid-30;y<=mid+30;y+=15)box(0,y,240,1,p.grid);

  // Clock time under the start of each minute on the paper
  for(int back=0;back<2;back++){
    int x=tip-into-back*perMinute;
    if(x<-40)continue;
    int clock=(t.hour*60+t.minute-back+1440)%1440,h=clock/60;
    if(t.twelve)h=(h+11)%12+1;
    for(int y=top+10;y<bottom-10;y+=4)box(x,y,1,2,p.mark);
    char text[8];
    snprintf(text,sizeof text,"%02d:%02d",h%24,clock%60);
    int lx=x+18;
    if(lx+16<tip)label(lx,bottom-17,text,1,0,p.mark);
  }

  // The trace. Each column covers the full movement in its slice of time.
  auto value=[&](int x,float extra){
    int64_t at=paperAt(x);
    return tremor(int(at/perMinute),(at%perMinute+extra)/speed);
  };
  int penY=mid-int(value(tip,0));
  if(topY<bottom && topY+bandHeight>top){
    float last=value(0,0);
    for(int x=0;x<=tip;x++){
      float low=last,high=last;
      for(int i=1;i<=4;i++){
        last=value(x,x==tip?0:i*0.2499f);
        low=fminf(low,last);high=fmaxf(high,last);
      }
      int y0=mid-int(high),y1=mid-int(low);
      box(x,y0,1,y1-y0+2,p.trace);
    }
  }

  // Pen arm
  thickLine(tip,penY,222,top-8,1,p.arm);
  disc(222,top-8,5,p.arm);disc(222,top-8,2,p.body);
  disc(tip,penY,3,p.mark);

  label(120,36,t.hm,5,1,p.txt);
  char text[14];
  t.dateLine(text);label(120,185,text,2,0,p.sub);
}
}

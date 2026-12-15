#pragma once
#include "../Paint.h"
namespace deck {

// The digits are star figures. Their lines draw in again at each new minute.
void drawConstellation(const Moment& t){
  // Themes: 0=Deep Sky, 1=Aurora, 2=Rose, 3=Star Chart (ink on cream)
  struct Pal{int bg,star,lineC,node,core,txt,sub;};
  static const Pal pals[4]={
    {rgb(2,4,14),rgb(170,180,230),rgb(70,100,170),rgb(150,190,255),rgb(255,255,255),rgb(150,170,220),rgb(80,96,150)},
    {rgb(0,10,10),rgb(150,230,200),rgb(40,140,100),rgb(120,255,190),rgb(230,255,240),rgb(120,230,180),rgb(60,130,110)},
    {rgb(14,4,16),rgb(230,180,220),rgb(150,70,130),rgb(255,160,210),rgb(255,240,250),rgb(240,170,210),rgb(140,80,120)},
    {rgb(240,232,214),rgb(150,136,110),rgb(60,80,130),rgb(40,60,110),rgb(20,30,60),rgb(40,50,80),rgb(120,110,90)},
  };
  const Pal& p=pals[t.theme&3];
  bool chart=(t.theme&3)==3;
  box(0,topY,240,bandHeight,p.bg);
  if(chart){
    for(int r=30;r<120;r+=30)ring(120,120,r,mix(p.bg,p.star,60));
    for(int a=0;a<12;a++)line(120,120,120+118*sinf(a*tau/12),120-118*cosf(a*tau/12),mix(p.bg,p.star,40));
  }
  // Three twinkle speeds
  float slow[3]={t.phase(6283)/1000.f,t.phase(3142)/500.f,t.phase(2094)*3/1000.f};
  for(int i=0;i<170;i++){
    int y=noise(i+238)%240;
    if(!visible(y))continue;
    float tw=chart?1:0.5f+0.5f*sinf(slow[noise(i+7)%3]+i);
    dot(noise(i)%240,y,mix(p.bg,p.star,int((30+noise(i+9)%120)*tw)));
  }

  static const uint8_t ends[7][2]={{0,1},{1,3},{3,5},{4,5},{2,4},{0,2},{2,3}};
  static const uint8_t segs[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
  static const int xs[4]={24,70,134,180};
  // Opt 0 = lines draw in, Opt 1 = steady
  float grow=(t.opt&1) || !t.motion?1:fminf(1,t.seconds()/1.6f);
  float beat=t.phase(2732)*tau/2732;
  for(int k=0;k<4;k++){
    int n=clamp(t.hm[k+(k>1)]-'0',0,9),used=0,x[6],y[6];
    for(int i=0;i<6;i++){
      // Move each star a little, so the figure looks found and not drawn
      // The 1 uses only the right column, so move it to the middle.
      x[i]=xs[k]+(i&1)*34-(n==1?17:0)+int(noise(k*31+i*7+n)%7)-3;
      y[i]=74+(i>>1)*32+int(noise(k*17+i*5+n)%7)-3;
    }
    for(int s=0;s<7;s++)if((segs[n]>>s)&1){
      int a=ends[s][0],b=ends[s][1];
      used|=1<<a|1<<b;
      line(x[a],y[a],x[a]+int((x[b]-x[a])*grow),y[a]+int((y[b]-y[a])*grow),p.lineC);
    }
    for(int i=0;i<6;i++)if((used>>i)&1){
      if(chart)disc(x[i],y[i],2,p.node);
      else glow(x[i],y[i],7,p.node,110*(0.75f+0.25f*sinf(beat+i+k)));
      box(x[i]-1,y[i],3,1,p.node);box(x[i],y[i]-1,1,3,p.node);
      dot(x[i],y[i],p.core);
    }
  }
  for(int y=94;y<=122;y+=28){
    if(!chart)glow(120,y,5,p.node,120);
    disc(120,y,1,p.core);
  }
  char text[14];
  t.dateLine(text);label(120,168,text,1,2,p.txt);
  snprintf(text,sizeof text,"SEC %s",t.sec);label(120,184,text,1,2,p.sub);
}
}

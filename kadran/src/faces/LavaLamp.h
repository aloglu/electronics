#pragma once
#include "Smooth.h"
namespace deck {

// Wax warms at the bottom, rises, joins other blobs, cools at the top, then sinks.
void drawLavaLamp(const Moment& t){
  // Themes: 0=Sunset, 1=Acid, 2=Ocean, 3=Violet
  // Liquid top and bottom, wax from cool to hot, the numerals, and the dark edge
  struct Pal{int l0,l1,w0,w1,w2,ink,edge;};
  static const Pal pals[4]={
    {rgb(40,8,40),rgb(150,30,50),rgb(170,20,40),rgb(250,92,24),rgb(255,196,70),rgb(255,246,222),rgb(50,4,30)},
    {rgb(4,26,34),rgb(10,80,70),rgb(26,120,50),rgb(110,196,30),rgb(226,246,90),rgb(250,255,232),rgb(2,30,26)},
    {rgb(4,10,44),rgb(14,60,130),rgb(14,70,170),rgb(30,150,220),rgb(130,240,250),rgb(240,252,255),rgb(2,14,56)},
    {rgb(20,8,50),rgb(80,30,120),rgb(130,24,130),rgb(230,60,150),rgb(255,170,190),rgb(255,242,250),rgb(30,4,50)},
  };
  const Pal& p=pals[t.theme&3];
  // Option bits: 1 = boil, 2 = hide the date
  bool hideDate=t.opt&2;
  // Without motion the wax takes one step each minute
  float T=(t.motion?t.dayMs()/1000.f:(t.hour*60+t.minute)*7.f)*((t.opt&1)?2.6f:1.f);

  struct Blob{float x,y,r2,sx,sy;} blobs[7];
  static const float periods[7]={38,38,47,47,59,59,71},starts[7]={0.4f,3.5f,2,5.1f,0.9f,4,2.6f};
  static const float homes[7]={-50,46,-4,78,-82,24,-28},sizes[7]={30,27,34,22,21,25,19};
  for(int k=0;k<7;k++){
    float a=T/periods[k]*tau+starts[k],c=cosf(a),r=sizes[k]*(1.02f+0.1f*c);
    // Moving wax is tall and thin
    float thin=1-0.24f*fabsf(sinf(a));
    blobs[k]={120+homes[k]+11*sinf(T/9+k*1.7f),122+c*(1.35f-0.35f*c*c)*112,r*r,1/thin,thin};
  }

  // How much wax is near each point, on a 4-pixel grid around this band
  constexpr int cols=62,rows=bandHeight/4+3;
  static float wax[rows][cols];
  int gridY=topY-4;
  for(int i=0;i<cols;i++){
    int x=i*4;
    float pool=236+5*sinf(x*0.03f+T*0.35f),cap=3+4*sinf(x*0.035f-T*0.28f);
    for(int j=0;j<rows;j++){
      int y=gridY+j*4;
      float f=0;
      for(const Blob& b:blobs){
        float dx=(x-b.x)*b.sx,dy=(y-b.y)*b.sy,u=b.r2/(dx*dx+dy*dy+20);
        // Far blobs add almost nothing
        if(u>0.02f)f+=u*sqrtf(u);
      }
      float low=fmaxf(0,pool-y),high=fmaxf(0,y-cap);
      wax[j][i]=f+150/(low*low+110)+70/(high*high+110);
    }
  }
  auto at=[&](int x,int y){
    y-=gridY;
    int i=x>>2,j=y>>2;
    float u=(x&3)*0.25f,v=(y&3)*0.25f;
    const float *a=wax[j]+i,*b=wax[j+1]+i;
    return (a[0]*(1-u)+a[1]*u)*(1-v)+(b[0]*(1-u)+b[1]*u)*v;
  };

  for(int y=topY;y<topY+bandHeight;y++){
    float heat=y/239.f,dy=y-119.5f;
    int liquid=mix(p.l0,p.l1,int(heat*heat*255));
    int half=lo(120,int(sqrtf(fmaxf(0,14520-dy*dy)))+1);
    for(int x=120-half;x<120+half;x++){
      float f=at(x,y);
      int c=liquid;
      if(f<1.06f)c=mix(c,p.w1,clamp(int((f-0.35f)*110),0,80));
      if(f>0.94f){
        // The lamp is below, so the underside of the wax is bright and the top is darker
        float under=0,shine=0;
        if(f<1.9f){
          float gx=at(lo(239,x+2),y)-at(hi(0,x-2),y),gy=at(x,y+2)-at(x,y-2);
          float n=1/(sqrtf(gx*gx+gy*gy)+0.02f);
          under=-gy*n*fminf(1,1.9f-f);
          if(f>1.12f && f<1.5f)shine=(gy*0.75f+gx*0.6f)*n-0.8f;
        }
        int q=clamp(int((0.2f+heat*0.62f+under*0.42f)*510),0,510);
        int w=q<255?mix(p.w0,p.w1,q):mix(p.w1,p.w2,q-255);
        if(shine>0)w=mix(w,0xFFFF,int(shine*420*(1-fabsf(f-1.3f)*5)));
        c=mix(c,w,int((f-0.94f)*2100));
      }
      // The glass is darker near the rim
      float dx=x-119.5f,far=(dx*dx+dy*dy)/14400;
      if(far>0.72f)c=mix(c,p.edge,int((far-0.72f)*640));
      dot(x,y,c);
    }
  }
  // Light on the glass
  for(int a=200;a<252;a++)for(int r=109;r<112;r++)
    tint(int(120+r*cosf(a*tau/360)),int(120+r*sinf(a*tau/360)),0xFFFF,int(70*sinf((a-200)*tau/104)));

  // A soft dark edge under the text keeps it clear of the wax
  char hour[3]={t.hm[0],t.hm[1],0},date[14];
  int y=hideDate?93:84;
  t.dateLine(date);
  for(int pass=0;pass<2;pass++){
    const Type &big=pass?waxType:waxHalo,&small=pass?waxSmall:waxSmallHalo;
    int color=pass?p.ink:p.edge,up=pass?0:3;
    smooth(Line(big,hour,68,-1),y-up,color);
    smooth(Line(big,t.hm+3,172,-1),y-up,color);
    smooth(Line(big,":",120,-1),y-up,color);
    if(!hideDate)smooth(Line(small,date,120,1),154-up,color);
  }
}
}

#pragma once
#include "../Paint.h"
namespace deck {

// Simplified land silhouettes on a rotating globe.
inline bool land(int x,int y){
  static const int regions[][4]={
    {-110,48,42,19},{-99,33,22,18},{-77,13,11,8},{-60,-9,24,17},
    {-66,-30,12,23},{-42,68,16,14},{14,11,31,23},{25,-13,15,21},
    {53,48,61,24},{105,50,53,21},{106,24,23,17},{76,21,12,13},
    {134,-25,19,12},{12,54,18,12},{119,-5,18,4},{47,-19,3,7}};
  for(auto &r:regions){
    int u=(x-r[0])*100/r[2],v=(y-r[1])*100/r[3];
    if(u*u+v*v<10000)return true;
  }
  return y<-68;
}

void drawOrbital(const Moment& t){
  // Themes: 0=Earth, 1=Mars, 2=Europa Ice, 3=Wireframe
  int world=t.theme&3;
  int bg=(world==1)?0x1021:(world==3)?0x0021:0x0023;
  int halo=(world==1)?0x7141:(world==2)?0x2B95:(world==3)?0x0264:0x026D;
  int rim=(world==1)?0xFBC8:(world==2)?0xA7FF:(world==3)?0x07E8:0x775F;
  int sub=(world==1)?0xFDA9:(world==3)?0x8FF2:0x7DFF;

  box(0,topY,240,bandHeight,bg);
  stars(160,(world==3)?0x24A6:0x94D8);
  ring(120,120,105,mix(bg,rim,55));

  static int8_t lon[123][123],lat[123];
  static bool ready=false;
  if(!ready){
    for(int y=-61;y<=61;y++){
      lat[y+61]=round(asinf(-y/61.f)*360/tau);
      float r=sqrtf(3721-y*y);
      for(int x=-int(r);x<=int(r);x++)
        lon[y+61][x+61]=r?round(asinf(x/r)*360/tau):0;
    }
    ready=true;
  }
  disc(120,103,64,halo);disc(120,103,62,rim);
  int spinPeriod=(t.opt&1)?24000:120000;
  int spinDeg=t.phase(spinPeriod)*360/spinPeriod;

  for(int y=hi(-61,topY-103);y<=lo(61,topY-24);y++){
    int r=int(sqrtf(3721-y*y));
    for(int x=-r;x<=r;x++){
      int u=(lon[y+61][x+61]+540+spinDeg)%360-180;
      int v=lat[y+61], z=sqrtf(3721-x*x-y*y);
      int light=clamp(106+z*2-x*3-y*2,12,255);
      int c=bg;
      if(world==3){
        // Retro wireframe globe
        bool grid=(abs(u)%30<3)||(abs(v)%30<3);
        c=grid?mix(0x0162,0x07E8,light):0x0041;
      }else if(world==1){
        // Mars
        unsigned n=noise((u+180)/4+128*((v+90)/4));
        bool highland=land(u+int(n%9)-4,v+int(n/9%7)-3);
        c=highland?0xC284:0x89A2;
        if(abs(v)>74)c=0xF79E;
        c=mix(0x1821,c,light);
      }else if(world==2){
        // Europa glacial fissures
        unsigned n=noise((u+180)/3+128*((v+90)/3));
        bool crack=(abs((u*3+v*5)%47)<3)||(abs((u*5-v*3)%53)<2);
        c=crack?0x5A27:(n%4?0xB75F:0x7E9F);
        c=mix(0x0886,c,light);
      }else{
        // Earth
        unsigned n=noise((u+180)/3+128*((v+90)/3));
        bool earth=land(u+int(n%7)-3,v+int(n/7%5)-2);
        c=earth?0x55EF:0x141B;
        if(abs(v)>69 || (sinf(u*.09f+v*.45f)+cosf(v*.21f-u*.08f)>1.38 && n%5))c=0xCF7E;
        if(earth && light<70 && n%13==0)c=0xFD46;
        else c=mix(0x0865,c,light);
      }
      dot(120+x,103+y,c);
    }
  }
  box(54,158,132,34,bg);
  label(120,161,t.hm,4,0,0xE7FF);
  label(120,198,t.date,1,2,sub);

  float a=(t.opt&1)
    ? (t.phase(12000)*tau/12000.f)
    : ((t.s+(t.motion?t.ms/1000.f:0))*tau/60.f);
  int mx=120+105*sinf(a), my=120-105*cosf(a);
  disc(mx,my,9,0x8431);disc(mx-2,my-1,7,0xF7BA);
  disc(mx-4,my-2,2,0xB5B6);disc(mx+1,my+2,1,0xB5B6);
}
}

#pragma once
#include "../Paint.h"
namespace deck {
// Simplified land silhouettes on a rotating globe. The moon makes one orbit per minute.
bool land(int x,int y){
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
  stars(170,0x94d8);
  ring(120,120,105,0x1189);
  // Precompute the sphere projection once, then scroll longitude.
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
  disc(120,103,64,0x026d);disc(120,103,62,0x775f);
  for(int y=hi(-61,topY-103);y<=lo(61,topY-24);y++){
    int r=int(sqrtf(3721-y*y));
    for(int x=-r;x<=r;x++){
      int u=(lon[y+61][x+61]+540+t.phase(120000)*360/120000)%360-180;
      int v=lat[y+61],z=sqrtf(3721-x*x-y*y);
      int light=clamp(106+z*2-x*3-y*2,12,255);
      unsigned n=noise((u+180)/3+128*((v+90)/3));
      bool earth=land(u+int(n%7)-3,v+int(n/7%5)-2);
      int c=earth?0x55ef:0x141b;
      if(abs(v)>69 || (sinf(u*.09f+v*.45f)+cosf(v*.21f-u*.08f)>1.38 && n%5))c=0xcf7e;
      if(earth && light<70 && n%13==0)c=0xfd46;
      else c=mix(0x0865,c,light);
      dot(120+x,103+y,c);
    }
  }
  box(54,158,132,34,0x0023);
  label(120,161,t.hm,4,0,0xe7ff);
  label(120,198,t.date,1,2,0x7dff);
  float a=(t.s+(t.motion?t.ms/1000.f:0))*tau/60;
  int x=120+105*sinf(a),y=120-105*cosf(a);
  disc(x,y,9,0x8431);disc(x-2,y-1,7,0xf7ba);
  disc(x-4,y-2,2,0xb5b6);disc(x+1,y+2,1,0xb5b6);
}
}

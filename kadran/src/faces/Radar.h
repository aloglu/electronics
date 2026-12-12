#pragma once
#include "../Paint.h"
namespace deck {
void drawRadar(const Moment& t){
  int angle=t.phase(6000)*360/6000;
  for(int i=79;i>=0;i--){
    float a=(angle-i)*tau/360;
    line(120,120,120+110*sinf(a),120-110*cosf(a),mix(0x0081,0x04c6,(80-i)*3));
  }
  for(int r=22;r<=110;r+=22) ring(120,120,r,0x0226);
  for(int i=0;i<60;i++){
    float a=i*tau/60;
    int r=i%5?110:0;
    line(120+r*sinf(a),120-r*cosf(a),120+114*sinf(a),120-114*cosf(a),i%5?0x03ab:0x0266);
  }
  for(int i=0;i<10;i++){
    int bearing=(i*137+15)%360,r=59+noise(i)%44;
    float a=bearing*tau/360;
    int x=120+r*sinf(a),y=120-r*cosf(a),age=(angle-bearing+360)%360;
    disc(x,y,2,mix(0x078a,0x0162,lo(255,age)));
    if(age<70)ring(x,y,4+age/12,mix(0x9ff4,0x0244,age*3));
  }
  box(33,94,174,52,0x0041);
  box(34,94,172,1,0x03e9);box(34,145,172,1,0x03e9);
  label(120,103,t.hm,5,1,0xbff5);
  box(84,58,72,16,0x0041);label(120,62,t.date,1,1,0x87f0);
  disc(120,178,19,0x0041);ring(120,178,19,0x04c9);
  label(120,171,t.sec,2,1,0xbff5);
}
}

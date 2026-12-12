#pragma once
#include "../Paint.h"
namespace deck {
void drawRain(const Moment& t){
  for(int y=topY;y<topY+80;y++)box(0,y,240,1,mix(0x0806,0x31f0,hi(0,240-abs(128-y)*2)));
  for(int i=0;i<24;i++){
    int x=i*10,y=45+noise(i)%87;
    box(x,y,10,112,0x0866);
    for(int j=0;j<12;j++)if(noise(i*12+j)%3==0)box(x+2,y+4+j*8,3,3,0x2270);
  }
  for(int i=0;i<9;i++){
    int x=13+i*27,y=70+noise(i+4)%80,c=i%2?0xf9f3:0x273f;
    for(int r=10;r>0;r-=2)disc(x,y,r,mix(0x1069,c,220-r*18));
    for(int j=0;j<24;j++){
      int offset=noise(i*91+j+t.phase(4200)/200)%13;
      box(x-9+offset,164+j*3,3+(j%8),1,mix(0x0846,c,145-j*5));
    }
  }
  for(int i=0;i<81;i++){
    int y=(noise(i)%258+t.phase(7200)*(1+i%4)*258/7200)%258-10;
    int x=(noise(809+i)%262)-y/9;
    line(x,y,x-1,y+7,0x5395);
    if(i%4==0){disc(x-1,y+8,2,0x1110);dot(x-2,y+7,0x97bf);}
  }
  box(27,85,186,60,0x0004);
  box(27,85,186,1,0xeb57);box(27,144,186,1,0x3e9f);
  label(122,98,t.hm,5,2,0xc0ad);
  label(118,98,t.hm,5,2,0x0295);
  label(120,98,t.hm,5,2,0xefff);
  box(64,57,112,16,0x0004);label(120,61,t.date,1,3,0x96ff);
  box(95,154,50,25,0x0004);label(120,160,t.sec,2,3,0xff57);
}
}

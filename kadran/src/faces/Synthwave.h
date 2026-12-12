#pragma once
#include "../Paint.h"
namespace deck {
void drawSynthwave(const Moment& t){
  const int horizon=143;
  for(int y=topY;y<lo(horizon,topY+80);y++)
    box(0,y,240,1,mix(0x0804,0x9010,y*y/84));
  stars(78,0xb4be);
  for(int y=33;y<=139;y++){
    int w=sqrtf(53*53-(y-86)*(y-86));
    if(y<78 || (y-78)%9>(y-78)/15)
      box(120-w,y,1+2*w,1,mix(0xff6a,0xf817,(y-33)*2));
  }
  // Two ridges scroll at different rates and wrap every 256 pixels.
  for(int layer=0;layer<2;layer++){
    int shift=t.phase(layer?16000:32000)*256/(layer?16000:32000);
    for(int x=0;x<240;x++){
      int p=(x+shift)%256,k=p/16;
      int h=(noise(k+8*layer)%22)*(16-p%16)+(noise((k+1)%16+8*layer)%22)*(p%16);
      int y=126+layer*11-h/16-abs(x-120)/6;
      box(x,y,1,horizon-y,layer?0x1007:0x380d);
      dot(x,y,layer?0x997c:0xed3b);
    }
  }
  box(0,horizon,240,97,0x1005);
  for(int x=-700;x<=940;x+=82)line(120,horizon,x,241,0x4936);
  for(int i=0;i<9;i++){
    int a=i*100+t.phase(1250)*100/1250;
    box(0,horizon+a*a/7600,240,1,0x799f);
  }
  box(0,horizon,240,2,0x67ff);
  box(37,54,166,49,0x1005);
  label(122,63,t.hm,5,0,0xb80f);
  label(120,60,t.hm,5,0,0xffdb);
  box(51,113,138,22,0x1005);
  label(120,117,t.date,2,1,0xff3f);
  disc(120,180,22,0x1005);ring(120,180,22,0xf97d);
  label(120,170,t.sec,3,0,0x67ff);
}
}

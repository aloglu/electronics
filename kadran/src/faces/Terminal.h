#pragma once
#include "../Paint.h"
namespace deck {
void terminalFace(int band, const char* hm, const char* date, const char* sec, const char* period) {
  if (band==0) {
    label(120,26,"LOCAL",2,3,dim);
    box(47,48,146,1,dim);
    label(120,56,date,2,2,green);
  }
  if (band==1) {
    label(120,90,hm,7,0,green);
    for (int y=92; y<139; y+=3)
      for (int x=14; x<226; ++x)
        if (pixels[(y-topY)*240+x]==green) box(x,y,1,1,0x4D4B);
    box(24,151,192,2,dim);
  }
  if (band==2) {
    label(85,169,"SEC",2,1,dim);
    label(145,162,sec,4,0,green);
    label(120,203,period,1,2,dim);
  }
}
void drawTerminal(const Moment& t){
  terminalFace(topY/80,t.hm,t.date,t.sec,t.period);
}
}

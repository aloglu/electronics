#pragma once
#include "../Paint.h"
namespace deck {
const int segments[] = {63,6,91,79,102,109,125,7,127,111};
const int towers[] = {14,23,20,15,29,37,20,12,10,16,9,5,8,7,9,15,20,11,34,32,14,22,15,10};

void ticks() {
  for (int i=0; i<60; ++i) {
    double a = i*0.10471975512;
    int len = i%5==0 ? 8 : 4;
    for (int j=0; j<len; ++j) {
      int x = 119+round((114-j)*sin(a));
      int y = 119-round((114-j)*cos(a));
      box(x,y,2,2,i%5==0 ? aqua : 0x334E);
    }
  }
}

void skyline(int frame) {
  for (int y=24; y<76; ++y) {
    int w = round(sqrt(961-(y-55)*(y-55)));
    if (y<35 || (y-35)%5 > (y-35)/16)
      box(120-w,y,2*w+1,1,0xF800 + (47-(y-24)/2)*32 + 7);
  }
  for (int i=0; i<24; ++i) {
    int x = 36+i*7;
    int h = towers[i];
    int y = 78-h;
    box(x,y,8,h,0x1A08);
    box(x+1,y+1,6,h-1,night);
    if (i%4==1 || i==18) {
      box(x+4,y-8,1,8,0x4430);
      box(x+3,y-10,2,2,(frame/5+i)%3 ? 0xFA67 : 0x7800);
    }
    for (int j=1; j*4<h; ++j) {
      if ((i*3+j)%5<3 && (i*37+j*11+frame/6)%19!=0)
        box(x+2,76-h+j*4,i%2 ? 2 : 4,1,(i+j)%3 ? 0x44F3 : 0xECA9);
    }
  }
  for (int i=0; i<13; ++i) {
    int x = 48+(i*47)%144;
    int y = 23+(i*23+frame*(3+i%3))%49;
    if (abs(x-120)>30 && abs(x-120)<y+12)
      box(x,y,1,3+i%3,0x224A);
  }
  box(34,78,172,1,0x33CE);
}

void digit(int left, int value) {
  int mask = segments[value];
  for (int y=0; y<62; ++y) {
    int x = left+(61-y)/12;
    int dist = abs(y-31);
    if (y<7 || y>=55 || dist<=3) {
      int edge = y<7 ? abs(3-y) : (y>=55 ? abs(58-y) : dist);
      int bit = y<7 ? 1 : (y>=55 ? 8 : 64);
      box(x+3+edge,88+y,28-edge*2,1,(mask&bit) ? amber : 0x2103);
    }
    if (dist>=4 && dist<=25) {
      box(x,88+y,6,1,(mask & (y<31 ? 32 : 16)) ? amber : 0x2103);
      box(x+28,88+y,6,1,(mask & (y<31 ? 2 : 4)) ? amber : 0x2103);
    }
  }
}

void nightFace(int band, const char* hm, const char* date, const char* sec, int s, int frame) {
  ticks();
  if (band==0) skyline(frame);
  if (band==1) {
    digit(26,hm[0]-48);
    digit(69,hm[1]-48);
    digit(132,hm[3]-48);
    digit(175,hm[4]-48);
    box(118,102,7,7,0xFBC8);
    box(115,130,7,7,0xFBC8);
  }
  if (band==2) {
    box(32,161,176,1,0x33CE);
    label(120,169,date,2,2,aqua);
    label(120,191,sec,3,1,amber);
    for (int i=0; i<60; ++i) {
      double a = (i-29.5)*0.026;
      for (int j=0; j<5; ++j)
        box(119+round((98+j)*sin(a)),119+round((98+j)*cos(a)),2,2,i<s ? 0xFB86 : 0x2228);
    }
  }
}

void drawNightShift(const Moment& t){
  nightFace(topY/80,t.hm,t.date,t.sec,t.s,t.phase(120000)/200);
}
}

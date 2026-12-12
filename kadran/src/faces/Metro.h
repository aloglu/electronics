#pragma once
#include "../Paint.h"
namespace deck {
void drawMetro(const Moment& t){
  constexpr int gold=0xfe25, tile=0x18e3;
  box(0,0,240,54,0xfe25);
  label(120,25,"METRO",2,3,0x1081);
  box(24,60,192,1,gold);
  label(71,69,"DEPARTURE",1,1,gold);
  label(173,69,"SEC",1,2,gold);
  for(int row=0;row<3;row++){
    int y=84+row*34;
    for(int col=0;col<8;col++){
      int x=22+col*24+(col>4?5:0);
      if(col==5)continue;
      int ch=col<5?col:col-1;
      const char* text=row==0?t.hm:row==1?"LOCAL":"NIGHT";
      char c=col<5?text[ch]:row==0?t.sec[col-6]:row==1?"01"[col-6]:"02"[col-6];
      if(row && t.phase(8000)/100==col+row*2)c='-';
      box(x,y,21,29,tile);
      char glyph[]={c,0};
      label(x+10,y+4,glyph,3,0,row==0?gold:0x9d33);
      box(x,y+14,21,1,0x0000);
    }
  }
  box(37,185,166,1,gold);
  label(120,193,t.date,2,0,gold);
  int x=57+t.phase(4300)*130/4300;
  box(x,213,6,2,gold);
}
}

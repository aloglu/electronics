#pragma once
#include "../Paint.h"
#include "Type.h"
namespace deck {

// Smooth text from Type.h. These helpers work on one row at a time, so a face can
// draw straight to the screen or into a line of its own.
// cell gives every digit the same width, so the time does not move about.
struct Line {
  const Type& type;
  const char* s;
  int x,gap,cell;
  Line(const Type& t,const char* text,float cx,int g=0,int c=0):type(t),s(text),gap(g),cell(c){
    int w=cell?0:-gap;
    for(const char* p=s;*p;++p)w+=step(*p);
    x=int(floorf(cx-w/2.f+0.5f));
  }
  const Glyph* find(char ch)const{
    const char* at=strchr(type.set,ch);
    return at && ch?&type.info[at-type.set]:nullptr;
  }
  int step(char ch)const{
    if(ch==' ')return type.h*34/100;
    if(cell && ch!=':')return cell;
    const Glyph* g=find(ch);
    return g?g->step+gap:0;
  }
  // put(x, strength 1-255) for each covered pixel in row j of the picture
  template<class F> void row(int j,F put)const{
    if(j<0 || j>=type.h)return;
    int at=x;
    for(const char* p=s;*p;++p){
      if(const Glyph* g=find(*p)){
        int left=at+(cell && *p!=':'?(cell-g->w)>>1:g->left),n=j*g->w;
        const uint8_t* px=type.px+g->at;
        for(int i=0;i<g->w;i++,n++){
          int a=n&1?px[n>>1]&15:px[n>>1]>>4;
          if(a)put(left+i,a*17);
        }
      }
      at+=step(*p);
    }
  }
};
// y is the top of the capital letters
inline void smooth(const Line& line,int y,int color){
  for(int j=hi(0,topY-y+2);j<lo(line.type.h,topY+bandHeight-y+2);j++)
    line.row(j,[&](int x,int a){tint(x,y+j-2,color,a);});
}
}

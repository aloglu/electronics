#pragma once
#include "../Paint.h"
namespace deck {
// Render the two halves separately so only the changing numerals fold.
void flapHalf(int cx,int hinge,char ch,int width,int height,int part,int depth,int c){
  if(depth<=0)return;
  for(int y=0;y<depth;y++){
    int row=(height-1+(part?1:-1)*y*height/depth)*7/(2*height);
    for(int x=0;x<5;x++)if(ink(ch,x,row))
      box(cx-width/2+x*width/5,hinge+(part?y+2:-y-2),width/5,1,c);
  }
}
void flap(int x,int y,int w,int h,char from,char to,int elapsed){
  const int ivory=0xff99;
  box(x-w/2-4,y-h-5,w+8,h+4,0x4227);
  box(x-w/2-4,y+1,w+8,h+5,0x2985);
  bool turn=from!=to && elapsed<400;
  flapHalf(x,y,to,w,h,0,h,ivory);
  flapHalf(x,y,turn?from:to,w,h,1,h,ivory);
  if(turn){
    bool lower=elapsed>=200;
    int depth=abs(200-elapsed)*h/200;
    box(x-w/2-4,lower?y+1:y-depth-4,w+8,depth+4,lower?0x39e6:0x3185);
    flapHalf(x,y,lower?to:from,w,h,lower,depth,mix(0x5289,ivory,depth*255/h));
  }
  for(int side=-1;side<=1;side+=2)box(x+side*(w/2+2)-1,y-4,3,8,0x8410);
  box(x-w/2-4,y-1,w+8,3,0x0000);
}
void drawFlip(const Moment& t){
  label(120,31,t.date,2,1,0xfda5);
  int phase=t.motion?t.ms:400;
  for(int i=0;i<4;i++){
    int index=i+(i>=2);
    flap(41+47*i+16*(i>=2),106,35,34,t.previous[index],t.hm[index],t.s==0?phase:400);
  }
  disc(120,94,3,0xfda5);disc(120,117,3,0xfda5);
  int prev=(t.s+59)%60;
  flap(103,182,20,19,'0'+prev/10,t.sec[0],phase);
  flap(137,182,20,19,'0'+prev%10,t.sec[1],phase);
  label(120,216,"QUARTZ",1,2,0xfda5);
}
}

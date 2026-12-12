#pragma once
#include "../Paint.h"
namespace deck {
// Each pair of coordinates describes one bend in a glowing numeral.
void tube(int x,int y,int digit,int heat){
  // Coordinates use a 0..8 grid, with the first point at the left of the glass.
  static const char* paths[]={
    "200206286886826020","024048 2868","0220608284460888",
    "022060826424 6486682806","600686 6068","8000046486682806",
    "806002062868866404","00804428","200224648668280624 64826020",
    "84642402206082866828"};
  int r=23;
  disc(x,y-25,r,0x6246);disc(x,y+25,r,0x6246);
  box(x-r,y-25,2*r+1,51,0x6246);
  disc(x,y-25,21,0x18a3);disc(x,y+25,21,0x18a3);box(x-21,y-25,43,51,0x18a3);
  for(int j=-33;j<=33;j+=4)for(int i=-15;i<=15;i+=5)dot(x+i+(j&4?2:0),y+j,0x5285);
  for(int pass=3;pass>=0;--pass){
    int color=pass==3?0x5900:pass==2?0xa9a0:pass==1?0xfb40:mix(0xfd02,0xff51,heat);
    const char* p=paths[digit];
    int lastX=-1,lastY=0;
    while(*p){
      if(*p==' '){++p;lastX=-1;continue;}
      int X=x+(p[0]-'4')*3,Y=y+(p[1]-'4')*7;p+=2;
      if(lastX>=0)for(int dx=-pass;dx<=pass;dx++)for(int dy=-pass;dy<=pass;dy++)
        if(dx*dx+dy*dy<=pass*pass)line(lastX+dx,lastY+dy,X+dx,Y+dy,color);
      lastX=X;lastY=Y;
    }
  }
  box(x-17,y-25,2,19,0x948e);box(x-17,y-4,1,6,0x5289);
  box(x-12,y+43,25,5,0x7306);box(x-9,y+49,19,2,0x4204);
}
void drawNixie(const Moment& t){
  label(120,31,t.date,2,1,0xfc85);
  for(int i=0;i<4;i++)tube(36+51*i+(i>=2?15:0),111,t.hm[i+(i>=2)]-'0',180+noise(i+t.phase(4000)/250)%76);
  for(int y=100;y<=122;y+=22){
    disc(120,y,5,0x7140);disc(120,y,3,0xfb20);disc(120,y,1,0xff51);
  }
  label(120,181,t.sec,3,2,0xfda5);
  label(120,213,"TUBE / 04",1,2,0xb387);
}
}

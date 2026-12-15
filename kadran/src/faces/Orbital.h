#pragma once
#include "../Paint.h"
#include "../Sky.h"
#include "GlobeMaps.h"
namespace deck {

// Your side of the world, lit by where the sun is right now.
void drawOrbital(const Moment& t){
  // Themes: 0=Earth, 1=Mars, 2=Europa, 3=Wireframe
  int world=t.theme&3;
  static const int bgs[4]={rgb(0,4,24),rgb(16,4,4),rgb(0,6,18),rgb(0,6,4)};
  static const int txts[4]={rgb(120,190,255),rgb(255,170,110),rgb(160,230,255),rgb(80,230,120)};
  int bg=bgs[world],txt=txts[world];
  box(0,topY,240,bandHeight,bg);
  for(int i=0;i<150;i++)
    dot(noise(i)%240,noise(i+238)%240,mix(bg,rgb(150,160,200),60+noise(i+99)%160));
  ring(120,120,106,mix(bg,txt,50));

  constexpr int R=62,cx=120,cy=100,size=2*R+1;
  constexpr float rad=tau/360;
  float lat0=clamp(int(sky.viewLat()*100),-5000,5000)/100.f*rad;
  float lon0=sky.viewLon()*rad;

  // What is at each pixel of the globe. This is slow to work out, so it is kept
  // until the place or the world changes. Earth, Mars and Europa keep a map colour
  // (see GlobeMaps.h). Wireframe keeps 0 = sea, 1 = land, 2 = line.
  static uint8_t map[size][size];
  static float mapLat=99,mapLon=99;
  static int mapWorld=-1;
  if(mapLat!=lat0 || mapLon!=lon0 || mapWorld!=world){
    mapLat=lat0;mapLon=lon0;mapWorld=world;
    for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++){
      if(x*x+y*y>R*R)continue;
      float nx=x/float(R),ny=-y/float(R),nz=sqrtf(fmaxf(0,1-nx*nx-ny*ny));
      float v=asinf(fminf(1,fmaxf(-1,ny*cosf(lat0)+nz*sinf(lat0))))/rad;
      float u=fmodf((lon0+atan2f(nx,nz*cosf(lat0)-ny*sinf(lat0)))/rad+900,360)-180;
      uint8_t& cell=map[y+R][x+R];
      if(world==1 || world==2){
        // These colours go from dark to light, so the map can be smoothed between cells
        const uint8_t* m=world==1?marsMap:europaMap;
        float fx=(u+180)/1.5f-0.5f+240,fy=fmaxf(0,(90-v)/1.5f-0.5f);
        int ix=int(fx),iy=int(fy),down=lo(iy+1,119);
        float px=fx-ix,py=fy-iy;
        float top=m[iy*240+ix%240]*(1-px)+m[iy*240+(ix+1)%240]*px;
        float low=m[down*240+ix%240]*(1-px)+m[down*240+(ix+1)%240]*px;
        cell=uint8_t(top*(1-py)+low*py+0.5f);
        continue;
      }
      cell=earthMap[clamp(int(90-v),0,179)*360+clamp(int(u+180),0,359)];
      if(world==3){
        bool grid=fabsf(v)<78 && fabsf(remainderf(u,30))*cosf(v*rad)<0.8f;
        cell=grid || fabsf(remainderf(v,30))<0.8f?2:(cell&63)>=waterColors;
      }
    }
  }

  // Turn the sun direction to face the viewer. Then each pixel needs no trigonometry.
  float sl=sky.sunLat*rad,dl=sky.sunLon*rad-lon0;
  float east=cosf(sl)*sinf(dl),north=sinf(sl),front=cosf(sl)*cosf(dl);
  float sx=east,sy=north*cosf(lat0)-front*sinf(lat0),sz=north*sinf(lat0)+front*cosf(lat0);

  disc(cx,cy,R+3,mix(bg,txt,70));
  for(int y=hi(-R,topY-cy);y<=lo(R,topY+bandHeight-1-cy);y++){
    int w=int(sqrtf(R*R-y*y));
    for(int x=-w;x<=w;x++){
      float nz=sqrtf(float(R*R-x*x-y*y))/R;
      float sun=(x*sx-y*sy)/R+nz*sz;
      int cell=map[y+R][x+R],day,dark;
      if(world==3){
        static const int days[3]={rgb(0,30,12),rgb(14,120,54),rgb(60,255,120)};
        static const int darks[3]={rgb(0,8,4),rgb(4,40,16),rgb(10,70,30)};
        day=days[cell];dark=darks[cell];
      }else if(world==0){
        day=earthColors[cell&63];
        dark=mix(rgb(2,6,20),day,26);
        static const int lit[4]={0,90,170,255};
        dark=mix(dark,rgb(255,196,100),lit[cell>>6]);
      }else{
        day=(world==1?marsColors:europaColors)[cell];
        dark=mix(world==1?rgb(14,4,4):rgb(4,8,20),day,24);
      }
      int c=mix(dark,day,clamp(int((sun+0.08f)*1594),0,255));
      c=mix(rgb(0,0,10),c,int((0.55f+0.45f*nz)*255));
      if(world!=3 && sun>-0.08f && sun<0.06f)c=mix(c,rgb(255,120,60),70);
      dot(cx+x,cy+y,c);
    }
  }
  if(sky.located){
    int my=cy-int(roundf(R*sinf(sky.lat*rad-lat0)));
    ring(cx,my,t.s%2?3:4,0xFFFF);dot(cx,my,rgb(255,80,60));
  }

  char text[20];
  label(120,170,t.hm,4,0,rgb(235,245,255));
  t.dateLine(text);label(120,204,text,1,2,txt);
  if(sky.located){
    // Up arrow, sunrise, down arrow, sunset in the 5x7 font
    char rise[6],set[6];
    Sky::clock(rise,sky.rise,t.twelve);Sky::clock(set,sky.set,t.twelve);
    if(sky.polar)strcpy(text,sky.polar>0?"MIDNIGHT SUN":"POLAR NIGHT");
    else snprintf(text,sizeof text,"\x18%s  \x19%s",rise,set);
    label(120,217,text,1,1,mix(bg,txt,190));
  }

  // The moon has its real phase. Opt 0 = one orbit each minute, Opt 1 = parked
  bool parked=t.opt&1;
  float a=parked?0.78f:t.seconds()*tau/60;
  static const MoonInk ink={rgb(245,240,215),rgb(195,195,190),rgb(24,28,36),rgb(70,76,90)};
  moonDisc(120+104*sinf(a),120-104*cosf(a),parked?13:10,sky.moonLit,sky.waxing,sky.located && sky.lat<0,ink);
}
}

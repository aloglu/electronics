#pragma once
#include "Controls.h"
#include "faces/NightShift.h"
#include "faces/Terminal.h"
#include "faces/Nostromo.h"
#include "faces/Synthwave.h"
#include "faces/Flip.h"
#include "faces/Radar.h"
#include "faces/Metro.h"
#include "faces/Orbital.h"
#include "faces/Nixie.h"
#include "faces/Rain.h"
#include "Canvas.h"
namespace deck {
struct Face {
  const char* name;
  void (*draw)(const Moment&);
  int background, interval;
};
const Face faces[]={
  {"NIGHT SHIFT",drawNightShift,night,200},
  {"TERMINAL",drawTerminal,crt,0},
  {"NOSTROMO",drawNostromo,0x1061,125},
  {"SYNTHWAVE",drawSynthwave,0x0804,125},
  {"FLIP CLOCK",drawFlip,0x0841,120},
  {"RADAR",drawRadar,0x0041,125},
  {"METRO",drawMetro,0x0800,150},
  {"ORBITAL",drawOrbital,0x0023,180},
  {"NIXIE",drawNixie,0x0800,250},
  {"RAIN",drawRain,0x0004,140},
  {"CUSTOM",drawCustom,0x0841,80}
};
constexpr int faceCount=sizeof faces/sizeof faces[0];
constexpr int customFaceIndex=faceCount-1;
static_assert(faceCount<=16,"Saved face needs more than four bits");
void settings(const State& st,const char* status,const char* source,const char* hubStatus="OFF"){
  label(120,16,"SETUP",2,3,amber);
  const char* rotLabels[]={"0","90","180","270"};
  const char* rows[]={"CLOCK","MOTION","ROTATE","WI-FI","HUB","EXIT"};
  const char* values[]={st.twelve?"12 H":"24 H",st.motion?"ON":"OFF",rotLabels[st.rotation&3],status,hubStatus,"BACK"};
  for(int i=0;i<Rows;i++){
    int y=39+i*22;
    int fg=st.row==i?night:aqua;
    if(st.row==i)box(34,y-3,172,20,amber);
    label(80,y,rows[i],2,0,fg);label(164,y,values[i],2,0,fg);
  }
  label(120,176,source,1,1,aqua);
  label(120,193,"TAP TO MOVE",1,1,amber);
  label(120,206,"HOLD TO SELECT",1,1,amber);
}
void paintBand(const State& st,const Moment& t,int band,const char* status,const char* source,const char* hubStatus="OFF",uint32_t nowMs=0){
  topY=band*bandHeight;
  const Face& face=faces[st.face];
  box(0,topY,240,bandHeight,st.menu()?night:face.background);
  if(st.menu()){settings(st,status,source,hubStatus);return;}
  face.draw(t);
  drawOverlays(nowMs);
  if(t.twelve && band==2 && st.face!=1 && st.face!=customFaceIndex){
    box(109,225,22,10,0x0000);
    label(120,226,t.period,1,1,0xffff);
  }
}
}

#pragma once
#include "Controls.h"
#include "Canvas.h"
#include "Sky.h"
#include "faces/Terminal.h"
#include "faces/Flip.h"
#include "faces/Radar.h"
#include "faces/Metro.h"
#include "faces/Orbital.h"
#include "faces/Rain.h"
#include "faces/SwissRail.h"
#include "faces/WordClock.h"
#include "faces/LavaLamp.h"
#include "faces/Matrix.h"
#include "faces/Arcade.h"
#include "faces/DayArc.h"
#include "faces/Nixie.h"
#include "faces/Constellation.h"
#include "faces/Vessel.h"
#include "faces/Seismo.h"
#include "faces/TimeCircuits.h"
namespace deck {
struct Face {
  const char* name;
  void (*draw)(const Moment&);
  int background, interval;
  bool corner;  // show AM/PM at the bottom, for faces that do not show it themselves
  int themes=4;
  int busy=0;   // if not 0, motion is only in this many ms at the start of each second
  int opts=4;   // how many option values the Hub can set
};
const Face faces[]={
  {"TERMINAL",drawTerminal,crt,250,false},
  {"FLIP CLOCK",drawFlip,0x0841,33,false,12,700},
  {"RADAR",drawRadar,0x0041,120,false},
  {"METRO",drawMetro,0x0841,33,false,6},
  {"ORBITAL",drawOrbital,0x0023,160,false},
  {"RAIN",drawRain,0x0004,120,true},
  {"SWISS RAIL",drawSwissRail,0xF79E,100,false},
  {"WORD CLOCK",drawWordClock,0x0841,0,false},
  {"LAVA LAMP",drawLavaLamp,0x1002,50,false},
  {"MATRIX",drawMatrix,0x0020,50,false},
  {"ARCADE",drawArcade,0x0022,33,false,5,0,18},
  {"CUSTOM",drawCustom,0x0841,80,false},
  {"DAY ARC",drawDayArc,0x0042,0,false},
  {"NIXIE",drawNixie,0x0820,120,false},
  {"CONSTELLATION",drawConstellation,0x0021,160,false},
  {"VESSEL",drawVessel,0x0062,120,false},
  {"SEISMOGRAPH",drawSeismo,0x0862,120,false},
  {"TIME CIRCUITS",drawTimeCircuits,0x0841,70,false,1}
};
constexpr int faceCount=sizeof faces/sizeof faces[0];
// Saved settings use these positions. Add new faces at the end, and leave CUSTOM here.
constexpr int customFaceIndex=11;
static_assert(faceCount<=State::maxFaces,"Too many faces for State");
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
  if(t.twelve && band==2 && face.corner){
    box(109,225,22,10,0x0000);
    label(120,226,t.period,1,1,0xffff);
  }
}
}

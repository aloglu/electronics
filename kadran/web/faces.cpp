// The faces for the phone. The Hub page uses this to show the same pictures as the clock.
// Build it with tools/pack_faces.py.
#include "../src/Faces.h"
#include <cstdlib>
using namespace deck;
static uint16_t out[240*240],art[240*240];static char text[128];
#define X(n) extern "C" __attribute__((export_name(#n)))
X(outp) uint16_t* outp(){return out;}
X(artp) uint16_t* artp(){return art;}
X(brandp) uint16_t* brandp(){return canvas.brandSprite;}
X(brand) void brand(int on){canvas.hasBrandSprite=on;}
X(textp) char* textp(){return text;}
X(place) void place(float la,float lo,int on){if(on)sky.place(la,lo);else sky=Sky{};}
static State st;
X(settext) void settext(int which){
  if(which==0){strncpy(st.metroCode,text,3);st.metroCode[3]=0;}
  if(which==1){strncpy(st.dialText,text,10);st.dialText[10]=0;}
  if(which==2)Circuits::setDate(circuits.to,text);
  if(which==3)Circuits::setDate(circuits.from,text);
  if(which>=4&&which<7)circuits.setName(which-4,text);
  if(which==7)caption.set(text);
}
X(overlay) void overlay(int o,int has){canvas.overlay=o;canvas.frame=art;canvas.hasArt=has;}
X(ping) void ping(uint32_t now,uint32_t ms){canvas.setPing(text,now,ms);}
X(timer) void timer(uint32_t sec,uint32_t now){if(sec)canvas.startTimer(sec,now);else canvas.stopTimer();}
X(draw) void draw(int face,int theme,int opt,int twelve,int motion,int row,int hub,int rot,double when,int ms,uint32_t now){
  time_t w=(time_t)when;tm local;gmtime_r(&w,&local);sky.update(w);
  st.face=face;st.twelve=twelve;st.motion=motion;st.row=row;st.hub=st.light=hub;st.rotation=rot;
  if(row<0)dial.close();else dial.step(row,0,false,now);
  Moment t(local,ms,twelve,motion,theme,opt,st.metroCode,st.dialText);
  for(int b=0;b<3;b++){paintBand(st,t,b,"NETWORK TIME",now);memcpy(out+b*240*bandHeight,pixels,sizeof pixels);}
}

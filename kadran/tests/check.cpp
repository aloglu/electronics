#include "../src/Faces.h"
#include "../src/Clock.h"
#include <cassert>
#include <cstdlib>
using namespace deck;
int main(){
  setenv("TZ","UTC0",1);tzset();
  time_t x;
  assert(parseTime("20280229235959",x));
  ++x;
  tm z; localtime_r(&x,&z);
  assert(z.tm_mon==2 && z.tm_mday==1 && z.tm_hour==0);
  assert(!parseTime("20270229144519",x));
  assert(!parseTime("20251225241519",x));
  assert(!parseTime("2025122523151Z",x));
  assert(!parseTime("2025",x));
  Schedule retry;
  assert(retry.ready(0));
  retry.after(0xffffff00U,false);
  assert(!retry.ready(0) && !retry.ready(299743) && retry.ready(299744));
  retry.after(100,true);
  assert(!retry.ready(21600099) && retry.ready(21600100));
  State st;
  assert(faceCount==11);
  Button b;
  assert(b.poll(true,4)==None && b.poll(false,20)==None);
  assert(b.poll(true,40)==None && b.poll(true,72)==None);
  assert(b.poll(false,95)==None && b.poll(false,126)==None);
  assert(b.poll(false,414)==None && b.poll(false,415)==Tap);
  for(unsigned i=500;i<=820;i++){
    Gesture g=b.poll(i<570 || (i>=700 && i<770),i);
    assert(g==(i==800?DoubleTap:None));
  }
  for(unsigned i=0;i<1900;i++)assert(b.poll(i<1200,0xffffff00U+i)==(i==900?Hold:None));
  st.handle(DoubleTap,faceCount,false);assert(st.face==faceCount-1);
  st.handle(Tap,faceCount,false);assert(st.face==0);
  st.handle(Hold,faceCount,false);st.handle(Hold,faceCount,false);assert(st.twelve);
  st.handle(Tap,faceCount,false);st.handle(Hold,faceCount,false);assert(!st.motion);
  st.handle(Tap,faceCount,false);assert(st.row==Rotate);
  st.handle(Hold,faceCount,false);assert(st.rotation==1);
  st.handle(Hold,faceCount,false);assert(st.rotation==2);
  st.handle(Hold,faceCount,false);assert(st.rotation==3);
  st.handle(Hold,faceCount,false);assert(st.rotation==0);
  st.handle(Tap,faceCount,false);st.handle(Hold,faceCount,false);assert(!st.wifi);
  st.handle(Hold,faceCount,true);assert(st.wifi);
  st.handle(Tap,faceCount,true);assert(st.row==Portal);
  st.handle(Hold,faceCount,true);assert(st.hub && !st.menu());
  st.handle(Hold,faceCount,true);st.handle(DoubleTap,faceCount,true);assert(st.row==Exit);
  st.handle(Hold,faceCount,true);assert(!st.menu());
  canvas.setPing("coffee break",1000,5000);
  assert(canvas.pingActive(1000) && canvas.pingActive(5999) && !canvas.pingActive(6000));
  canvas.clearPing();
  assert(!canvas.pingActive(1000));
  canvas.startTimer(60,1000);
  assert(canvas.timerActive && canvas.timerRemainingMs(1000)==60000 && canvas.timerRemainingMs(61000)==0);
  canvas.stopTimer();
  assert(!canvas.timerActive);
  for(int j=0;j<3;j++){topY=j*bandHeight;drawHubScreen("AP MODE","WIFI: KADRAN-HUB","HTTP://192.168.4.1","NO PASSWORD");}
  for(int i=0;i<faceCount;i++){
    st.face=i;
    State next;next.restore(st.pack(),faceCount);
    assert(next.pack()==st.pack());
  }
  tm v={};v.tm_year=126;v.tm_mon=11;v.tm_mday=13;
  Moment midnight(v,20,true,true);
  assert(!strcmp(midnight.previous,"11:59") && !strcmp(midnight.hm,"12:00") && !strcmp(midnight.period,"AM"));
  v.tm_hour=12;assert(!strcmp(Moment(v,0,true,true).period,"PM"));
  assert(!strcmp(Moment(v,0,false,true).previous,"11:59"));
  st=State{};
  for(int i=0;i<=faceCount;i++){
    if(i==faceCount)st.row=2;else st.face=i;
    v.tm_hour=21;v.tm_min=48;v.tm_sec=37;
    Moment t(v,360,false,true);
    for(int j=0;j<3;j++){
      paintBand(st,t,j,"USB","USB TIME");
      fwrite(pixels,sizeof pixels,1,stdout);
    }
  }
  st=State{};
  for(int i=0;i<faceCount;i++){
    st.face=i;
    for(int j=0;j<60;j++){
      v.tm_sec=j;v.tm_min=j;v.tm_hour=j%24;
      Moment t(v,j*17%1000,j%2,j%3);
      for(int k=0;k<3;k++)paintBand(st,t,k,"OFF","USB");
    }
  }
}

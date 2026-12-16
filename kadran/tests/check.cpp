#include "../src/Faces.h"
#include <initializer_list>
#include <string>
#include <utility>
#include "../src/Clock.h"
#include "../src/Plan.h"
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
  retry.after(0,false);assert(!retry.ready(599999) && retry.ready(600000));
  for(int i=0;i<9;i++)retry.after(0,false);
  assert(!retry.ready(3599999) && retry.ready(3600000));
  retry.after(100,true);
  assert(!retry.ready(21600099) && retry.ready(21600100));
  retry.after(100,true,true);
  assert(!retry.ready(86400099) && retry.ready(86400100));
  {
    // Sky: checked against published sunrise tables and known moon dates
    auto at=[](int Y,int M,int D,int h,int m){tm v={};v.tm_year=Y-1900;v.tm_mon=M-1;v.tm_mday=D;v.tm_hour=h;v.tm_min=m;v.tm_isdst=-1;return mktime(&v);};
    auto near=[](int got,int h,int m){return abs(got-(h*60+m))<=3;};
    Sky s;
    assert(!s.place(91,0) && !s.place(0,181) && !s.located);
    assert(s.place(0,0));s.update(at(2026,3,20,12,0));
    assert(s.polar==0 && near(s.rise,6,4) && near(s.set,18,10));
    s.place(78.2f,15.6f);s.update(at(2026,12,14,12,0));assert(s.polar==-1 && s.rise<0);
    s.update(at(2026,6,14,12,0));assert(s.polar==1);
    s.update(at(2024,4,8,18,21));assert(s.moonLit<0.01f);
    s.update(at(2024,4,23,23,49));assert(s.moonLit>0.99f);
    s.update(at(2024,4,15,19,13));assert(s.waxing && fabsf(s.moonLit-0.5f)<0.08f);
    char buf[6];
    Sky::clock(buf,7*60+5,false);assert(!strcmp(buf,"07:05"));
    Sky::clock(buf,13*60+5,true);assert(!strcmp(buf,"01:05"));
    Sky::clock(buf,-1,false);assert(!strcmp(buf,"--:--"));
    setenv("TZ","PST8PDT,M3.2.0,M11.1.0",1);tzset();
    s.place(37.77f,-122.42f);s.update(at(2026,7,4,12,0));
    assert(near(s.rise,5,53) && near(s.set,20,35));
    setenv("TZ","UTC0",1);tzset();
    sky=Sky{};sky.place(41.01f,28.98f);sky.update(at(2026,12,14,21,0));
  }
  State st;
  assert(faceCount==23 && !strcmp(faces[customFaceIndex].name,"CUSTOM"));
  Button b;
  assert(b.poll(true,4)==None && b.poll(false,20)==None);
  assert(b.poll(true,40)==None && b.poll(true,72)==None);
  assert(b.poll(false,95)==None && b.poll(false,126)==None);
  assert(b.poll(false,414)==None && b.poll(false,415)==Tap);
  for(unsigned i=500;i<=820;i++){
    Gesture g=b.poll(i<570 || (i>=700 && i<770),i);
    assert(g==(i==800?DoubleTap:None));
  }
  for(unsigned i=0;i<1900;i++)assert(b.poll(i<1200,0xffffff00U+i)==(i==600?Hold:None));
  // In SETUP. Each pair is the start and the end of one press. The result is "<gesture><time> ".
  auto play=[](std::initializer_list<std::pair<int,int>> presses,bool again=false){
    Button q;q.menu=true;q.again=again;
    std::string out;
    for(int i=0;i<4000;i++){
      bool on=false;
      for(auto& p:presses)on|=i>=p.first && i<p.second;
      Gesture g=q.poll(on,1000+i);
      if(g!=None)out+="-TDH"[g]+std::to_string(i)+" ";
      if(g==DoubleTap)q.menu=false;  // SETUP closes
    }
    return out;
  };
  assert(play({{100,190}})=="T410 ");
  assert(play({{100,190},{300,390}})=="D420 ");
  assert(play({{100,190},{300,390},{500,590}})=="D420 ");       // the third tap does nothing
  assert(play({{100,190},{300,390},{800,890}})=="D420 T1210 "); // a later tap works again
  assert(play({{100,190},{500,590}})=="T410 T810 ");
  assert(play({{100,190},{300,1000}})=="T550 H900 ");
  assert(play({{100,1600}})=="H700 ");
  // ROTATE: one turn for each 950 ms, and no tap at the end. A slow release gives only one turn.
  assert(play({{100,2700}},true)=="H700 H1650 H2600 ");
  assert(play({{100,1500}},true)=="H700 ");
  Button slow;slow.menu=slow.again=true;
  for(unsigned i=0;i<1300;i++){
    slow.poll(true,5000+i);
    // The ring stays empty for 600 ms after the turn
    if(i>=600 && i<1200)assert(slow.pressed(5000+i)>0 && slow.pressed(5000+i)<Button::late);
  }
  st.handle(DoubleTap,faceCount);assert(st.face==faceCount-1);
  st.handle(Tap,faceCount);assert(st.face==0);
  st.handle(Hold,faceCount);assert(st.row==Portal);
  st.handle(Tap,faceCount);st.handle(Hold,faceCount);assert(st.row==Saver && !st.motion);
  st.handle(Tap,faceCount);
  for(int i=1;i<=4;i++){st.handle(Hold,faceCount);assert(st.row==Rotate && st.rotation==(i&3));}
  st.handle(Tap,faceCount);st.handle(Hold,faceCount);assert(st.row==Format && st.twelve);
  st.handle(Tap,faceCount);st.handle(Hold,faceCount);assert(st.row==Battery && st.rotation==0 && st.twelve);
  assert(batteryLevel(0)==-1 && batteryLevel(5000)==-1 && batteryLevel(2600)==0 && batteryLevel(3840)==50 && batteryLevel(4200)==100);
  for(int mv=2500,was=0;mv<=4500;mv++){int l=batteryLevel(mv);assert(l>=was && l<=was+10);was=l;}
  st.handle(Tap,faceCount);assert(st.row==Portal);
  st.handle(Hold,faceCount);assert(st.hub && !st.menu());
  st.handle(Hold,faceCount);st.handle(Hold,faceCount);assert(!st.hub && st.row==Portal);
  st.handle(Tap,faceCount);st.handle(DoubleTap,faceCount);assert(!st.menu() && st.face==0);
  {
    // Reminders and faces through the day. 2026-12-14 is a Monday.
    auto at=[](int d,int h,int m,int s=0){tm v={};v.tm_year=126;v.tm_mon=11;v.tm_mday=d;v.tm_hour=h;v.tm_min=m;v.tm_sec=s;v.tm_isdst=-1;return mktime(&v);};
    static Plan p;
    assert(p.setItems("630,62,1,Call\n630,127,1,Water, twice\n640,127,0,Off") && p.keep.count==3);
    assert(!strcmp(p.keep.item[1].text,"Water, twice") && p.keep.item[0].days==62 && !p.keep.item[2].on);
    for(const char* bad:{"1440,1,1,x","10,128,1,x","10,1,1,","10,1,x","-1,1,1,x","99999999999,1,1,x"})assert(!p.setItems(bad) && p.keep.count==3);
    assert(!p.step(at(14,10,30),false,0) && !p.due);             // the time is not known
    p.step(at(14,10,29,59),true,1000);assert(!p.due && !p.show(1000));
    p.step(at(14,10,30),true,2000);assert(p.due==3);
    assert(!strcmp(p.show(2000),"Call") && !p.show(16999) && !strcmp(p.show(17000),"Call"));
    p.dismiss(18000);assert(!strcmp(p.show(18000),"Water, twice"));
    p.dismiss(19000);assert(!p.due && !p.show(40000));
    p.step(at(14,10,29,58),true,20000);p.step(at(14,10,30,1),true,21000);assert(!p.due);  // network time moved it back
    p.step(at(14,10,40),true,30000);assert(!p.due);
    p.step(at(19,10,28),true,0xffffff00U);p.step(at(19,10,31),true,0xffffff00U);assert(p.due==2);  // Saturday, after a short pause
    p.step(at(19,10,32),true,0xffffff00U+Plan::showFor);assert(!p.due);
    assert(p.setSlots("1;420,0,2;1080,13,0;1380,7,1",faceCount));
    for(const char* bad:{"2","1;420,23,0","1;420,1,3","1;420,1","1,420","1;1440,1,0"})assert(!p.setSlots(bad,faceCount) && p.keep.slots==3);
    const Slot* s=p.step(at(19,10,32),true,0);assert(s && s->face==0 && s->saver==2);
    assert(!p.step(at(19,10,33),true,0) && p.setSlots("1;420,0,2;1080,13,0;1380,7,1",faceCount) && !p.step(at(19,10,34),true,0));
    assert(!p.step(at(19,17,59),true,0));
    s=p.step(at(19,18,0),true,0);assert(s && s->face==13);
    s=p.step(at(20,3,0),true,0);assert(s && s->face==7 && s->saver==1);  // after midnight
    assert(p.setSlots("1;420,5,0",faceCount));
    s=p.step(at(20,3,1),true,0);assert(s && s->face==5);
    assert(!p.step(at(20,6,59),true,0));s=p.step(at(20,7,0),true,0);assert(s && s->face==5);  // once each day
    assert(p.setSlots("0;420,5,0",faceCount) && !p.step(at(20,7,1),true,0));
    p.keep.count=200;p.check(faceCount);assert(!p.keep.count && !p.keep.slots);
    // A note to yourself
    static Plan n;
    n.setNote("Buy \"milk\"",60,1000);assert(!strcmp(n.note,"Buy milk") && n.noteLeft(1000)==60 && !n.noteDirty);
    assert(!strcmp(n.show(1000),"Buy milk") && !n.show(15999) && !strcmp(n.show(16000),"Buy milk"));
    n.step(0,false,60999);assert(n.note[0]);n.step(0,false,61000);assert(!n.note[0] && !n.noteLeft(90000) && !n.show(90000));
    n.setNote("Stay",0,0xffffff00U);assert(n.noteDirty && n.noteLeft(5)==-1);n.noteDirty=false;
    n.step(0,false,0x7fffffffU);assert(!strcmp(n.note,"Stay"));
    n.setNote("",0,5);assert(!n.note[0] && n.noteDirty && !n.noteStays && !n.show(5));
    n.noteDirty=false;n.setNote("0123456789012345678901234567890123456789XYZ",99999999,5);assert(strlen(n.note)==40 && n.noteLeft(5)==86400 && !n.noteDirty);
    assert(n.setItems("630,127,1,Call"));n.step(at(14,10,29,59),true,100);n.step(at(14,10,30),true,200);
    assert(!strcmp(n.show(200),"Call"));n.dismiss(300);assert(!strcmp(n.show(300),n.note));  // the reminder goes first
  }
  // An empty dial label stays empty, so the Hub can remove the text
  tm plain={};plain.tm_mday=1;
  assert(Moment(plain,0,false,true,0,0,"IST","").brand[0]==0);
  assert(!strcmp(Moment(plain,0,false,true,0,0,"IST","HELLO").brand,"HELLO"));
  // Dates and names for TIME CIRCUITS. Empty is allowed, and a bad date changes nothing.
  Circuits own;
  // The name on LICHTENSTEIN. Empty is allowed.
  Caption her;
  her.set("  mia \"x\\ ");assert(!strcmp(her.who,"MIA X"));
  her.set("A name that is much too long");assert(!strcmp(her.who,"A NAME THAT IS M"));
  her.set("   ");assert(!her.who[0]);
  assert(Circuits::setDate(own.to,"2000-02-29T23:59") && !strcmp(own.to,"2000-02-29T23:59"));
  assert(!Circuits::setDate(own.to,"1900-02-29T00:00") && !Circuits::setDate(own.to,"2015-10-21T24:00"));
  assert(!Circuits::setDate(own.to,"2015-10-21 04:29") && !Circuits::setDate(own.to,"2015-10-21T04:29:00"));
  assert(!strcmp(own.to,"2000-02-29T23:59"));
  assert(Circuits::setDate(own.to,"") && !own.to[0]);
  own.setName(0,"hill \"valley\"");assert(!strcmp(own.names[0],"HILL VALLEY"));
  own.setName(1,"");assert(!own.names[1][0]);
  own.setName(2,"A name that is much too long");assert(strlen(own.names[2])==18);
  canvas.setPing("coffee break",1000,5000);
  assert(canvas.pingActive(1000) && canvas.pingActive(5999) && !canvas.pingActive(6000));
  canvas.clearPing();
  assert(!canvas.pingActive(1000));
  canvas.startTimer(60,1000);
  assert(canvas.timerActive && canvas.timerRemainingMs(1000)==60000 && canvas.timerRemainingMs(61000)==0);
  canvas.stopTimer();
  assert(!canvas.timerActive);
  HubView view;
  strcpy(view.name,"A network name with 32 letters..");strcpy(view.ip,"255.255.255.255");
  for(auto mode:{HubView::Joining,HubView::Home,HubView::Direct})for(int phone=0;phone<2;phone++){
    view.mode=mode;view.phone=phone;
    for(int j=0;j<3;j++){topY=j*bandHeight;drawHubScreen(view,2500);}
  }
  // A QR reader read this picture correctly. The sum finds later changes.
  Qr code;code.make("http://kadran.local");
  uint32_t sum=0;
  for(uint32_t row:code.dark)sum=sum*31+row;
  assert(sum==378493273u);
  // The knob takes the short way round, then stops
  Dial knobTest;
  assert(!knobTest.step(3,0,true,1000) && knobTest.pos==3);
  assert(knobTest.step(0,0,true,1033) && knobTest.pos>3);
  for(int i=2;i<40;i++)knobTest.step(0,0,true,1000+i*33);
  assert(knobTest.pos==0 && !knobTest.step(0,0,true,3000));
  // A press makes the knob smaller at once. The ring comes later.
  assert(knobTest.step(0,40,true,3033) && knobTest.dip && !knobTest.step(0,240,true,3050) && knobTest.hold==0);
  assert(knobTest.step(0,600,true,3066) && knobTest.hold==1 && knobTest.step(0,0,true,3099) && !knobTest.dip);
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
      paintBand(st,t,j,"USB TIME");
      fwrite(pixels,sizeof pixels,1,stdout);
    }
  }
  st=State{};
  for(int i=0;i<faceCount;i++){
    st.face=i;
    for(int j=0;j<60;j++){
      v.tm_sec=j;v.tm_min=j;v.tm_hour=j%24;
      Moment t(v,j*17%1000,j%2,j%3);
      for(int k=0;k<3;k++)paintBand(st,t,k,"USB");
    }
  }
  // Each theme and option, with and without a location, through the day.
  // A face must draw the same picture again for the same moment.
  static uint16_t first[240*240];
  for(int place=0;place<2;place++){
    sky=Sky{};
    if(place)sky.place(-36.85f,174.76f);
    for(int i=0;i<faceCount;i++)for(int look=0;look<faces[i].themes*faces[i].opts;look++){
      st.face=i;
      for(int j=0;j<6;j++){
        v.tm_hour=j*4+3;v.tm_min=(look*7+j*13)%60;v.tm_sec=j?j*11:0;v.tm_yday=j?j*70:0;
        sky.update(1797206400+j*14400);
        Moment t(v,j*190,j%2,j%3,look/faces[i].opts,look%faces[i].opts,j%2?"IST":"",j%2?"KADRAN":"");
        for(int again=0;again<2;again++)for(int k=0;k<3;k++){
          paintBand(st,t,k,"USB");
          if(!again)memcpy(first+k*240*bandHeight,pixels,sizeof pixels);
          else assert(i==customFaceIndex || !memcmp(first+k*240*bandHeight,pixels,sizeof pixels));
        }
      }
    }
  }

  // The sketch sleeps for next(). A face with its own rest function must not change before that.
  static uint16_t now[240*240];
  auto paint=[&](const Moment& t,uint16_t* out){
    for(int k=0;k<3;k++){paintBand(st,t,k,"USB");memcpy(out+k*240*bandHeight,pixels,sizeof pixels);}
  };
  for(int i=0;i<faceCount;i++)for(int opt=0;opt<4;opt++)for(int motion=0;motion<2;motion++){
    st.face=i;
    auto at=[&](int ms){
      v.tm_hour=0;v.tm_min=ms/60000;v.tm_sec=ms/1000%60;
      return Moment(v,ms%1000,opt&1,motion,0,opt);
    };
    const int starts[3]={0,57000,60000};
    for(int start:starts){
      int ms=start;
      while(ms<start+3200){
        int rest=faces[i].next(at(ms));
        assert(rest>0 && rest<=60000);
        // A rest of 33 ms (or 100 ms on SWISS RAIL) is the time between two steps of a movement
        if(faces[i].rest && rest>33 && !(i==6 && motion && !(opt&1))){
          paint(at(ms),first);
          for(int later=ms+1;later<ms+rest;later+=hi(1,lo(rest/7,997))){paint(at(later),now);assert(!memcmp(first,now,sizeof first));}
          paint(at(ms+rest-1),now);assert(!memcmp(first,now,sizeof first));
        }else assert(rest<=1000);
        ms+=rest;
      }
    }
  }
}

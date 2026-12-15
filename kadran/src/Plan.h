#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace deck {
// Reminders, and faces that change through the day. The phone writes them in the Hub,
// and the clock keeps them and uses them alone.
struct Reminder {
  uint16_t at=0;      // minutes after midnight
  uint8_t days=127;   // one bit for each day, and bit 0 is Sunday
  uint8_t on=1;
  char text[41]={};
};
struct Slot {
  uint16_t at=0;
  uint8_t face=0;
  uint8_t saver=0;    // 0 = as it is, 1 = on, 2 = off
};
struct Plan {
  static constexpr int maxItems=12,maxSlots=8;
  static constexpr uint32_t showFor=10UL*60000;  // a reminder goes away after ten minutes
  // This part goes into the saved settings as it is
  struct Saved {
    uint8_t count=0,slots=0,scheduled=0,spare=0;
    Reminder item[maxItems];
    Slot slot[maxSlots];
  } keep;
  bool dirty=false;

  uint16_t due=0;            // one bit for each reminder that waits for a tap
  uint32_t dueSince=0,nextShow=0;
  int64_t lastMinute=-1;     // the last minute that was checked
  int64_t applied=-1;        // the start of the slot that set the face
  bool edited=false;         // the times for the faces are new

  // One note to yourself. It takes turns with the time, and it can stay until you clear it.
  char note[41]={};
  bool noteStays=false,noteDirty=false;
  uint32_t noteSince=0,noteFor=0;
  void setNote(const char* p,uint32_t seconds,uint32_t now){
    bool saved=note[0] && noteStays;
    int n=0;
    for(;*p && n<40;p++)if(*p>=32 && *p<=126 && *p!='"' && *p!='\\')note[n++]=*p;
    note[n]=0;
    noteStays=n && !seconds;noteSince=now;noteFor=(seconds<86400?seconds:86400)*1000;
    if(!due)nextShow=now;
    if(saved || noteStays)noteDirty=true;
  }
  // Seconds that are left, or -1 for a note that stays
  int noteLeft(uint32_t now)const{return !note[0]?0:noteStays?-1:int((noteFor-(now-noteSince))/1000);}

  static int number(const char*& p,int most){
    if(*p<'0' || *p>'9')return -1;
    long v=0;
    while(*p>='0' && *p<='9'){v=v*10+(*p++-'0');if(v>most)return -1;}
    return int(v);
  }
  static bool comma(const char*& p){if(*p!=',')return false;p++;return true;}

  // One line for each reminder: <minutes>,<days>,<on>,<text>. A bad line changes nothing.
  bool setItems(const char* p){
    Saved next=keep;
    next.count=0;
    for(auto& r:next.item)r=Reminder{};
    while(*p){
      if(next.count>=maxItems)return false;
      Reminder& r=next.item[next.count];
      int at=number(p,1439);if(at<0 || !comma(p))return false;
      int days=number(p,127);if(days<0 || !comma(p))return false;
      int on=number(p,1);if(on<0 || !comma(p))return false;
      r.at=uint16_t(at);r.days=uint8_t(days);r.on=uint8_t(on);
      int n=0;
      for(;*p && *p!='\n';p++)if(n<40 && *p>=32 && *p<=126 && *p!='"' && *p!='\\')r.text[n++]=*p;
      if(!n)return false;
      if(*p)p++;
      next.count++;
    }
    due=0;keep=next;dirty=true;
    return true;
  }
  // <on>, then ;<minutes>,<face>,<saver> for each time
  bool setSlots(const char* p,int faces){
    Saved next=keep;
    next.slots=0;
    for(auto& s:next.slot)s=Slot{};
    int on=number(p,1);if(on<0)return false;
    next.scheduled=uint8_t(on);
    while(*p){
      if(*p++!=';' || next.slots>=maxSlots)return false;
      Slot& s=next.slot[next.slots];
      int at=number(p,1439);if(at<0 || !comma(p))return false;
      int face=number(p,faces-1);if(face<0 || !comma(p))return false;
      int saver=number(p,2);if(saver<0)return false;
      s.at=uint16_t(at);s.face=uint8_t(face);s.saver=uint8_t(saver);
      next.slots++;
    }
    // Use a new plan at once, but let the same plan change nothing
    if(next.slots!=keep.slots || next.scheduled!=keep.scheduled || memcmp(next.slot,keep.slot,sizeof keep.slot)){applied=-1;edited=true;}
    keep=next;dirty=true;
    return true;
  }
  // Saved settings can come from another version or be damaged
  void check(int faces){
    if(keep.count>maxItems || keep.slots>maxSlots)keep=Saved{};
    for(auto& r:keep.item){r.text[40]=0;if(r.at>1439)r=Reminder{};}
    for(auto& s:keep.slot)if(s.at>1439 || s.face>=faces || s.saver>2)s=Slot{};
  }

  // Call this often. It returns the slot that starts now, or null.
  // Without a known time, nothing happens.
  const Slot* step(time_t t,bool known,uint32_t now){
    if(due && now-dueSince>=showFor)due=0;
    if(note[0] && !noteStays && now-noteSince>=noteFor)note[0]=0;
    if(!known){lastMinute=-1;return nullptr;}
    int64_t minute=t/60;
    if(minute==lastMinute && !edited)return nullptr;
    // Network time can move the clock back a little. Do not show a reminder twice.
    if(minute<lastMinute && lastMinute-minute<=5)return nullptr;
    int64_t from=lastMinute<0 || minute<lastMinute || minute-lastMinute>5?minute:lastMinute+1;
    lastMinute=minute;
    edited=false;
    tm v;localtime_r(&t,&v);
    for(int64_t m=from;m<=minute;m++){
      time_t then=time_t(m*60);
      localtime_r(&then,&v);
      for(int i=0;i<keep.count;i++){
        const Reminder& r=keep.item[i];
        if(r.on && r.at==v.tm_hour*60+v.tm_min && (r.days>>v.tm_wday&1)){
          if(!due)nextShow=now;
          due|=1<<i;dueSince=now;
        }
      }
    }
    if(!keep.scheduled || !keep.slots)return nullptr;
    int today=v.tm_hour*60+v.tm_min,best=0,least=1440;
    for(int i=0;i<keep.slots;i++){
      int ago=(today-keep.slot[i].at+1440)%1440;
      if(ago<least){least=ago;best=i;}
    }
    if(applied==minute-least)return nullptr;
    applied=minute-least;
    return &keep.slot[best];
  }

  // The text to show now, or null. The note shows for 10 s, then the clock for 5 s.
  const char* show(uint32_t now){
    if((!due && !note[0]) || int32_t(now-nextShow)<0)return nullptr;
    nextShow=now+15000;
    if(!due)return note;
    int i=0;
    while(!(due>>i&1))i++;
    return keep.item[i].text;
  }
  // A tap takes away one reminder. Another one shows at once.
  void dismiss(uint32_t now){due&=due-1;nextShow=now;dueSince=now;}
};
inline Plan plan;
}

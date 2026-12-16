#pragma once
#include "Controls.h"
#include "Clock.h"
#include "Sky.h"
#include "Circuits.h"
#include "Caption.h"
#include "Plan.h"
#include <Preferences.h>
#include <WiFi.h>
#include <esp_netif_sntp.h>
#include <esp_timer.h>

namespace deck {
struct Network {
  char name[33]={};
  char key[64]={};
};
struct Sync {
  Preferences store;
  Network net;
  Schedule schedule;
  bool running=false, listening=false, available=false;
  uint32_t began=0;
  const char *source="BUILD TIME";
  const char *status="USB";
  // Check of the clock against network time. driftMs is above 0 if the clock was slow.
  int64_t anchor=0,checked=0;
  int32_t driftMs=0;
  float driftHours=0;
  static int64_t offset(){
    timeval tv;gettimeofday(&tv,nullptr);
    return tv.tv_sec*1000000LL+tv.tv_usec-esp_timer_get_time();
  }
  bool configured()const{return net.name[0]!=0;}
  // After a start, the clock has only the time of the build until something sets it
  bool known()const{return strcmp(source,"BUILD TIME")!=0;}
  void begin(State& st,int count){
    // Keep the original settings key and USB replies for existing boards.
    available=store.begin("neondeck",false);
    String zone="UTC0";
    if(available){
      st.restore(store.getUChar("settings",32),count);
      uint8_t savedFace=store.getUChar("face",uint8_t(st.face));
      if(savedFace<count)st.face=savedFace;
      int8_t bf=store.getChar("boot",-1);
      st.bootFace=(bf>=0 && bf<count)?bf:-1;
      if(st.bootFace>=0)st.face=st.bootFace;
      st.rotation=store.getUChar("rot",0)&3;
      st.hiddenMask=store.getUInt("hide",0);
      st.light=store.getBool("light",false);
      if(store.getBytesLength("fth")==sizeof st.faceTheme)store.getBytes("fth",st.faceTheme,sizeof st.faceTheme);
      if(store.getBytesLength("fop")==sizeof st.faceOpt)store.getBytes("fop",st.faceOpt,sizeof st.faceOpt);
      String mc=store.getString("mcode","IST");
      strncpy(st.metroCode,mc.c_str(),3);st.metroCode[3]=0;  // may be empty
      String dt=store.getString("dtxt","KADRAN");
      strncpy(st.dialText,dt.c_str(),10);st.dialText[10]=0;  // may be empty
      Circuits::setDate(circuits.to,store.getString("tcto",circuits.to).c_str());
      Circuits::setDate(circuits.from,store.getString("tcfrom",circuits.from).c_str());
      const char* keys[3]={"tcn0","tcn1","tcn2"};
      for(int i=0;i<3;i++){String name=store.getString(keys[i],circuits.names[i]);circuits.setName(i,name.c_str());}
      caption.set(store.getString("who",caption.who).c_str());  // may be empty
      if(store.getBytesLength("plan")==sizeof plan.keep)store.getBytes("plan",&plan.keep,sizeof plan.keep);
      plan.check(count);
      plan.setNote(store.getString("note","").c_str(),0,0);plan.noteDirty=false;
      if(store.getBytesLength("net")==sizeof net)store.getBytes("net",&net,sizeof net);
      zone=store.getString("zone","UTC0");
      if(store.isKey("lat") && store.isKey("lon"))sky.place(store.getFloat("lat",0),store.getFloat("lon",0));
    }
    if(!configured())st.wifi=false;
    setenv("TZ",zone.c_str(),1);tzset();compileTime();
    status=configured()?(st.wifi?"WAIT":"OFF"):"USB";
  }
  void stop(){
    if(listening)esp_netif_sntp_deinit();
    if(running)WiFi.mode(WIFI_OFF);
    running=listening=false;
  }
  void reset(const State& st){
    stop();schedule=Schedule{};
    status=!configured()?"USB":st.wifi?"WAIT":"OFF";
  }
  void poll(const State& st,uint32_t now){
    if(!st.wifi || !configured())return;
    if(!running){
      if(!schedule.ready(now))return;
      WiFi.persistent(false);
      WiFi.mode(WIFI_STA);
      WiFi.setAutoReconnect(false);
      WiFi.begin(net.name,net.key);
      began=now;running=true;status="WAIT";
      return;
    }
    if(!listening && WiFi.status()==WL_CONNECTED){
      esp_sntp_config_t config=ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
      listening=esp_netif_sntp_init(&config)==ESP_OK;
    }
    bool done=listening && esp_netif_sntp_sync_wait(0)==ESP_OK;
    // If the network is not here, stop early. The radio uses a lot of power.
    bool missing=WiFi.status()==WL_NO_SSID_AVAIL && now-began>=10000;
    if(done){
      // Compare with the last network time, to see how far the clock moved
      int64_t next=offset();
      if(checked>0){driftMs=int32_t((next-anchor)/1000);driftHours=(esp_timer_get_time()-checked)/3.6e9f;}
      anchor=next;checked=esp_timer_get_time();
    }
    if(done || missing || now-began>=25000){
      stop();schedule.after(now,done,!st.motion);
      status=done?"OK":"RETRY";
      if(done)source="NETWORK TIME";
    }
  }
  bool save(const State& st){
    if(!available)return false;
    bool ok=store.putUChar("settings",st.pack())==1;
    ok=store.putUChar("face",uint8_t(st.face))==1 && ok;
    ok=store.putUChar("rot",st.rotation&3)==1 && ok;
    return ok;
  }
  void saveFacePrefs(const State& st){
    if(!available)return;
    store.putBytes("fth",st.faceTheme,sizeof st.faceTheme);
    store.putBytes("fop",st.faceOpt,sizeof st.faceOpt);
    store.putUInt("hide",st.hiddenMask);
    store.putBool("light",st.light);
    store.putChar("boot",st.bootFace);
    store.putString("mcode",st.metroCode);
    store.putString("dtxt",st.dialText);
    store.putString("tcto",circuits.to);
    store.putString("tcfrom",circuits.from);
    const char* keys[3]={"tcn0","tcn1","tcn2"};
    for(int i=0;i<3;i++)store.putString(keys[i],circuits.names[i]);
    store.putString("who",caption.who);
  }
  bool locate(const char* text){
    if(!available)return false;
    if(!text[0]){
      sky.forget();
      if(store.isKey("lat"))store.remove("lat");
      if(store.isKey("lon"))store.remove("lon");
      return true;
    }
    char* end;
    float la=strtof(text,&end);
    if(end==text || *end!=',')return false;
    const char* rest=end+1;
    float lo=strtof(rest,&end);
    if(end==rest || *end)return false;
    Sky next=sky;
    if(!next.place(la,lo))return false;
    if(store.putFloat("lat",la)!=sizeof(float) || store.putFloat("lon",lo)!=sizeof(float))return false;
    sky.place(la,lo);
    return true;
  }
  // Accept one newline-terminated USB request. Never echo the password.
  bool command(char* msg,State& st){
    if(msg[0]=='T' && setLocal(msg+1)){checked=0;source="USB TIME";return true;}
    if(!available)return false;
    if(msg[0]=='Z' && msg[1] && strlen(msg+1)<100){
      if(!store.putString("zone",msg+1))return false;
      setenv("TZ",msg+1,1);tzset();sky.dayKey=-1;return true;
    }
    // L<lat>,<lon> saves the location for sun times. A bare L removes it.
    if(msg[0]=='L')return locate(msg+1);
    if(!strcmp(msg,"FORGET")){
      st.wifi=false;stop();
      if(store.isKey("net") && !store.remove("net"))return false;
      net=Network{};reset(st);return save(st);
    }
    if(msg[0]=='W'){
      char* key=strchr(msg+1,'\t');
      if(!key)return false;
      *key++=0;
      if(!msg[1] || strlen(msg+1)>32 || strlen(key)<8 || strlen(key)>63)return false;
      Network next;
      strcpy(next.name,msg+1);strcpy(next.key,key);
      if(store.putBytes("net",&next,sizeof next)!=sizeof next)return false;
      net=next;st.wifi=true;reset(st);return save(st);
    }
    return false;
  }
  bool read(State& st){
    static char input[160];
    static size_t n=0;
    static bool bad=false;
    while(Serial.available()){
      int c=Serial.read();
      if(c=='\r')continue;
      if(c=='\n'){
        input[n]=0;
        if(!bad && !strcmp(input,"NEON?")){
          n=0;Serial.println("NEONDECK/1");return false;
        }
        bool ok=!bad && n && command(input,st);
        memset(input,0,sizeof input);n=0;bad=false;
        Serial.println(ok?"OK":"ERROR");
        return ok;
      }
      if(c<=0 || n>=sizeof input-1)bad=true;
      else input[n++]=char(c);
    }
    return false;
  }
};
}

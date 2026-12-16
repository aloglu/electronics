#pragma once
#include <stdint.h>
namespace deck {
enum Gesture {None, Tap, DoubleTap, Hold};
struct Button {
  // A hold counts after full ms. Its ring starts after late ms, because a tap must not show it.
  static constexpr uint32_t full=600,late=250;
  // After a change in a long press, nothing happens for this time plus late, so there is time to let go
  static constexpr uint32_t rest=350;
  bool raw=false, down=false, held=false, waiting=false;
  // The sketch sets these two before each poll
  bool menu=false;    // in SETUP, wait less for a second tap
  bool again=false;   // a long press gives one hold after another
  bool closing=false; // a double tap has just closed SETUP
  bool used=false;    // this press gave a hold, so its release is not a tap
  uint32_t changed=0, start=0, released=0, closed=0;
  bool idle()const{return !raw && !down && !waiting;}
  // Time of the press so far, or 0 if it has no more to do
  uint32_t pressed(uint32_t now)const{return !down || held?0:int32_t(now-start)>0?now-start:1;}
  Gesture poll(bool sample,uint32_t now){
    const uint32_t gap=menu?220:320;
    if(sample!=raw){raw=sample;changed=now;}
    // Count the second press from its first edge, before debounce.
    if(waiting && !down && now-released>=gap && (!raw || changed-released>=gap)){
      waiting=false;return Tap;
    }
    if(raw!=down && now-changed>=30){
      down=raw;
      if(down){
        start=changed;used=false;
        // Right after a double tap closes SETUP, one more tap must not change the face
        held=closing && start-closed<300;closing=false;
      }else if(!held && !used){
        if(waiting){
          waiting=false;
          if(menu){closing=true;closed=changed;}
          return DoubleTap;
        }
        released=changed;waiting=true;
      }
    }
    if(down && raw && !held){
      // In SETUP, a tap and then a hold are two steps: move, then change
      if(menu && waiting && int32_t(now-start)>=int32_t(late)){waiting=false;return Tap;}
      if(int32_t(now-start)>=int32_t(full)){
        waiting=false;used=true;
        if(again)start=now+rest;else held=true;
        return Hold;
      }
    }
    return None;
  }
};
// The items of SETUP. Other options are in the Hub on the phone.
enum Row {Portal, Saver, Rotate, Format, Battery, Rows};
struct State {
  static constexpr int maxFaces=24;
  int face=0;
  // SAVER is on when motion is false. The name stays for the saved settings and the Hub.
  bool twelve=false,motion=true,wifi=false,hub=false;
  bool light=false;   // show a small light on the face while the Hub is on
  uint8_t rotation=0; // 0=0°, 1=90°, 2=180°, 3=270°
  int8_t bootFace=-1; // -1 = last used, 0..count-1 = fixed boot face
  uint8_t faceTheme[maxFaces]={};
  uint8_t faceOpt[maxFaces]={};
  uint32_t hiddenMask=0;
  char metroCode[4]={'I','S','T',0};
  char dialText[11]={'K','A','D','R','A','N',0};
  int millivolts=0;   // the last reading of the battery. It is not saved.
  int row=-1;
  bool menu()const{return row>=0;}
  uint8_t pack()const{return (face&15)|(twelve?16:0)|(motion?32:0)|(wifi?64:0);}
  void restore(uint8_t v,int count){
    face=(v&15)<count?v&15:0;
    twelve=v&16;motion=v&32;wifi=v&64;
  }
  bool isHidden(int idx)const{return idx>=0 && idx<32 && ((hiddenMask>>idx)&1U);}
  void stepFace(int d,int count){
    for(int tries=0;tries<count;tries++){
      face=(face+count+d)%count;
      if(!isHidden(face))return;
    }
  }
  void handle(Gesture g,int count){
    if(g==None)return;
    if(!menu()){
      if(g==Hold)row=Portal;
      else stepFace(g==Tap?1:-1,count);
    }else if(g==Tap)row=(row+1)%Rows;
    else if(g==DoubleTap)row=-1;
    else if(row==Portal){hub=!hub;if(hub)row=-1;}
    else if(row==Format)twelve=!twelve;
    else if(row==Saver)motion=!motion;
    else if(row==Rotate)rotation=(rotation+1)&3;
  }
};
}

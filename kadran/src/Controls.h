#pragma once
#include <stdint.h>
namespace deck {
enum Gesture {None, Tap, DoubleTap, Hold};
struct Button {
  bool raw=false, down=false, held=false, waiting=false;
  uint32_t changed=0, start=0, released=0;
  Gesture poll(bool sample,uint32_t now){
    if(sample!=raw){raw=sample;changed=now;}
    // Count the second press from its first edge, before debounce.
    if(waiting && !down && now-released>=320 && (!raw || changed-released>=320)){
      waiting=false;return Tap;
    }
    if(raw!=down && now-changed>=30){
      down=raw;
      if(down){start=changed;held=false;}
      else if(!held){
        if(waiting){waiting=false;return DoubleTap;}
        released=changed;waiting=true;
      }
    }
    if(down && raw && !held && now-start>=900){
      held=true;waiting=false;return Hold;
    }
    return None;
  }
};
enum Row {Format, Motion, Rotate, Radio, Portal, Exit, Rows};
struct State {
  int face=0;
  bool twelve=false,motion=true,wifi=false,hub=false;
  uint8_t rotation=0; // 0=0°, 1=90°, 2=180°, 3=270°
  int row=-1;
  bool menu()const{return row>=0;}
  uint8_t pack()const{return face|(twelve?16:0)|(motion?32:0)|(wifi?64:0);}
  void restore(uint8_t v,int count){
    face=(v&15)<count?v&15:0;
    twelve=v&16;motion=v&32;wifi=v&64;
  }
  void handle(Gesture g,int count,bool configured){
    if(g==None)return;
    if(g!=Hold){
      int d=g==Tap?1:-1;
      if(menu())row=(row+Rows+d)%Rows;
      else face=(face+count+d)%count;
    }else if(!menu())row=Format;
    else if(row==Format)twelve=!twelve;
    else if(row==Motion)motion=!motion;
    else if(row==Rotate)rotation=(rotation+1)&3;
    else if(row==Radio){if(configured)wifi=!wifi;}
    else if(row==Portal){hub=!hub;row=-1;}
    else row=-1;
  }
};
}

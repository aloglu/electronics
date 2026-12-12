// kadran | XIAO ESP32S3 USB desk prototype. No batteries.
// Keep USB out when wiring. Display GND -> GND, SCL -> D8, SDA -> D10,
// DC -> D1, CS -> D3, RST -> D0, button from D4 to GND, VCC -> 3V3.
// Check for shorts before connecting USB last.
#include <Adafruit_GC9A01A.h>
#include "src/Faces.h"
#include "src/Sync.h"

Adafruit_GC9A01A lcd(D3,D1,D0);
deck::Button button;
deck::State state;
deck::Sync clockSync;
uint8_t saved;
uint32_t changedAt, lastFrame;
time_t lastSecond=-1;
bool redraw=true;
deck::Gesture pending=deck::None;

void sampleButton(){
  deck::Gesture event=button.poll(digitalRead(D4)==LOW,millis());
  if(event!=deck::None)pending=event;
}

void setup(){
  pinMode(D4,INPUT_PULLUP);
  Serial.begin(115200);
  clockSync.begin(state,deck::faceCount);
  saved=state.pack();
  delay(500);
  lcd.begin(4000000);
}

void loop(){
  sampleButton();
  if(pending!=deck::None){
    bool wasOn=state.wifi;
    state.handle(pending,deck::faceCount,clockSync.configured());
    pending=deck::None;
    if(wasOn!=state.wifi)clockSync.reset(state);
    changedAt=millis();redraw=true;
  }
  if(clockSync.read(state)){redraw=true;changedAt=millis();}
  uint32_t now=millis();
  if(state.menu() && now-changedAt>20000 && !button.down){state.row=-1;redraw=true;}
  if(saved!=state.pack() && now-changedAt>=2000){
    if(clockSync.save(state))saved=state.pack();
    changedAt=now;
  }
  const char* oldStatus=clockSync.status;
  clockSync.poll(state,now);
  if(state.menu() && oldStatus!=clockSync.status)redraw=true;

  timeval tv; gettimeofday(&tv,nullptr);
  bool second=tv.tv_sec!=lastSecond;
  bool full=redraw || tv.tv_sec/60!=lastSecond/60;
  int interval=state.motion?deck::faces[state.face].interval:0;
  if(state.menu()?redraw:(full || second || (interval && now-lastFrame>=uint32_t(interval)))){
    lastFrame=now;
    tm local;localtime_r(&tv.tv_sec,&local);
    deck::Moment t(local,tv.tv_usec/1000,state.twelve,state.motion);
    for(int band=0;band<3;band++){
      if(!full && !state.menu()){
        if(state.face==0 && (band==1 || (band==2 && !second)))continue;
        if(state.face==1 && band!=2)continue;
      }
      deck::paintBand(state,t,band,clockSync.status,clockSync.source);
      for(int y=0;y<deck::bandHeight;y+=16){
        lcd.drawRGBBitmap(0,deck::topY+y,deck::pixels+240*y,240,16);
        sampleButton();
      }
    }
    lastSecond=tv.tv_sec;
    redraw=false;
  }
  delay(2);
}

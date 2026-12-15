// kadran | XIAO ESP32S3 USB desk prototype. No batteries.
// Keep USB out when wiring. Display GND -> GND, SCL -> D8, SDA -> D10,
// DC -> D1, CS -> D3, RST -> D0, button from D4 to GND, VCC -> 3V3.
// Check for shorts before connecting USB last.
#include <Adafruit_GC9A01A.h>
#include "src/Faces.h"
#include "src/Sync.h"
#include "src/Hub.h"

Adafruit_GC9A01A lcd(D3,D1,D0);
deck::Button button;
deck::State state;
deck::Sync clockSync;
deck::Hub hub;
uint8_t saved, savedFace, savedRot, savedOverlay, appliedRot;
uint32_t changedAt, lastFrame;
time_t lastSecond=-1;
bool redraw=true;
deck::Gesture pending=deck::None;

void sampleButton(){
  deck::Gesture event=button.poll(digitalRead(D4)==LOW,millis());
  if(event!=deck::None)pending=event;
}

// The screen cable is slow. A full picture takes about 58 ms, so send only what changed.
// The screen is split into tiles of 16 x 16 pixels, and each tile keeps a checksum.
uint32_t tiles[15][15];
bool sendAll=true;

void sendStrip(int y){
  const uint16_t* px=deck::pixels+(y-deck::topY)*240;
  uint16_t changed=0;
  for(int i=0;i<15;i++){
    uint32_t sum=2166136261u;
    for(int j=0;j<16;j++){
      const uint16_t* row=px+j*240+i*16;
      for(int k=0;k<16;k+=2){
        sum=(sum^(row[k]|uint32_t(row[k+1])<<16))*16777619u;
        sum^=sum>>15;
      }
    }
    if(sendAll || sum!=tiles[y/16][i]){tiles[y/16][i]=sum;changed|=1<<i;}
  }
  // Send each group of neighbouring tiles as one block
  for(int i=0;i<15;i++)if(changed>>i&1){
    int end=i;
    while(end<15 && (changed>>end&1))end++;
    int w=(end-i)*16;
    lcd.startWrite();
    lcd.setAddrWindow(i*16,y,w,16);
    for(int j=0;j<16;j++)lcd.writePixels(const_cast<uint16_t*>(px)+j*240+i*16,w);
    lcd.endWrite();
    i=end;
  }
}

void setup(){
  pinMode(D4,INPUT_PULLUP);
  Serial.begin(115200);
  clockSync.begin(state,deck::faceCount);
  hub.bind(state,clockSync);
  hub.begin(clockSync);
  saved=state.pack();
  savedFace=uint8_t(state.face);
  savedRot=state.rotation;
  savedOverlay=deck::canvas.overlay;
  appliedRot=state.rotation;
  delay(500);
  lcd.begin(16000000);
  lcd.setRotation(appliedRot);
}

void loop(){
  sampleButton();
  uint32_t now=millis();
  if(pending!=deck::None){
    deck::Gesture g=pending;
    pending=deck::None;
    // Dismiss active ping banner or finished timer with a tap
    if(!state.menu() && !hub.showInfo && g==deck::Tap &&
       (deck::canvas.pingActive(now) || (deck::canvas.timerActive && deck::canvas.timerRemainingMs(now)==0))){
      if(deck::canvas.pingActive(now))deck::canvas.clearPing();
      else deck::canvas.stopTimer();
      redraw=true;
    }else if(hub.showInfo){
      hub.showInfo=false;
      if(g==deck::Hold){state.row=deck::Format;changedAt=now;}
      redraw=true;
    }else{
      bool wasOn=state.wifi;
      bool wasHub=state.hub;
      state.handle(g,deck::faceCount,clockSync.configured());
      if(wasHub!=state.hub){
        if(state.hub)hub.start(clockSync,now);
        else hub.stop(state);
      }else if(wasOn!=state.wifi && !hub.active){
        clockSync.reset(state);
      }
      changedAt=now;redraw=true;
    }
  }

  if(clockSync.read(state)){redraw=true;changedAt=now;}
  if(state.menu() && now-changedAt>20000 && !button.down){state.row=-1;redraw=true;}
  hub.poll(state,now);
  if(hub.dirty){redraw=true;hub.dirty=false;changedAt=now;}
  // pack() holds only four bits of the face number, so compare the face too
  if((saved!=state.pack() || savedFace!=state.face || savedRot!=state.rotation || savedOverlay!=deck::canvas.overlay || hub.facePrefsDirty) && now-changedAt>=2000){
    if(clockSync.save(state)){
      saved=state.pack();savedFace=uint8_t(state.face);savedRot=state.rotation;
      if(clockSync.available && savedOverlay!=deck::canvas.overlay){
        clockSync.store.putUChar("overlay",deck::canvas.overlay);
        savedOverlay=deck::canvas.overlay;
      }
      if(hub.facePrefsDirty){
        clockSync.saveFacePrefs(state);
        hub.facePrefsDirty=false;
      }
    }
    changedAt=now;
  }
  if(appliedRot!=state.rotation){
    appliedRot=state.rotation;
    lcd.setRotation(appliedRot);
    redraw=true;sendAll=true;
  }

  if(!hub.active){
    const char* oldStatus=clockSync.status;
    clockSync.poll(state,now);
    if(state.menu() && oldStatus!=clockSync.status)redraw=true;
  }

  // Fast path: live touch-drawing patch push without redrawing the whole screen
  if(hub.patchPending && !redraw && !state.menu() && !hub.showInfo &&
     state.face==deck::customFaceIndex && deck::canvas.frame &&
     deck::canvas.overlay==0 && !deck::canvas.timerActive && !deck::canvas.pingActive(now)){
    uint16_t px=hub.patchX, py=hub.patchY, pw=hub.patchW, ph=hub.patchH;
    hub.patchPending=false;
    sendAll=true;  // the checksums do not know about this drawing
    for(uint16_t y=py;y<py+ph;++y){
      lcd.drawRGBBitmap(px,y,deck::canvas.frame+size_t(y)*240+px,pw,1);
      if((y&7)==0)sampleButton();
    }
    return;
  }
  if(hub.patchPending){hub.patchPending=false;redraw=true;}

  // Advance animated clip frame when Custom face is active
  bool clipTick=false;
  if(!state.menu() && !hub.showInfo && state.face==deck::customFaceIndex){
    clipTick=hub.stepClip(now,state.motion);
  }

  timeval tv; gettimeofday(&tv,nullptr);
  bool second=tv.tv_sec!=lastSecond;
  bool full=redraw || clipTick || tv.tv_sec/60!=lastSecond/60;
  int interval=state.motion?deck::faces[state.face].interval:0;
  // Some faces rest for part of each second. The extra time lets the last move finish.
  int busy=deck::faces[state.face].busy;
  if(busy && tv.tv_usec/1000>busy+100)interval=0;
  bool timerTick=deck::canvas.timerActive && (now-lastFrame>=250);
  if((state.menu() || hub.showInfo)?redraw:(full || second || timerTick || (interval && now-lastFrame>=uint32_t(interval)))){
    lastFrame=now;
    // Send the whole picture once a minute, in case the cable had a fault
    if(tv.tv_sec/60!=lastSecond/60)sendAll=true;
    tm local;localtime_r(&tv.tv_sec,&local);
    deck::sky.update(tv.tv_sec);
    deck::Moment t(local,tv.tv_usec/1000,state.twelve,state.motion,
                   state.faceTheme[state.face],state.faceOpt[state.face],state.metroCode,state.dialText);
    for(int band=0;band<3;band++){
      if(!full && !state.menu() && !hub.showInfo && !deck::canvas.timerActive && !deck::canvas.pingActive(now)){
        if(state.face==0 && band!=2)continue;
        if(state.face==deck::customFaceIndex && !deck::canvas.hasClip && deck::canvas.overlay==0)continue;
      }
      if(hub.showInfo){
        deck::topY=band*deck::bandHeight;
        deck::drawHubScreen(hub.badge,hub.line1,hub.line2,hub.line3);
      }else{
        deck::paintBand(state,t,band,clockSync.status,clockSync.source,hub.statusLabel(),now);
      }
      for(int y=0;y<deck::bandHeight;y+=16){
        sendStrip(deck::topY+y);
        sampleButton();
        if(hub.active && (y&16))hub.poll(state,millis());
      }
    }
    lastSecond=tv.tv_sec;
    redraw=false;
    if(full)sendAll=false;  // a part of the screen can stay undrawn in other frames
  }
  delay(2);
}

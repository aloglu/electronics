// kadran | XIAO ESP32S3 desk clock
// Keep USB out when wiring. Display GND -> GND, SCL -> D8, SDA -> D10,
// DC -> D1, CS -> D3, RST -> D0, button from D4 to GND, VCC -> 3V3.
// Battery reading: BAT+ -> 220K -> D5 -> 220K -> GND. Never connect BAT+ directly to D5.
// Check for shorts before connecting USB last.
#include <Adafruit_GC9A01A.h>
#include "src/Faces.h"
#include "src/Sync.h"
#include "src/Nap.h"
#include "src/Hub.h"

Adafruit_GC9A01A lcd(D3,D1,D0);
deck::Button button;
deck::State state;
deck::Sync clockSync;
deck::Hub hub;
uint8_t saved, savedFace, savedRot, savedOverlay, appliedRot;
uint32_t changedAt, lastFrame;
int64_t lastLook, nextLook;   // clock time in microseconds
time_t lastSecond=-1;
bool redraw=true;
deck::Gesture pending=deck::None;

void sampleButton(){
  button.menu=state.menu();
  button.again=state.row==deck::Rotate;
  deck::Gesture event=button.poll(digitalRead(D4)==LOW,millis());
  if(event!=deck::None)pending=event;
}

// The screen cable is slow. A full picture takes about 58 ms, so send only what changed.
// The screen is split into tiles of 8 x 8 pixels, and each tile keeps a checksum.
constexpr int tile=8, across=240/tile;
uint32_t tiles[across][across];
bool sendAll=true;

void sendStrip(int y){
  const uint16_t* px=deck::pixels+(y-deck::topY)*240;
  uint32_t changed=0;
  for(int i=0;i<across;i++){
    uint32_t sum=2166136261u;
    for(int j=0;j<tile;j++){
      const uint16_t* row=px+j*240+i*tile;
      for(int k=0;k<tile;k+=2){
        sum=(sum^(row[k]|uint32_t(row[k+1])<<16))*16777619u;
        sum^=sum>>15;
      }
    }
    if(sendAll || sum!=tiles[y/tile][i]){tiles[y/tile][i]=sum;changed|=1UL<<i;}
  }
  // Send each group of neighbouring tiles as one block
  for(int i=0;i<across;i++)if(changed>>i&1){
    int end=i;
    while(end<across && (changed>>end&1))end++;
    int w=(end-i)*tile;
    // Put the rows next to each other, because one long transfer is faster than eight short ones
    uint16_t* block=deck::scratch.w;
    static_assert(sizeof deck::scratch.w==240*tile*2,"One row of tiles must fit");
    for(int j=0;j<tile;j++)memcpy(block+j*w,px+j*240+i*tile,w*2);
    lcd.startWrite();
    lcd.setAddrWindow(i*tile,y,w,tile);
    lcd.writePixels(block,w*tile);
    lcd.endWrite();
    i=end;
  }
}

// Two equal resistors give half of the battery voltage on D5
int readBattery(){
  analogReadMilliVolts(D5);  // the first result can be wrong
  int sum=0;
  for(int i=0;i<16;i++){delayMicroseconds(200);sum+=analogReadMilliVolts(D5);}
  return sum/8;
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
  const int screenPins[]={D0,D1,D3,D8,D10};
  deck::nap.begin(D4,screenPins,5);
}

void loop(){
  sampleButton();
  uint32_t now=millis();
  if(pending!=deck::None){
    deck::Gesture g=pending;
    pending=deck::None;
    deck::nap.pressed();
    // Dismiss active ping banner or finished timer with a tap
    if(!state.menu() && !hub.showInfo && g==deck::Tap &&
       (deck::plan.due || deck::canvas.pingActive(now) || (deck::canvas.timerActive && deck::canvas.timerRemainingMs(now)==0))){
      if(deck::plan.due){deck::plan.dismiss(now);deck::canvas.clearPing();}
      else if(deck::canvas.pingActive(now)){deck::plan.setNote("",0,now);deck::canvas.clearPing();}
      else deck::canvas.stopTimer();
      redraw=true;
    }else if(hub.showInfo){
      hub.showInfo=false;
      if(g==deck::Hold){state.row=deck::Portal;changedAt=now;}
      redraw=true;
    }else{
      bool wasHub=state.hub;
      state.handle(g,deck::faceCount);
      if(wasHub!=state.hub){
        if(state.hub)hub.start(clockSync,now);
        else hub.stop(state);
      }
      changedAt=now;redraw=true;
    }
  }

  if(clockSync.read(state)){redraw=true;changedAt=now;}
  if(state.menu() && now-changedAt>20000 && !button.down){state.row=-1;redraw=true;}
  hub.poll(state,now);
  if(hub.dirty){redraw=true;hub.dirty=false;changedAt=now;}
  // pack() holds only four bits of the face number, so compare the face too
  bool unsaved=clockSync.available && (saved!=state.pack() || savedFace!=state.face || savedRot!=state.rotation ||
                                      savedOverlay!=deck::canvas.overlay || hub.facePrefsDirty || deck::plan.dirty || deck::plan.noteDirty);
  if(unsaved && now-changedAt>=2000){
    if(clockSync.save(state)){
      saved=state.pack();savedFace=uint8_t(state.face);savedRot=state.rotation;
      if(clockSync.available && savedOverlay!=deck::canvas.overlay){
        clockSync.store.putUChar("overlay",deck::canvas.overlay);
        savedOverlay=deck::canvas.overlay;
      }
      if(deck::plan.dirty){
        clockSync.store.putBytes("plan",&deck::plan.keep,sizeof deck::plan.keep);
        deck::plan.dirty=false;
      }
      if(deck::plan.noteDirty){
        clockSync.store.putString("note",deck::plan.noteStays?deck::plan.note:"");
        deck::plan.noteDirty=false;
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
    const char* oldSource=clockSync.source;
    clockSync.poll(state,now);
    if(state.menu() && oldSource!=clockSync.source)redraw=true;
  }

  // A drawing on the Hub light needs a full picture, or the light goes away
  bool lamp=state.hub && state.light && hub.patchX<deck::lampX+deck::lampSize && hub.patchX+hub.patchW>deck::lampX && hub.patchY+hub.patchH>deck::lampY;
  // Fast path: live touch-drawing patch push without redrawing the whole screen
  if(hub.patchPending && !redraw && !state.menu() && !hub.showInfo &&
     state.face==deck::customFaceIndex && deck::canvas.frame &&
     deck::canvas.overlay==0 && !deck::canvas.timerActive && !deck::canvas.pingActive(now) && !lamp){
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

  // Reminders, and faces that change through the day
  if(const deck::Slot* slot=deck::plan.step(time(nullptr),clockSync.known(),now)){
    state.face=slot->face;
    if(slot->saver)state.motion=slot->saver==2;
    changedAt=now;redraw=true;
  }
  if(!state.menu() && !hub.showInfo && !deck::canvas.pingActive(now))
    if(const char* text=deck::plan.show(now))deck::canvas.setPing(text,now,10000);

  // Draw again when a note goes away
  static bool noted=false;
  if(noted!=deck::canvas.pingActive(now)){noted=!noted;redraw=true;}

  // Read the battery once a second while SETUP shows it
  static uint32_t batteryAt=0;
  if(state.row!=deck::Battery)batteryAt=0;
  else if(!batteryAt || now-batteryAt>=1000){
    int mv=readBattery();
    // Small changes are noise. Show them slowly.
    mv=batteryAt && abs(mv-state.millivolts)<100?(state.millivolts*3+mv+2)/4:mv;
    batteryAt=now|1;
    if(mv!=state.millivolts){state.millivolts=mv;redraw=true;}
  }

  // SETUP and the Hub screen move only for a short time
  bool moving=false;
  if(state.menu()){
    moving=deck::dial.step(state.row,button.pressed(now),state.motion,now);
    if(moving)redraw=true;
  }else deck::dial.close();
  if(hub.showInfo && hub.connecting && now-lastFrame>=80)redraw=true;

  timeval tv; gettimeofday(&tv,nullptr);
  int64_t look=tv.tv_sec*1000000LL+tv.tv_usec;
  if(look<lastLook)redraw=true;  // the clock was set back
  lastLook=look;
  bool full=redraw || clipTick || tv.tv_sec/60!=lastSecond/60;
  bool timerTick=deck::canvas.timerActive && (now-lastFrame>=250);
  bool still=state.menu() || hub.showInfo;
  if(still?redraw:(full || timerTick || look>=nextLook)){
    lastFrame=now;
    // Send the whole picture once a minute, in case the cable had a fault
    if(tv.tv_sec/60!=lastSecond/60)sendAll=true;
    tm local;localtime_r(&tv.tv_sec,&local);
    deck::sky.update(tv.tv_sec);
    deck::Moment t(local,tv.tv_usec/1000,state.twelve,state.motion,
                   state.faceTheme[state.face],state.faceOpt[state.face],state.metroCode,state.dialText);
    nextLook=look/1000*1000+deck::faces[state.face].next(t)*1000LL;
    for(int band=0;band<3;band++){
      if(!full && !state.menu() && !hub.showInfo && !deck::canvas.timerActive && !deck::canvas.pingActive(now)){
        if(state.face==0 && band!=2)continue;
        if(state.face==deck::customFaceIndex && !deck::canvas.hasClip && deck::canvas.overlay==0)continue;
      }
      if(hub.showInfo){
        deck::topY=band*deck::bandHeight;
        deck::drawHubScreen(hub.view,now);
      }else{
        deck::paintBand(state,t,band,clockSync.source,now);
      }
      for(int y=0;y<deck::bandHeight;y+=tile){
        sendStrip(deck::topY+y);
        sampleButton();
        if(hub.active && (y&31)==16)hub.poll(state,millis());
      }
    }
    lastSecond=tv.tv_sec;
    redraw=false;
    if(full)sendAll=false;  // a part of the screen can stay undrawn in other frames
  }

  // Rest until something can change, at most until the next second
  gettimeofday(&tv,nullptr);
  look=tv.tv_sec*1000000LL+tv.tv_usec;
  uint32_t after=millis();
  int wait=1000-int(tv.tv_usec/1000);
  if(!still){
    wait=deck::lo(wait,int(deck::clamp(int((nextLook-look)/1000),0,1000)));
    if(deck::canvas.timerActive)wait=deck::lo(wait,250-int(after-lastFrame));
    if(state.face==deck::customFaceIndex && deck::canvas.hasClip && state.motion)
      wait=deck::lo(wait,int(1000/deck::canvas.clipFps)-int(after-deck::canvas.clipLastMs));
  }
  sampleButton();
  bool working=redraw || moving || unsaved || pending!=deck::None || !button.idle() || hub.active || clockSync.running;
  if(working)delay(2);
  else deck::nap.rest(wait);
}

#pragma once
#include "Controls.h"
#include "Paint.h"
namespace deck {
// SETUP and the Hub screen. Both look like a rotary selector with one thing to read at a time.
namespace knob {
constexpr int bg=rgb(10,12,18),rim=rgb(18,21,30),rail=rgb(30,35,46),icon=rgb(122,134,152),
              on=rgb(255,184,76),pale=rgb(246,243,234),soft=rgb(150,160,176);
}

// QR code version 2: 25 x 25 squares, low error correction, up to 32 characters
struct Qr {
  static constexpr int size=25;
  uint32_t dark[size]={},fixed[size]={};
  char text[33]={};
  bool at(int r,int c)const{return dark[r]>>c&1;}
  void set(int r,int c,bool on){
    if(r<0 || c<0 || r>=size || c>=size)return;
    fixed[r]|=1UL<<c;
    if(on)dark[r]|=1UL<<c;else dark[r]&=~(1UL<<c);
  }
  static uint8_t times(int a,int b){
    int r=0;
    for(;b;b>>=1,a=a&128?(a<<1)^285:a<<1)if(b&1)r^=a;
    return uint8_t(r);
  }
  void make(const char* what){
    if(!strcmp(text,what) || strlen(what)>32)return;
    strcpy(text,what);
    memset(dark,0,sizeof dark);memset(fixed,0,sizeof fixed);
    // 34 bytes of data, then 10 bytes that repair small faults
    uint8_t bytes[44]={};
    int used=0,n=int(strlen(what));
    auto push=[&](int v,int bits){while(bits--){if(v>>bits&1)bytes[used>>3]|=128>>(used&7);used++;}};
    push(4,4);push(n,8);
    for(int i=0;i<n;i++)push(uint8_t(what[i]),8);
    for(int i=n+2,odd=0;i<34;i++,odd^=1)bytes[i]=odd?17:236;
    uint8_t gen[11]={1};
    for(int i=0,root=1;i<10;i++,root=times(root,2))for(int k=i+1;k>0;k--)gen[k]^=times(gen[k-1],root);
    uint8_t* rest=bytes+34;
    for(int i=0;i<34;i++){
      int f=bytes[i]^rest[0];
      for(int k=0;k<10;k++)rest[k]=(k<9?rest[k+1]:0)^times(gen[k+1],f);
    }
    // Three corner marks, the dotted lines, the small mark, and the format
    const int marks[3][2]={{0,0},{0,18},{18,0}};
    for(auto& m:marks)for(int y=-1;y<8;y++)for(int x=-1;x<8;x++){
      int d=hi(abs(x-3),abs(y-3));
      set(m[0]+y,m[1]+x,d!=2 && d!=4);
    }
    for(int i=8;i<17;i++){set(6,i,!(i&1));set(i,6,!(i&1));}
    for(int y=-2;y<3;y++)for(int x=-2;x<3;x++)set(18+y,18+x,hi(abs(x),abs(y))!=1);
    for(int i=0;i<15;i++){
      bool b=0x77C4>>i&1;
      if(i<8)set(i<6?i:i+1,8,b);
      else set(8,i==8?7:14-i,b);
      if(i<8)set(8,24-i,b);else set(10+i,8,b);
    }
    set(17,8,true);
    // The data goes up and down in columns of two
    int k=0;
    for(int right=24;right>0;right-=2){
      if(right==6)right=5;
      bool up=!((right+1)&2);
      for(int v=0;v<size;v++)for(int j=0;j<2;j++){
        int c=right-j,r=up?size-1-v:v;
        if(fixed[r]>>c&1)continue;
        bool b=k<352 && (bytes[k>>3]>>(7-(k&7))&1);
        k++;
        if(b!=((r+c)%2==0))dark[r]|=1UL<<c;
      }
    }
  }
  void draw(int x,int y,int s,int quiet)const{
    box(x-quiet,y-quiet,size*s+2*quiet,size*s+2*quiet,knob::pale);
    for(int r=0;r<size;r++)for(int c=0;c<size;c++)if(at(r,c))box(x+c*s,y+r*s,s,s,knob::bg);
  }
};

// Part of a ring with smooth edges. The angles go from 12 o'clock, clockwise.
inline void arc(float r0,float r1,float from,float to,int color){
  bool whole=from<=0 && to>=tau;
  float in=r0-0.5f,out=r1+0.5f;
  for(int y=hi(topY,int(119.5f-out));y<=lo(topY+bandHeight-1,int(120.5f+out));y++){
    float dy=y-119.5f,far=out*out-dy*dy;
    if(far<=0)continue;
    int half=int(sqrtf(far))+1,skip=in*in>dy*dy?int(sqrtf(in*in-dy*dy))-1:0;
    for(int x=120-half;x<120+half;x++){
      if(skip>0 && x==120-skip)x=120+skip;
      float dx=x-119.5f,d=sqrtf(dx*dx+dy*dy);
      if(d<in || d>out)continue;
      if(!whole){
        float a=atan2f(dx,-dy);
        if(a<0)a+=tau;
        if(a<from || a>to)continue;
      }
      tint(x,y,color,int(255*fminf(1,fminf(d-in,out-d))));
    }
  }
}

// 13 x 13 pictures. The left pixel is the high bit.
const uint16_t menuIcons[Rows][13]={
  {0x01F0,0x060C,0x0842,0x0842,0x1041,0x1041,0x1079,0x1001,0x1001,0x0802,0x0802,0x060C,0x01F0},
  {0x0000,0x003C,0x007E,0x0EFF,0x00FF,0x1CFF,0x00FF,0x0EFF,0x007E,0x003C,0x0000,0x0000,0x0000},
  {0x01F2,0x060E,0x080E,0x081E,0x1000,0x1000,0x1001,0x0001,0x0001,0x0F02,0x0E02,0x0E0C,0x09F0},
  {0x0000,0x03F8,0x0C06,0x1001,0x03F8,0x0404,0x0000,0x00E0,0x0110,0x0000,0x00E0,0x00E0,0x00E0},
  {0x07FC,0x0404,0x0404,0x0554,0x04A4,0x0554,0x04A4,0x0554,0x0404,0x0404,0x07FC,0x07BC,0x07FC},
  {0x000E,0x020A,0x0602,0x0E02,0x1FFE,0x1FFE,0x0E02,0x0602,0x020A,0x000E,0x0000,0x0000,0x0000}};
// (cx,cy) is the middle of the part that you can see. Empty rows and columns do not count.
inline void menuIcon(int which,float cx,float cy,int s,int color){
  int all=0,top=12,bottom=0,left=0,right=12;
  for(int j=0;j<13;j++)if(menuIcons[which][j]){all|=menuIcons[which][j];top=lo(top,j);bottom=j;}
  while(!(all>>(12-left)&1))left++;
  while(!(all>>(12-right)&1))right--;
  // The ball is heavier than the lines behind it, so it must sit more to the left
  if(which==Motion)left+=2;
  int x=int(roundf(cx+0.5f-(left+right+1)*s/2.f)),y=int(roundf(cy+0.5f-(top+bottom+1)*s/2.f));
  for(int j=0;j<13;j++)for(int i=0;i<13;i++)if(menuIcons[which][j]>>(12-i)&1)box(x+i*s,y+j*s,s,s,color);
}

// The moving parts of SETUP: where the knob points, and how far a hold is
struct Dial {
  float pos=0,hold=0;
  bool open=false;
  uint32_t last=0;
  void close(){open=false;hold=0;}
  // held is the time of the press so far in ms, or 0. Returns true while something moves.
  bool step(int row,uint32_t held,bool motion,uint32_t now){
    uint32_t passed=open?now-last:0;
    last=now;
    float way=row-pos;
    way-=Rows*roundf(way/Rows);
    if(!open || !motion || fabsf(way)<0.01f)pos=row;
    else pos+=way*(1-expf(-float(passed)/90));
    bool moving=open && pos!=float(row);
    open=true;
    // The ring starts late, because a tap or a double tap must not show it
    constexpr int late=350,full=900;  // Button reports a hold after 900 ms
    float before=hold;
    hold=held<late?0:fminf(1,(held-late)/float(full-late));
    return moving || hold!=before;
  }
};
inline Dial dial;

inline void settings(const State& st,const char* status,const char* source,const char* hubStatus="OFF"){
  using namespace knob;
  if(!dial.open)dial.pos=st.row;
  box(0,topY,240,bandHeight,rim);
  for(int y=topY;y<topY+bandHeight;y++){
    float dy=y-119.5f,far=79*79-dy*dy;
    if(far>0){int half=int(sqrtf(far)+0.5f);box(120-half,y,2*half,1,bg);}
  }
  float a=dial.pos*tau/Rows,px=sinf(a),py=-cosf(a),kx=119.5f+px*98,ky=119.5f+py*98;
  struct Spot{float x,y;bool near;} spots[Rows];
  for(int k=0;k<Rows;k++){
    // Icons have an even width, so their middle is between two pixels
    float b=k*tau/Rows,x=roundf(119+sinf(b)*98)+0.5f,y=roundf(119-cosf(b)*98)+0.5f;
    bool near=hypotf(x-kx,y-ky)<16;
    if(hypotf(x-kx,y-ky)<1){kx=x;ky=y;}
    spots[k]={x,y,near};
  }
  seg(kx,ky,kx,ky,19,on);
  for(int k=0;k<Rows;k++)menuIcon(k,spots[k].x,spots[k].y,2,spots[k].near?bg:icon);
  arc(76,78,0,tau,rail);
  if(dial.hold>0)arc(74,78,0,dial.hold*tau,on);
  // The pointer
  for(int y=hi(topY,40);y<lo(topY+bandHeight,200);y++)for(int x=40;x<200;x++){
    float dx=x-119.5f,dy=y-119.5f,u=dx*px+dy*py;
    if(u>=68 && u<=76 && fabsf(dy*px-dx*py)<=77-u)dot(x,y,on);
  }
  static const char* const names[Rows]={"CLOCK","MOTION","ROTATE","WI-FI","HUB","EXIT"};
  static const char* const turns[4]={"0\xF8","90\xF8","180\xF8","270\xF8"};
  // status is USB without a saved network, or else OFF, WAIT, OK or RETRY
  bool unset=!strcmp(status,"USB"),online=!unset && strcmp(status,"OFF"),hubOn=strcmp(hubStatus,"OFF");
  const char* values[Rows]={st.twelve?"12 H":"24 H",st.motion?"ON":"OFF",turns[st.rotation&3],online?"ON":"OFF",hubStatus,"BACK"};
  const char* value=values[st.row];
  bool lit=strcmp(value,"OFF");
  int scale=strlen(value)>5?3:4;
  label(120,82,names[st.row],2,2,soft);
  label(120,scale==4?108:112,value,scale,1,lit?pale:soft);
  // Wi-Fi needs a name and a password first, and they come over USB
  label(120,151,st.row==Exit?"HOLD TO LEAVE":st.row==Radio && unset?"SET UP BY USB":"HOLD TO CHANGE",1,0,on);
  // Where the time came from, or what Wi-Fi does now
  const char* note=st.row==Format?source:st.row!=Radio || unset?"":!online?"NO TIME SYNC":
                   !strcmp(status,"OK")?"TIME IS SET":!strcmp(status,"RETRY")?"NOT FOUND":hubOn?"AFTER THE HUB":"CONNECTING";
  label(120,166,note,1,0,soft);
}

struct HubView {
  enum Mode {Joining,Home,Direct} mode=Joining;
  char name[33]={},ip[16]={};  // the home network, and the address of the clock
  bool phone=false;            // a phone is on the clock's own network
};
inline void drawHubScreen(const HubView& v,uint32_t now){
  using namespace knob;
  box(0,topY,240,bandHeight,bg);
  if(v.mode==HubView::Joining){
    arc(113,116,0,tau,rail);
    float a=now%2600/2600.f*tau;
    for(int k=0;k<3;k++){
      float from=fmodf(a+k*tau/3,tau);
      arc(113,116,from,fminf(tau,from+0.7f),on);
      if(from+0.7f>tau)arc(113,116,0,from+0.7f-tau,on);
    }
    menuIcon(Radio,119.5f,78,5,now%700<480?on:soft);
    label(120,128,"JOINING",3,1,pale);
    if(strlen(v.name)<=15)label(120,162,v.name,2,1,soft);
    else label(120,164,v.name,1,0,soft);
    return;
  }
  // On the clock's own network, the first code joins the phone, and the next one opens the Hub
  bool join=v.mode==HubView::Direct && !v.phone;
  static Qr code;
  char text[33];
  if(join)strcpy(text,"WIFI:T:nopass;S:KADRAN-HUB;;");
  else snprintf(text,sizeof text,"http://%s",v.ip);
  code.make(text);
  arc(113,116,0,tau,on);
  label(120,20,join?"JOIN":"SCAN",2,3,on);
  code.draw(70,48,4,8);
  label(120,168,join?"KADRAN-HUB":v.mode==HubView::Direct?v.ip:"KADRAN.LOCAL",2,0,pale);
  if(join || v.mode==HubView::Home)label(120,191,v.ip,1,1,soft);
}
}

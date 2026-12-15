#pragma once
#include "Smooth.h"
namespace deck {

// A split-flap machine. At each change the old leaf falls and shows the new one.
struct Leaf{int hi,mid,low,ink,gap,clip,shadow;};

// One card. part is 0 to 1 while the leaf falls, and 1 when the card is at rest.
inline void flapCard(int cx,int cy,int w,int h,const char* was,const char* now,float part,
                     const Type& type,int cell,const Leaf& p){
  int x0=cx-w/2,y0=cy-h/2,half=h/2,r=h>50?8:4;
  if(y0-2>=topY+bandHeight || y0+h+6<topY)return;
  bool falling=part<1;
  const Line lines[2]={{type,now,w/2.f,0,cell},{type,falling?was:now,w/2.f,0,cell}};
  int textY=(h-(type.h-4)+1)/2;
  auto inset=[&](int j){
    int k=j<r?r-1-j:j>=h-r?j-(h-r):-1;
    return k<0?0:r-int(sqrtf(float(r*r-k*k))+0.5f);
  };
  // One row of a card, without shadows
  uint16_t art[96];
  auto paint=[&](const Line& line,int j){
    bool upper=j<half;
    int base=upper?mix(p.hi,p.mid,j*255/half):mix(p.low,p.mid,(j-half)*150/half);
    int ink=upper?p.ink:mix(p.ink,p.low,22);
    for(int i=0;i<w;i++)art[i]=base;
    line.row(j-textY+2,[&](int x,int a){if(unsigned(x)<unsigned(w))art[x]=mix(art[x],ink,a);});
  };

  // Waiting leaves make thin edges under the card
  for(int i=h>50?3:2;i>0;i--)
    box(x0+3+i,y0+h-1+i,w-6-2*i,1,i&1?mix(p.mid,0,90):mix(p.hi,0xFFFF,10));
  for(int j=0;j<h;j++){
    if(!visible(y0+j+5))continue;
    // The card hides most of its shadow
    for(int i=inset(j);i<w-inset(j);i++)if(j+5>=h-r || i+2>=w-r)tint(x0+i+2,y0+j+5,0,p.shadow);
  }

  float fall=falling?fminf(1,powf(part/0.82f,1.9f)):1;
  float angle=fall*tau/2;
  if(falling && part>0.82f)angle-=sinf((part-0.82f)/0.18f*tau/2)*0.14f;
  float lean=sinf(angle);
  bool above=angle<tau/4;
  int cover=falling?int(fmaxf(0,lean*120+(above?0:40))):0;
  for(int j=0;j<h;j++){
    if(!visible(y0+j))continue;
    paint(lines[j>=half],j);
    int shade=!falling?0:j<half?int((1-fall)*110):cover-cover*(j-half)/h;
    for(int i=inset(j);i<w-inset(j);i++)dot(x0+i,y0+j,shade?mix(art[i],0,shade):art[i]);
  }
  if(falling){
    // The falling leaf is squeezed toward the hinge. It is a little wider because it leans at you.
    float len=fabsf(cosf(angle))*half;
    for(int d=0;d<len;d++){
      int y=above?cy-1-d:cy+d;
      if(!visible(y))continue;
      int from=lo(half-1,int(d/len*half)),j=above?half-1-from:half+from;
      paint(lines[above],j);
      float grow=lean*(h>50?5:2)*(d/fmaxf(1,len));
      int a=int(roundf(x0+inset(j)-grow)),b=int(roundf(x0+w-inset(j)+grow));
      for(int x=a;x<b;x++){
        int i=clamp(int(roundf((x+0.5f-cx)*w/(w+2*grow)+w/2.f-0.5f)),0,w-1);
        dot(x,y,above?mix(art[i],0,int(lean*130)):mix(art[i],0xFFFF,int(lean*34)));
      }
    }
  }
  box(x0,cy-1,w,2,p.gap);
  for(int i=1;i<w-1;i++)tint(x0+i,cy+1,0xFFFF,22);
  // Clips that hold the axle
  int clipH=h>50?12:6,clipW=h>50?4:2;
  const int clips[2]={x0-1,x0+w+1-clipW};
  for(int x:clips){
    box(x,cy-clipH/2,clipW,clipH,p.clip);
    box(x,cy-clipH/2,clipW,1,mix(p.clip,0xFFFF,120));
  }
}

void drawFlip(const Moment& t){
  // Themes 0-5 are quiet: Charcoal, Cream, Silver, Navy, Forest, Walnut
  // Themes 6-11 are fun: Vermilion, Mustard, Bubblegum, Mint, Grape, Confetti
  // Case top and bottom, a light card, a dark card, the accent, and if the dark card is the usual one
  struct Case{int top,bottom,light,dark,accent;bool usual,bright;};
  static const Case cases[12]={
    {rgb(58,60,66),rgb(20,21,24),rgb(236,230,216),rgb(40,41,45),rgb(255,180,70),true,false},
    {rgb(240,233,218),rgb(208,198,178),rgb(255,252,244),rgb(38,36,35),rgb(224,84,40),true,true},
    {rgb(214,218,222),rgb(150,156,164),rgb(250,251,252),rgb(44,48,54),rgb(40,120,210),false,true},
    {rgb(30,52,92),rgb(8,16,36),rgb(226,236,248),rgb(34,60,106),rgb(110,206,255),true,false},
    {rgb(34,74,58),rgb(10,32,26),rgb(238,232,208),rgb(22,52,42),rgb(232,180,84),false,false},
    {rgb(134,82,46),rgb(78,42,22),rgb(246,234,210),rgb(46,28,20),rgb(226,120,40),false,false},
    {rgb(238,78,38),rgb(176,38,16),rgb(252,246,234),rgb(40,24,22),rgb(214,48,20),false,false},
    {rgb(246,188,40),rgb(214,138,10),rgb(255,248,222),rgb(62,40,18),rgb(222,78,20),true,true},
    {rgb(255,158,196),rgb(240,96,152),rgb(255,246,250),rgb(178,28,92),rgb(236,50,130),false,true},
    {rgb(150,230,206),rgb(84,188,164),rgb(248,255,250),rgb(14,92,82),rgb(250,110,96),false,true},
    {rgb(150,104,226),rgb(86,46,160),rgb(246,240,255),rgb(52,24,104),rgb(255,200,60),true,false},
    {rgb(255,246,228),rgb(246,228,200),0xFFFF,rgb(34,34,60),rgb(255,92,92),false,true},
  };
  int theme=t.theme%12;
  const Case& k=cases[theme];
  // Option bits: 1 = hide the seconds, 2 = swap light and dark cards
  bool hideSeconds=t.opt&1,dark=k.usual!=bool(t.opt&2);
  auto leaf=[&](int face,int ink){
    return Leaf{mix(face,0xFFFF,dark?30:110),face,mix(face,0,dark?80:22),ink,mix(k.bottom,0,200),
                k.bright?mix(k.bottom,0,110):mix(k.top,0xFFFF,130),k.bright?64:90};
  };
  int sub=k.bright?mix(k.bottom,0,150):mix(k.top,0xFFFF,140);
  Leaf leaves[5];
  for(Leaf& l:leaves)l=leaf(dark?k.dark:k.light,dark?k.light:k.dark);
  leaves[4].ink=dark?mix(k.accent,0xFFFF,120):mix(k.accent,0,56);
  static const int party[5]={rgb(255,92,92),rgb(64,92,220),rgb(48,180,170),rgb(255,196,40),rgb(170,92,220)};
  if(theme==11)for(int i=0;i<5;i++)
    leaves[i]=dark?leaf(k.dark,party[i]):leaf(party[i],i==3?rgb(60,40,20):0xFFFF);

  int cy=hideSeconds?114:107,smallY=hideSeconds?192:187;
  // Moulded case, with light from the top
  for(int y=topY;y<topY+bandHeight;y++)box(0,y,240,1,mix(k.top,k.bottom,y*255/239));
  if(theme==5){
    // Walnut: long waves with fine streaks
    static int8_t wave[256];
    if(!wave[64])for(int i=0;i<256;i++)wave[i]=int8_t(127*sinf(i*tau/256));
    for(int y=topY;y<topY+bandHeight;y++){
      bool behind=y>=cy-46 && y<cy+46;
      int bend=noise(y>>1)%100*256/377,shift=noise(y)%40,far=int(y*17.11f);
      for(int x=0;x<240;x++){
        if(behind && x==34)x=206;
        int g=wave[(far+bend+wave[((x*21+y*13)*41>>10)&255]*98/127)&255];
        bool streak=noise(y*977+((x+shift)>>4)*31)%100<14;
        tint(x,y,g>25?rgb(60,30,14):rgb(176,116,68),abs(g)*46/127+(streak?26:0));
      }
    }
  }
  if(theme==11)for(int i=0;i<46;i++){
    static const int colors[5]={rgb(255,92,92),rgb(48,180,170),rgb(255,196,40),rgb(96,88,220),rgb(255,140,180)};
    float a=noise(i+5)%628/100.f;
    int far=70+noise(i+70)%46,x=int(120+far*sinf(a)),y=int(120-far*cosf(a)),c=colors[i%5],up=i<26?3:-3;
    if(i%3==0)disc(x,y,3,c);
    else if(i%3==1)thickLine(x-4,y-up,x+4,y+up,1,c);
    else{line(x-4,y+3,x,y-4,c);line(x,y-4,x+4,y+3,c);line(x+4,y+3,x-4,y+3,c);}
  }
  ring(120,120,118,mix(k.top,0xFFFF,40));ring(120,120,117,mix(k.bottom,0,60));
  if(t.brand[0] && theme==11 && !canvas.hasBrandSprite){
    int w=int(strlen(t.brand))*10;
    box(118-w/2,31,w+2,14,k.top);
  }
  drawBrand(120,35,t.brand,4,sub);
  if(t.twelve)label(120,212,t.period,1,2,sub);

  // Soft recess behind the two big cards
  static const uint8_t depth[5]={26,49,70,89,106};
  for(int y=hi(topY,cy-54);y<lo(topY+bandHeight,cy+62);y++){
    int cut=y<cy-46?cy-46-y:y>cy+53?y-cy-53:0,edge=lo(y-(cy-54),cy+61-y);
    for(int x=26+cut;x<214-cut;x++){
      if(y>=cy-42 && y<cy+42 && (x==33 || x==123))x+=84;
      int in=lo(lo(x-26-cut,213-cut-x),edge);
      tint(x,y,0,depth[clamp(in,0,4)]);
    }
  }

  // Progress of each change
  int ms=t.motion?t.s*1000+t.ms:60000;
  auto part=[&](const char* a,const char* b,int span){return strcmp(a,b)?fminf(1,ms/float(span)):1.f;};
  char hour[3]={t.hm[0],t.hm[1],0},hourOld[3]={t.previous[0],t.previous[1],0};
  flapCard(75,cy,88,100,hourOld,hour,part(hourOld,hour,620),flipType,41,leaves[0]);
  flapCard(165,cy,88,100,t.previous+3,t.hm+3,part(t.previous+3,t.hm+3,620),flipType,41,leaves[1]);
  char day[4]={},dayOld[4]={},num[3]={},numOld[3]={};
  memcpy(day,t.date,3);memcpy(dayOld,t.dateBefore,3);
  memcpy(num,t.date+4,2);memcpy(numOld,t.dateBefore+4,2);
  flapCard(hideSeconds?98:76,smallY,52,28,dayOld,day,part(dayOld,day,400),flipSmall,0,leaves[2]);
  flapCard(hideSeconds?148:124,smallY,hideSeconds?36:34,28,numOld,num,part(numOld,num,400),flipSmall,11,leaves[3]);
  if(!hideSeconds){
    char secOld[14];
    snprintf(secOld,sizeof secOld,"%02d",(t.s+59)%60);
    flapCard(168,smallY,36,28,secOld,t.sec,t.motion?fminf(1,t.ms/330.f):1,flipSmall,11,leaves[4]);
  }
}
}

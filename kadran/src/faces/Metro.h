#pragma once
#include "Smooth.h"
#include "MetroMap.h"
namespace deck {

// 'o' is an eye
const char* const catWalk[2][9]={
  {"............#..#.","#...........####.","#...........#o#o.",".#.########.####.","..##############.","..############...","..############...","..##..#...##.#...",".##...#....#..#.."},
  {"............#..#.",".#..........####.","#...........#o#o.","#..########.####.",".###############.","..############...","..############...","...##.#...#.##...","...#..##..#.#...."}};
const char* const catSit[2][9]={
  {"......#..#.","......####.","......#o#o.","......####.",".....####..","....#####..","....#####..","#..######..",".##.####..."},
  {"......#..#.","......####.","......####.","......####.",".....####..",".#..#####..","#...#####..","#..######..",".##.####..."}};

// A point on the dial. turn is 0 to 1 from 12 o'clock.
inline void onDial(float turn,float r,float& x,float& y){
  x=119.5f+r*sinf(turn*tau);y=119.5f-r*cosf(turn*tau);
}
// One train car on a circle of radius R. paint(x, y, edge, along, across) runs for each pixel near it.
// edge is below 0 inside the car.
template<class F> void arcCar(float R,float turn,float len,float r,F paint){
  float cx,cy,b=len+r+3,c=cosf(turn*tau),s0=sinf(turn*tau);
  float in=(R-r-3)*(R-r-3),out=(R+r+3)*(R+r+3);
  onDial(turn,R,cx,cy);
  for(int y=hi(topY,int(floorf(cy-b)));y<=lo(topY+bandHeight-1,int(cy+b));y++)
    for(int x=int(floorf(cx-b));x<=int(cx+b);x++){
      float dx=x-119.5f,dy=y-119.5f,d2=dx*dx+dy*dy;
      if(d2<in || d2>out)continue;
      // The car covers a small angle, so a short series gives the arc length
      float away=root(d2),d=d2*away-R,u=(dx*c+dy*s0)*away,u2=u*u;
      float s=u*(1+u2*(1/6.f+u2*0.075f))*R,ex=fabsf(s)-len+2,ey=fabsf(d)-r+2;
      if(ex>=6)continue;
      float edge=ex<=0?(ey<=0?0:ey):ey<=0?ex:sqrtf(ex*ex+ey*ey);
      paint(x,y,edge-2,s,d);
    }
}

// A transit map. The inner ring is the hour, and the outer ring is the minute.
void drawMetro(const Moment& t){
  // Themes: 0=Day Map, 1=Night Map, 2=Blueprint, 3=Cream, 4=Candy, 5=Forest
  // pale and ring: track ahead and behind. loop: outer track. a to d: side lines.
  struct Pal{int bg,pale,ring,loop,a,b,c,d,sign,ink,band,bandInk,out,hole,win,cats[3],eye;};
  constexpr int white=0xFFFF;
  static const Pal pals[6]={
    {rgb(250,249,244),rgb(208,218,232),rgb(0,96,190),rgb(226,226,218),rgb(230,44,48),rgb(0,152,88),rgb(252,190,24),rgb(244,120,36),rgb(24,25,30),white,rgb(0,96,190),white,rgb(24,25,30),white,rgb(255,226,140),{rgb(30,30,34),rgb(232,134,48),rgb(130,132,140)},rgb(250,230,90)},
    {rgb(10,12,22),rgb(34,46,76),rgb(74,154,255),rgb(30,34,52),rgb(255,86,94),rgb(44,204,134),rgb(255,208,74),rgb(255,144,64),rgb(30,34,52),rgb(244,246,255),rgb(74,154,255),rgb(8,12,26),rgb(242,245,255),rgb(10,12,22),rgb(44,70,130),{rgb(238,240,246),rgb(240,148,62),rgb(150,156,176)},rgb(20,24,40)},
    {rgb(16,56,132),rgb(48,92,172),rgb(250,252,255),rgb(34,76,156),rgb(150,192,246),rgb(150,192,246),rgb(110,160,228),rgb(130,176,238),rgb(250,252,255),rgb(16,56,132),rgb(255,214,84),rgb(16,50,120),rgb(250,252,255),rgb(16,56,132),rgb(16,56,132),{rgb(250,252,255),rgb(255,214,84),rgb(150,192,246)},rgb(16,56,132)},
    {rgb(242,230,206),rgb(222,204,172),rgb(192,62,38),rgb(230,214,184),rgb(40,98,106),rgb(90,118,62),rgb(222,160,52),rgb(152,94,58),rgb(54,38,32),rgb(252,242,222),rgb(192,62,38),rgb(252,242,222),rgb(54,38,32),rgb(252,242,222),rgb(255,216,134),{rgb(54,38,32),rgb(206,108,40),rgb(140,120,100)},rgb(255,216,134)},
    {rgb(255,232,240),rgb(250,200,220),rgb(236,62,138),rgb(252,216,230),rgb(122,92,230),rgb(40,186,190),rgb(255,190,70),rgb(255,138,110),white,rgb(92,36,92),rgb(236,62,138),white,rgb(92,36,92),white,rgb(255,224,120),{rgb(92,36,92),rgb(255,150,90),rgb(150,110,170)},rgb(255,224,120)},
    {rgb(14,40,34),rgb(34,72,60),rgb(240,196,92),rgb(24,56,48),rgb(226,108,82),rgb(110,190,140),rgb(196,214,170),rgb(130,160,130),rgb(240,232,208),rgb(20,48,40),rgb(240,196,92),rgb(20,48,40),rgb(240,232,208),rgb(14,40,34),rgb(90,64,20),{rgb(240,232,208),rgb(226,140,70),rgb(150,170,150)},rgb(20,48,40)},
  };
  const Pal& p=pals[t.theme%6];
  // Option bits: 1 = next stop on the sign, 2 = no visitors
  bool nextStop=t.opt&1,visitors=t.motion && !(t.opt&2);
  constexpr float R=95,loopR=111;
  float sec=t.seconds(),part=(t.minute*60+sec)/3600;

  // The map does not move. The hour ring changes colour where the train has been.
  const int layer[9]={p.bg,p.a,p.b,p.c,p.d,p.pale,p.loop,p.out,p.hole};
  float headX=sinf(part*tau),headY=-cosf(part*tau);
  for(int y=topY;y<topY+bandHeight;y++){
    const uint8_t* run=metroRuns+metroRows[y];
    uint16_t* line=pixels+(y-topY)*240;
    float dy=y-119.5f;
    for(int x=0;x<240;run+=2){
      int kind=run[1]>>4,cover=(run[1]&15)*17,end=x+run[0];
      if(kind==MapRing){
        int ahead=mix(p.bg,p.pale,cover),behind=mix(p.bg,p.ring,cover);
        for(;x<end;x++){
          float dx=x-119.5f;
          bool passed=headX*dy-headY*dx<=0;
          passed=part<0.5f?dx>=0 && passed:dx>=0 || passed;
          line[x]=passed?behind:ahead;
        }
      }else{
        box(x,y,run[0],1,mix(p.bg,layer[kind],cover));
        x=end;
      }
    }
  }

  // Trains on the side lines. They go under the ring.
  struct Spot{float x,y;};
  static const Spot lineA[6]={{72,37},{72,46},{106,80},{133,160},{167,194},{167,202}};
  static const Spot lineB[6]={{167,37},{167,46},{133,80},{106,160},{72,194},{72,202}};
  static const Spot lineC[2]={{115.5f,26},{115.5f,212}},lineD[2]={{123.5f,212},{123.5f,26}};
  auto shuttle=[&](const Spot* way,int count,float f){
    float total=0;
    for(int i=1;i<count;i++)total+=hypotf(way[i].x-way[i-1].x,way[i].y-way[i-1].y);
    auto walk=[&](float u){
      float left=fminf(1,fmaxf(0,u))*total;
      for(int i=1;;i++){
        float len=hypotf(way[i].x-way[i-1].x,way[i].y-way[i-1].y);
        if(left<=len || i==count-1){
          float k=left/len;
          return Spot{way[i-1].x+(way[i].x-way[i-1].x)*k,way[i-1].y+(way[i].y-way[i-1].y)*k};
        }
        left-=len;
      }
    };
    for(int k=0;k<2;k++){
      float u=f*1.14f-0.02f-k*0.052f;
      if(u<0.06f || u>1)continue;
      Spot a=walk(u),b=walk(u-0.034f);
      float far=fmaxf(hypotf(a.x-119.5f,a.y-119.5f),hypotf(b.x-119.5f,b.y-119.5f));
      if(far>84)continue;
      seg(a.x,a.y,b.x,b.y,3,p.bg);seg(a.x,a.y,b.x,b.y,2.1f,p.out);
    }
  };
  float run=t.minute*60+sec;
  shuttle(lineA,6,fmodf(run,30)/30);shuttle(lineB,6,fmodf(run+11,30)/30);
  shuttle(lineC,2,fmodf(run+21,24)/24);shuttle(lineD,2,fmodf(run+4,24)/24);

  // Passengers gather at the next station. They step on when the train arrives.
  const int coats[5]={p.a,p.b,p.c,p.d,p.ring};
  int next=t.minute/5+1;
  float wait=t.minute%5*60+sec;
  for(int k=0;k<5;k++){
    float here=fminf(1,fmaxf(0,wait-(20+k*48))),board=fminf(1,fmaxf(0,(wait-291-k*1.3f)/1.4f));
    if(here<=0 || board>=1)continue;
    // Sometimes one of them jumps
    float hop=t.motion && wait<285 && noise(k*31+int(wait/2))%7==0?fabsf(sinf(wait*6.2832f))*2:0,x,y;
    onDial(next/12.f+(k-2)*0.0105f*(1-board),104.5f-board*9-(1-here)*8+hop,x,y);
    seg(x,y,x,y,2.6f,p.bg);seg(x,y,x,y,1.8f*here,coats[(k+next)%5]);
  }

  // The minute train: three cars with lit windows and headlights
  for(int k=2;k>=0;k--)arcCar(R,part-(8+k*17.5f)/(tau*R),7.6f,6.2f,[&](int x,int y,float edge,float s,float d){
    if(edge>1.6f)return;
    tint(x,y,p.bg,int((1.6f-edge)*255));tint(x,y,p.out,int((0.5f-edge)*255));
    float w=fmaxf(fabsf(fmodf(s+9.6f,4.8f)-2.4f)-1.3f,fabsf(d)-1.8f);
    if(fabsf(s)<6.6f)tint(x,y,p.win,int((0.5f-w)*255));
    if(k==0)tint(x,y,p.c,int((1.6f-hypotf(s-6.2f,fabsf(d)-3.4f))*255));
  });
  // The seconds train gets new paint each minute, and a rainbow in the first minute of the hour
  static const int bow[6]={rgb(240,60,70),rgb(250,150,40),rgb(250,214,60),rgb(60,190,110),rgb(60,130,240),rgb(160,90,230)};
  bool party=t.minute==0;
  int coat=coats[(t.minute*3+t.hour)%4];
  for(int k=party?5:2;k>=0;k--)arcCar(loopR,sec/60-(6+k*12.5f)/(tau*loopR),5.4f,3.6f,[&](int x,int y,float edge,float s,float d){
    if(edge>1.3f)return;
    tint(x,y,p.bg,int((1.3f-edge)*255));tint(x,y,party?bow[k]:coat,int((0.5f-edge)*255));
    if(fabsf(s)<4 && fabsf(fmodf(s,3))<1.9f)tint(x,y,white,int((1-fabsf(d))*210));
  });

  constexpr int x0=46,y0=79,w=148,h=82,bandY=55;
  // A cat visits each minute. It walks on the sign, sits, looks around, and leaves.
  float cat=sec-(t.minute%2?8:30);
  if(visitors && cat>0 && cat<27){
    int middle=96+noise(t.minute+t.hour*60)%50;
    bool left=noise(t.minute*5+t.hour)%2,sits=cat>=8 && cat<=18;
    int start=left?174:66,end=left?66:174;
    float x=cat>18?middle+(end-middle)*fminf(1,(cat-18)/8):start+(middle-start)*(cat<1?0:cat<8?(cat-1)/7:1);
    float up=fminf(1,fminf(cat,27-cat));
    bool blink=fmodf(cat,3)>2.7f || (cat>12 && cat<12.3f);
    const char* const* art=sits?catSit[blink]:catWalk[int(cat*5)%2];
    int wide=int(strlen(art[0])),color=p.cats[(t.minute+t.hour)%3];
    for(int j=0;j<9;j++)for(int i=0;i<wide;i++){
      char ch=art[j][left?wide-1-i:i];
      if(ch!='.')box(int(roundf(x-wide))+i*2,y0-21+j*2+int(roundf((1-up)*18)),2,2,ch=='o'?p.eye:color);
    }
  }
  // Fireworks for a new hour
  if(visitors && party && t.s<14)for(int b=0;b<12;b++){
    float q=sec-b*1.05f;
    if(q<0 || q>1.5f)continue;
    int bx=84+noise(b+3)%72,by=b%2?50+noise(b)%10:184+noise(b)%8;
    for(int i=0;i<14;i++){
      float a=i*tau/14+b,far=(i%2?24:15)*(1-expf(-q*2.6f)),c=cosf(a),s=sinf(a);
      seg(bx+far*c,by+far*s+q*q*5,bx+far*0.72f*c,by+far*0.72f*s+q*q*4,1.3f*(1-q/1.5f),bow[(b+i%2*2)%6]);
    }
  }

  // Station sign: the time, and a strip for the place and the date
  auto plate=[&](float px,float py,float pw,float ph,float r,int top,int low,int split){
    for(int y=hi(topY,int(py));y<lo(topY+bandHeight,int(py+ph));y++){
      float ey=fmaxf(0,fmaxf(py+r-y-0.5f,y+0.5f-(py+ph-r)));
      // Only the corners need smooth edges
      int side=ey>0?int(r)+1:0;
      box(int(px)+side,y,int(px+pw)-int(px)-2*side,1,y>=split?low:top);
      if(!side)continue;
      for(int x=int(px);x<int(px+pw);x++){
        if(x==int(px)+side)x=int(px+pw)-side;
        float ex=fmaxf(0,fmaxf(px+r-x-0.5f,x+0.5f-(px+pw-r)));
        tint(x,y,y>=split?low:top,ex>0 && ey>0?int((r+0.5f-sqrtf(ex*ex+ey*ey))*255):255);
      }
    }
  };
  if(t.twelve){
    // AM or PM hangs under the sign
    plate(103,y0+h-6,34,24,7,p.bg,p.bg,0);plate(106,y0+h-6,28,21,5,p.sign,p.sign,0);
    label(120,y0+h+4,t.period,1,1,p.ink);
  }
  plate(x0-3,y0-3,w+6,h+6,11,p.bg,p.bg,0);
  plate(x0,y0,w,h,8,p.sign,p.band,y0+bandY);
  smooth(Line(signType,t.hm,120),y0+9,p.ink);
  int by=y0+bandY+8;
  if(nextStop){
    int m=(t.minute/5+1)*5,hour=t.hour;
    if(m==60){m=0;hour=(hour+1)%24;}
    if(t.twelve)hour=(hour+11)%12+1;
    char stop[24];
    snprintf(stop,sizeof stop,"%02d:%02d",hour%100,m);
    smooth(Line(signSmall,"NEXT",x0+38,1),by,p.bandInk);smooth(Line(signSmall,stop,x0+108,1),by,p.bandInk);
    seg(x0+66,by+6,x0+76,by+6,1,p.bandInk);
    seg(x0+72,by+2,x0+76,by+6,1,p.bandInk);seg(x0+72,by+10,x0+76,by+6,1,p.bandInk);
  }else if(t.tag[0]){
    char day[7]={};
    memcpy(day,t.date,6);
    smooth(Line(signSmall,t.tag,x0+31,1),by,p.bandInk);smooth(Line(signSmall,day,x0+101,1),by,p.bandInk);
    box(x0+55,by,1,12,mix(p.band,p.bandInk,120));
  }else smooth(Line(signSmall,t.date,120,1),by,p.bandInk);
}
}

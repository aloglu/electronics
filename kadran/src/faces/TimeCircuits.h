#pragma once
#include "../Paint.h"
#include "../Circuits.h"
namespace deck {

// Three rows of segment lamps on a metal panel, like the dashboard clock in the film.
namespace tc {
constexpr int panelHi=rgb(112,114,120),panelLo=rgb(70,72,78),window=rgb(6,5,6);
constexpr int plate=rgb(150,20,22),strip=rgb(12,12,14),stripInk=rgb(232,232,226);
constexpr int red=rgb(255,48,32),lime=rgb(64,255,72),gold=rgb(255,186,24);
const char months[12][4]={"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};

// Lit segments: a to f go around the edge, G and g are the middle, h to m are inside.
// D and V have their own shapes, because plain segments are hard to read at this size.
inline const char* segments(char ch){
  static const char set[]="0123456789ABCDEFGJLMNOPRSTUVY";
  static const char* const on[]={"abcdef","bc","abdeGg","abcdGg","bcfGg","acdfGg","acdefGg","abc","abcdefGg","abcdfGg",
    "abcefGg","abcdilg","adef","bcD","adefGg","aefGg","acdefg","bcde","def","bcefhj","bcefhm","abcdef","abefGg","abefGgm",
    "acdfGg","ail","bcdef","bfV","hjl"};
  const char* at=ch?strchr(set,ch):nullptr;
  return at?on[at-set]:"";
}
// One character in a w x h cell. t is the thickness of a segment.
inline void glyph(char ch,int x,int y,int w,int h,int t,int c){
  if(y>=topY+bandHeight || y+h<=topY)return;
  const char* s=segments(ch);
  int mid=(h-t)>>1,half=t>>1,a=half+1,top=half+1,bot=h-half-1,up=mid+half,low=up+(t&1),cx=(w-t)>>1;
  bool both=strchr(s,'G') && strchr(s,'g');
  auto inset=[&](int i){return abs(2*i-(t-1))/2;};
  auto H=[&](int x0,int x1,int yy){for(int j=0;j<t;j++){int e=inset(j);box(x+x0+e,y+yy+j,x1-x0-2*e,1,c);}};
  auto V=[&](int xx,int y0,int y1){for(int i=0;i<t;i++){int e=inset(i);box(x+xx+i,y+y0+e,1,y1-y0-2*e,c);}};
  auto D=[&](int x0,int y0,int x1,int y1){
    for(int j=y0;j<=y1;j++)box(x+int(floorf(x0+float(x1-x0)*(j-y0)/(y1-y0)+0.5f)),y+j,t,1,c);
  };
  for(;*s;++s)switch(*s){
    case 'a':H(a,w-a,0);break;
    case 'b':V(w-t,top,up);break;
    case 'c':V(w-t,low,bot);break;
    case 'd':H(a,w-a,h-t);break;
    case 'e':V(0,low,bot);break;
    case 'f':V(0,top,up);break;
    case 'G':H(a,(w>>1)+(both?1:0),mid);break;
    case 'g':H((w>>1)-(both?1:0),w-a,mid);break;
    case 'h':D(t,t,cx,mid);break;
    case 'i':V(cx,t,up);break;
    case 'j':D(w-2*t,t,cx,mid);break;
    case 'l':V(cx,low,h-t);break;
    case 'm':D(cx,mid+t,w-2*t,h-t-1);break;
    case 'V':D(0,mid,cx,h-1);D(w-t,mid,cx,h-1);break;
    case 'D':box(x,y,t,h,c);box(x,y,w-a,t,c);box(x,y+h-t,w-a,t,c);break;
  }
}
// Letters of 3 x 5 pixels for the small plates. Each number is one row, from the top.
inline void tiny(const char* s,int cx,int y,int c){
  static const char set[]="AMPONTHDYERUI";
  static const uint8_t rows[][5]={{2,5,7,5,5},{5,7,7,5,5},{7,5,7,4,4},{7,5,5,5,7},{6,5,5,5,5},{7,2,2,2,2},{5,5,7,5,5},
    {6,5,5,5,6},{5,5,7,2,2},{7,4,6,4,7},{6,5,6,5,5},{5,5,5,5,7},{7,2,2,2,7}};
  int x=cx-((int(strlen(s))*4-1)>>1);
  for(;*s;++s,x+=4)if(const char* at=strchr(set,*s))
    for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(rows[at-set][j]>>(2-i)&1)dot(x+i,y+j,c);
}
struct Value{char month[4],day[3],year[5],hour[3],minute[3];int pm;};
inline void fill(Value& v,int year,int month,int day,int hour,int minute,bool twelve){
  strcpy(v.month,months[unsigned(month)%12]);
  snprintf(v.day,sizeof v.day,"%02u",unsigned(day)%100);
  snprintf(v.year,sizeof v.year,"%04u",unsigned(year)%10000);
  snprintf(v.hour,sizeof v.hour,"%02u",unsigned(twelve?(hour+11)%12+1:hour)%100);
  snprintf(v.minute,sizeof v.minute,"%02u",unsigned(minute)%100);
  v.pm=twelve?hour>=12:-1;
}
// Sizes of one row: digit width and height, step, thickness, gaps and border
struct Size{int w,h,step,t,gap,colon,pad;};
inline void row(const Size& k,int y,const Value* v,bool twelve,int led,bool plates,bool blink){
  struct Group{const char* name;int count;const char* text;};
  const Group groups[6]={{"MONTH",3,v?v->month:""},{"DAY",2,v?v->day:""},{"YEAR",4,v?v->year:""},
                         {"",0,""},{"HOUR",2,v?v->hour:""},{"MIN",2,v?v->minute:""}};
  // The space after each group. The AM and PM lamps go away on the 24-hour clock.
  int wide[6],space[6],total=0;
  for(int i=0;i<6;i++){
    int n=groups[i].count;
    wide[i]=n?n*k.step-(k.step-k.w)+2*k.pad:twelve?11:0;
    space[i]=i==4?k.colon:i==5?0:i==3 && !twelve?0:i==2 && !twelve?k.gap+5:k.gap;
    total+=wide[i]+space[i];
  }
  int x=120-(total>>1),off=mix(window,led,30),lampOff=mix(window,led,50);
  for(int i=0;i<6;x+=wide[i]+space[i],i++){
    const Group& g=groups[i];
    if(!g.count){
      if(twelve)for(int j=0;j<2;j++){
        int yy=y+(k.h>>1)-10+j*11;
        tiny(j?"PM":"AM",x+5,yy,0xFFFF);
        box(x+3,yy+6,5,3,v && v->pm==j?led:lampOff);
      }
      continue;
    }
    box(x,y-2,wide[i],k.h+4,window);
    if(plates){box(x,y-10,wide[i],7,plate);tiny(g.name,x+(wide[i]>>1),y-9,0xFFFF);}
    for(int j=0;j<g.count;j++){
      int at=x+k.pad+j*k.step;
      glyph('8',at,y,k.w,k.h,k.t,off);
      if(v)glyph(g.text[j],at,y,k.w,k.h,k.t,led);
    }
    if(i==4){
      int cx=x+wide[i]+(k.colon>>1)-1;
      for(int j=1;j<3;j++)box(cx,y+k.h*j/3-1,3,3,blink && v?led:lampOff);
    }
  }
}
inline void name(const char* s,int y){
  if(!s[0])return;
  int w=int(strlen(s))*6+7;
  box(120-(w>>1),y,w,11,strip);
  label(120,y+2,s,1,0,stripInk);
}
}

void drawTimeCircuits(const Moment& t){
  using namespace tc;
  // Options: bit 0 hides the small plates, bit 1 turns the hourly time jump off
  bool plates=!(t.opt&1),jump=t.motion && !(t.opt&2);
  // Brushed metal: each row of pixels has its own shade, with a few short scratches
  for(int y=topY;y<topY+bandHeight;y++)box(0,y,240,1,mix(panelLo,panelHi,int(200-y*0.5f+noise(y)%50)));
  for(int i=0;i<60;i++)
    box(noise(i)%230,noise(i+99)%240,8+noise(i+7)%26,1,mix(panelLo,panelHi,60+noise(i+5)%190));
  for(int y=88;y<=151;y+=63){
    box(0,y,240,1,mix(panelLo,0,150));
    box(0,y+1,240,1,mix(panelHi,0xFFFF,40));
  }

  Value now,other;
  fill(now,t.year,t.month,t.day,t.hour,t.minute,t.twelve);
  int led=lime,ms=t.s*1000+t.ms;
  // The time jump: the lamps run through other dates, light up white, then settle
  if(jump && t.minute==0 && ms<1500){
    if(ms<1250){
      int k=ms/70;
      auto pick=[&](int i,int n){return int(noise(k*9+i)%n);};
      fill(now,pick(2,99)*100+pick(3,99),noise(k)%12,pick(1,31),pick(4,24),pick(5,60),false);
      now.pm=t.twelve?k&1:-1;
    }else led=0xFFFF;
  }
  const Size slim={9,20,11,2,3,8,1},main={11,28,13,3,4,9,2};
  bool blink=!(t.s&1);
  auto stored=[&](const char* text)->const Value*{
    Circuits::Stamp d;
    if(!Circuits::parse(text,d))return nullptr;
    fill(other,d.year,d.month-1,d.day,d.hour,d.minute,t.twelve);
    return &other;
  };
  row(slim,50,stored(circuits.to),t.twelve,red,plates,blink);name(circuits.names[0],74);
  row(main,104,&now,t.twelve,led,plates,blink);name(circuits.names[1],136);
  row(slim,167,stored(circuits.from),t.twelve,gold,plates,blink);name(circuits.names[2],191);
}
}

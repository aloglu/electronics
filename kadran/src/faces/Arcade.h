#pragma once
#include "../Paint.h"
namespace deck {

// Eight small games. Each one plays by itself and keeps the time.
namespace arcade {
struct Pal{int bg,ink,dim,y,r,c,p,g,o,b;bool real;};  // real: the race can use its own colors
const Pal pals[5]={
  {0,0xFFFF,rgb(58,60,84),rgb(255,222,0),rgb(255,52,56),rgb(60,222,255),rgb(255,150,220),rgb(70,224,92),rgb(255,152,40),rgb(40,70,255),true},
  {rgb(18,4,38),rgb(255,240,255),rgb(84,44,122),rgb(255,80,190),rgb(255,70,110),rgb(60,240,255),rgb(188,100,255),rgb(90,255,190),rgb(255,170,90),rgb(110,60,240),true},
  {rgb(176,192,92),rgb(22,46,28),rgb(140,160,76),rgb(22,46,28),rgb(46,80,42),rgb(70,104,50),rgb(92,124,58),rgb(46,80,42),rgb(92,124,58),rgb(70,104,50),false},
  {rgb(16,7,0),rgb(255,206,110),rgb(92,48,8),rgb(255,190,70),rgb(255,120,20),rgb(240,160,50),rgb(210,120,30),rgb(230,140,30),rgb(255,150,30),rgb(160,82,10),false},
  {rgb(255,236,244),rgb(74,38,96),rgb(236,196,218),rgb(255,170,20),rgb(240,70,110),rgb(30,170,210),rgb(206,96,214),rgb(50,184,130),rgb(255,126,70),rgb(124,110,240),true},
};
// Seven rows for each numeral. Bit 0 is the left pixel.
const uint8_t chunk[10][7]={
  {62,99,99,99,99,99,62},
  {12,14,12,12,12,12,63},
  {62,99,112,60,30,7,127},
  {126,48,24,60,96,99,62},
  {56,60,54,51,127,48,48},
  {63,3,63,96,96,99,62},
  {60,6,3,63,99,99,62},
  {127,99,48,24,12,12,12},
  {62,99,99,62,99,99,62},
  {62,99,99,126,96,48,30}};
// The way of the snake: one step of 8 pixels for each entry, x + 32 * y. It visits each free square once.
constexpr int trailLen=404;
const uint16_t trail[trailLen]={
  78,79,111,143,175,207,208,209,210,211,243,275,307,306,305,304,303,302,301,300,299,298,266,234,202,170,138,139,
  140,108,107,106,105,137,169,201,233,265,297,296,295,294,262,230,229,261,293,292,291,323,355,387,419,451,483,
  515,547,579,611,643,644,645,677,709,710,711,712,680,648,616,615,647,679,678,646,614,613,612,580,581,582,583,
  584,585,586,587,588,589,590,591,592,593,625,657,689,688,687,686,685,684,683,715,747,779,780,781,813,845,846,
  814,782,783,784,785,786,754,753,752,751,750,749,748,716,717,718,719,720,721,722,723,724,725,757,789,790,758,
  726,694,693,692,691,690,658,626,594,595,596,597,598,599,600,601,602,570,538,506,474,442,410,378,346,314,313,
  312,311,310,309,308,276,244,212,180,179,178,177,176,144,112,80,81,82,83,84,85,117,116,115,114,113,145,146,147,
  148,149,150,151,183,215,216,217,249,248,247,246,214,182,181,213,245,277,278,279,280,281,282,283,315,347,379,
  411,443,475,507,539,571,603,635,667,699,698,697,729,761,760,728,696,664,665,666,634,633,632,631,630,629,628,
  627,659,660,661,662,663,695,727,759,791,823,822,821,853,885,884,883,882,881,880,848,849,850,851,852,820,788,
  756,755,787,819,818,817,816,815,847,879,878,877,876,875,874,873,872,840,808,807,806,774,775,776,777,809,841,
  842,843,844,812,811,810,778,746,714,682,650,651,652,653,654,655,656,624,623,622,621,620,619,618,617,649,681,
  713,745,744,743,742,741,740,708,676,675,674,642,610,578,546,514,482,450,418,386,354,322,290,258,259,260,228,
  196,197,198,166,134,135,167,199,231,263,264,232,200,168,136,104,72,73,74,75,76,77,109,141,173,205,237,236,204,
  172,171,203,235,267,268,269,270,271,272,273,274,242,241,240,239,238,206,174,142,110};
// Twelve ways to fill a well of 12 x 5 squares with fifteen pieces.
// Each piece is its colour, then four squares as x + 16 * y.
const uint8_t wells[12][15][5]={
  {{6,32,48,64,65},{0,66,67,68,69},{5,39,55,70,71},{2,57,72,73,74},{0,27,43,59,75},{6,35,49,50,51},{6,19,20,36,52},{6,21,37,53,54},{0,8,24,40,56},{2,26,41,42,58},{4,0,16,17,33},{6,1,2,18,34},{3,7,22,23,38},{6,9,10,11,25},{0,3,4,5,6}},
  {{5,33,49,64,65},{1,50,51,66,67},{0,68,69,70,71},{0,72,73,74,75},{5,16,17,32,48},{6,20,36,52,53},{2,22,37,38,54},{6,23,39,55,56},{5,41,57,58,59},{1,18,19,34,35},{6,7,8,24,40},{4,9,25,26,42},{6,10,11,27,43},{2,4,5,6,21},{0,0,1,2,3}},
  {{0,64,65,66,67},{6,54,68,69,70},{5,40,56,71,72},{0,25,41,57,73},{5,43,59,74,75},{2,33,48,49,50},{2,19,34,35,51},{5,21,37,52,53},{5,23,24,39,55},{5,26,27,42,58},{2,0,16,17,32},{5,4,5,20,36},{5,6,7,22,38},{2,1,2,3,18},{0,8,9,10,11}},
  {{5,48,64,65,66},{0,19,35,51,67},{0,68,69,70,71},{6,58,72,73,74},{6,42,43,59,75},{4,16,32,33,49},{6,17,18,34,50},{2,37,52,53,54},{0,7,23,39,55},{1,40,41,56,57},{2,4,20,21,36},{6,5,6,22,38},{0,24,25,26,27},{0,0,1,2,3},{0,8,9,10,11}},
  {{1,48,49,64,65},{1,50,51,66,67},{2,53,68,69,70},{4,38,54,55,71},{6,40,56,72,73},{1,58,59,74,75},{2,35,36,37,52},{6,41,42,43,57},{1,16,17,32,33},{6,18,19,20,34},{5,21,22,23,39},{0,24,25,26,27},{0,0,1,2,3},{0,4,5,6,7},{0,8,9,10,11}},
  {{0,16,32,48,64},{1,49,50,65,66},{6,53,67,68,69},{0,70,71,72,73},{0,26,42,58,74},{0,27,43,59,75},{4,36,37,51,52},{5,38,54,55,56},{4,24,40,41,57},{2,18,33,34,35},{5,7,8,23,39},{2,0,1,2,17},{5,3,19,20,21},{5,4,5,6,22},{6,9,10,11,25}},
  {{2,49,64,65,66},{0,19,35,51,67},{2,53,68,69,70},{4,38,54,55,71},{1,56,57,72,73},{0,26,42,58,74},{0,27,43,59,75},{2,16,32,33,48},{6,17,18,34,50},{0,4,20,36,52},{2,5,21,22,37},{5,23,39,40,41},{5,6,7,8,24},{6,9,10,11,25},{0,0,1,2,3}},
  {{0,64,65,66,67},{2,53,68,69,70},{2,56,71,72,73},{1,58,59,74,75},{5,17,33,48,49},{6,36,50,51,52},{5,23,39,54,55},{2,40,41,42,57},{5,0,1,16,32},{4,19,20,34,35},{1,21,22,37,38},{2,11,26,27,43},{6,2,3,4,18},{4,9,10,24,25},{0,5,6,7,8}},
  {{5,48,64,65,66},{5,51,67,68,69},{4,37,53,54,70},{0,23,39,55,71},{2,57,72,73,74},{0,27,43,59,75},{4,16,32,33,49},{6,17,18,34,50},{4,19,35,36,52},{2,24,40,41,56},{6,25,26,42,58},{5,20,21,22,38},{0,0,1,2,3},{0,4,5,6,7},{0,8,9,10,11}},
  {{1,48,49,64,65},{5,50,66,67,68},{2,54,69,70,71},{6,40,56,72,73},{0,26,42,58,74},{0,27,43,59,75},{6,19,35,51,52},{4,20,36,37,53},{2,23,38,39,55},{6,24,25,41,57},{6,18,32,33,34},{1,0,1,16,17},{4,6,7,21,22},{0,2,3,4,5},{0,8,9,10,11}},
  {{5,33,49,64,65},{6,52,66,67,68},{1,53,54,69,70},{5,40,56,71,72},{1,57,58,73,74},{6,42,43,59,75},{0,0,16,32,48},{6,18,34,50,51},{4,22,38,39,55},{5,19,35,36,37},{2,9,24,25,41},{6,1,2,3,17},{1,4,5,20,21},{2,6,7,8,23},{1,10,11,26,27}},
  {{6,32,48,64,65},{5,35,51,66,67},{5,37,53,68,69},{6,56,70,71,72},{1,57,58,73,74},{6,42,43,59,75},{5,18,34,49,50},{5,20,21,36,52},{1,38,39,54,55},{4,0,16,17,33},{4,7,23,24,40},{6,25,26,27,41},{5,1,2,3,19},{5,4,5,6,22},{0,8,9,10,11}}};

struct Point{float x,y;};
inline Point at(float turn,float r){return {119.5f+r*sinf(turn*tau),119.5f-r*cosf(turn*tau)};}
inline float unit(float v){return fminf(1,fmaxf(0,v));}
inline float wrap(float a,float n){float v=fmodf(a,n);return v<0?v+n:v;}
// A box with float corners. The edges are cut to whole pixels.
inline void fbox(float x,float y,float w,float h,int c){
  int x0=int(x),y0=int(y);
  box(x0,y0,int(x+w)-x0,int(y+h)-y0,c);
}
// A disc with smooth edges. test(dx,dy) can cut a part away.
template<class F> void blob(float cx,float cy,float r,int c,F test){
  for(int y=hi(topY,int(floorf(cy-r-1)));y<=lo(topY+bandHeight-1,int(floorf(cy+r+1)));y++)
    for(int x=hi(0,int(floorf(cx-r-1)));x<=lo(239,int(floorf(cx+r+1)));x++){
      float dx=x-cx,dy=y-cy,d2=dx*dx+dy*dy;
      if(d2<(r+0.5f)*(r+0.5f) && test(dx,dy))tint(x,y,c,int((r+0.5f-sqrtf(d2))*255));
    }
}
inline void blob(float cx,float cy,float r,int c){blob(cx,cy,r,c,[](float,float){return true;});}
inline void circle(float r,float w,int c){
  float out=r+w/2+0.5f,in=r-w/2-0.5f;
  for(int y=topY;y<topY+bandHeight;y++)for(int x=0;x<240;x++){
    float d2=(x-119.5f)*(x-119.5f)+(y-119.5f)*(y-119.5f);
    if(d2<out*out && d2>in*in)tint(x,y,c,int((w/2+0.5f-fabsf(sqrtf(d2)-r))*255));
  }
}
// A picture made of text. colour(letter) gives the colour. Dots are empty.
template<class F> void sprite(const char* const* rows,int count,float x,float y,int k,F colour){
  int left=int(floorf(x+0.5f)),top=int(floorf(y+0.5f));
  for(int j=0;j<count;j++)for(int i=0;rows[j][i];i++)
    if(rows[j][i]!='.')box(left+i*k,top+j*k,k,k,colour(rows[j][i]));
}
inline void numeral(int x,int y,char ch,int k,int c){
  for(int j=0;j<7;j++)for(int i=0;i<7;i++)if(chunk[ch-'0'][j]>>i&1)box(x+i*k,y+j*k,k,k,c);
}

struct Scene {
  const Moment& t;
  const Pal& c;
  float s;             // seconds into the minute
  const char* was;     // the time one minute ago
  char day[14];
  Scene(const Moment& m,const Pal& p):t(m),c(p),s(m.seconds()),was(m.previous){
    // With motion off there is one picture each second, so skip the moves at the start
    if(!t.motion){s=fmaxf(s,1.45f);was=t.hm;}
    t.dateLine(day);
  }

  // The time in square pixels. A changed numeral breaks into pieces before the new one appears.
  void score(int k,int y,int col,int shadow=-1)const{
    int w=7*k,g=hi(2,k);
    const int X[4]={120-2*w-g-2*k,120-w-2*k,120+2*k,120+2*k+w+g};
    for(int i=0;i<4;i++){
      int d=i+(i>1);
      bool same=t.hm[d]==was[d];
      if(!same && s<0.9f)for(int b=0;b<7;b++)for(int a=0;a<7;a++)if(chunk[was[d]-'0'][b]>>a&1){
        unsigned h=noise(a*9+b+i*70);
        float an=h%628/100.f,v=12+h%40,size=k*(1-s*0.7f)+1;
        fbox(X[i]+a*k+cosf(an)*v*s*1.6f,y+b*k+sinf(an)*v*s*1.6f+s*s*50,size,size,h>>6&1?col:c.o);
      }
      if(same || (s>0.7f && (s>1.3f || (int(s*12)&1)))){
        if(shadow>=0)numeral(X[i]+2,y+2,t.hm[d],k,shadow);
        numeral(X[i],y,t.hm[d],k,col);
      }
    }
    for(int q=2;q<=4;q+=2)fbox(120-k,y+q*k,k*1.5f,k,col);
  }

  // The hero eats one dot each second. The ghosts turn blue after each large dot.
  void maze()const{
    int wall=s<1.2f && (int(s*8)&1)?c.ink:c.b;
    circle(116,2,wall);circle(89,2,wall);circle(84,1.4f,wall);
    for(int i=0;i<60;i++)if(i>s-0.35f){
      Point q=at(i/60.f,102.5f);
      bool big=i%15==0;
      if(!big || !t.motion || t.ms<600)blob(q.x,q.y,big?4:1.5f,big?c.y:c.o);
    }
    float fr=fmodf(s,15);
    bool scared=s>1 && fr<5;
    const int coats[4]={c.r,c.p,c.c,c.o};
    for(int i=0;i<4;i++){
      float lag=4.2f+i*2.9f+(scared?sinf(fr/5*tau/2)*3.2f:0);
      if(s<lag*0.5f)continue;
      float u=(s-lag)/60;
      Point q=at(u,102.5f);
      int body=scared?(fr>3.6f && (int(fr*5)&1)?c.ink:c.b):coats[i];
      int left=int(floorf(q.x-7+0.5f)),f=int(s*5)&1;
      blob(q.x,q.y-1,7,body,[](float,float b){return b<=0.5f;});
      box(left,int(floorf(q.y-1+0.5f)),15,5,body);
      for(int k=0;k<4;k++)box(left+k*4+f,int(floorf(q.y+4+0.5f)),2,3,body);
      float ex=cosf(u*tau)*1.4f,ey=sinf(u*tau)*1.4f;
      for(int e=-3;e<=3;e+=6){
        if(!scared)blob(q.x+e,q.y-2,2.4f,0xFFFF);
        blob(q.x+e+(scared?0:ex),q.y-2+(scared?0:ey),1.1f,scared?c.y:rgb(20,30,120));
      }
    }
    Point h=at(s/60,102.5f);
    float ca=cosf(s/60*tau),sa=sinf(s/60*tau),gape=0.12f+0.62f*fabsf(sinf(s*9.4f));
    blob(h.x,h.y,8.4f,c.y,[&](float a,float b){
      float f=a*ca+b*sa,q=fabsf(b*ca-a*sa);
      return !(f>-1 && q<f*gape+0.3f);
    });
    score(4,94,c.ink);label(120,138,day,1,1,c.c);
    // Bonus fruit
    blob(113,160,4,c.r);blob(123,162,4,c.r);line(113,157,122,149,c.g);line(123,158,122,149,c.g);
  }

  // The cannon hits one of twenty invaders each three seconds
  static float march(float u){int n=int(floorf(u*2))%20;if(n<0)n+=20;return (n<10?n:20-n)*3-15;}
  static float hit(int k){return k*3+2.6f;}
  static Point invader(int i,float u){
    int row=i/7,n=row==2?6:7;
    return {120+(i%7-(n-1)/2.f)*23+march(u),37.f+row*17};
  }
  void invaders()const{
    static const char* const shape[2][2][8]={
      {{"..#...#..","...###...","..#####..",".##.#.##.","#########","#.#####.#","#.#...#.#","...#.#..."},
       {"..#...#..","#..###..#","#.#####.#","###.#.###","#########",".#######.","..#...#..",".#.....#."}},
      {{"...###...",".#######.","#########","##..#..##","#########","..##.##..",".##.#.##.","##.....##"},
       {"...###...",".#######.","#########","##..#..##","#########","...#.#...","..#.#.#..","...#.#..."}}};
    for(int i=0;i<50;i++)dot(noise(i)%240,noise(i+99)%190,c.dim);
    float drop=s<1.4f?floorf((s-1.4f)*60+0.5f):0;
    // The lowest row goes first, in a different order each minute
    int order[20];
    auto key=[&](int i){return noise(i+t.minute*20);};
    for(int i=0;i<20;i++){
      int at=i;
      for(;at>0 && (order[at-1]/7<i/7 || (order[at-1]/7==i/7 && key(order[at-1])>key(i)));at--)order[at]=order[at-1];
      order[at]=i;
    }
    auto aim=[&](int k){k=clamp(k,0,19);return invader(order[k],hit(k)).x;};
    const int coats[3]={c.p,c.c,c.g};
    for(int k=0;k<20;k++){
      int i=order[k];
      if(s>hit(k)+0.35f)continue;
      if(s>hit(k)){
        Point b=invader(i,hit(k));
        float f=4+(s-hit(k))*22;
        for(int a=0;a<8;a++){float x=cosf(a*tau/8),y=sinf(a*tau/8);seg(b.x+x*f,b.y+y*f,b.x+x*(f+3),b.y+y*(f+3),0.8f,c.o);}
        continue;
      }
      Point q=invader(i,s);
      sprite(shape[i/7&1][int(s*2)&1],8,q.x-9,q.y-8+drop,2,[&](char){return coats[i/7];});
    }
    int k=clamp(int(floorf((s+1.1f)/3)),0,19);
    float from=k?aim(k-1):120,u=unit((s-(hit(k)-2.5f))/1.5f),cx=from+(aim(k)-from)*(u*u*(3-2*u));
    for(int q=0;q<20;q++){
      float a=(hit(q)-s)/0.7f;
      if(a>0 && a<1){float y=invader(order[q],hit(q)).y;fbox(aim(q)-1,y+(186-y)*a,3,9,c.y);}
    }
    float bomb=fmodf(s,4)/1.5f;
    if(bomb<1 && s>2){
      int x=50+noise(t.minute*60+int(s/4))%140;
      for(int j=0;j<4;j++)fbox(x+(j&1)*2,84+bomb*105+j*2,2,2,c.r);
    }
    static const char* const saucer[5]={"....#####....","..#########..",".##.##.##.##.","#############","..##.....##.."};
    float ux=(fmodf(s,30)-12)*34-40;
    if(ux>-30 && ux<260)sprite(saucer,5,ux,14,2,[&](char){return c.r;});
    score(5,106,c.ink,c.bg);
    static const char* const cannon[5]={"......#......",".....###.....",".###########.","#############","#############"};
    sprite(cannon,5,cx-13,186,2,[&](char){return c.g;});
    box(40,199,160,2,c.g);label(120,207,day,1,1,c.c);
  }

  // One piece lands each four seconds. Fifteen pieces fill the well, and then it clears.
  static void brick(int x,int y,int col){
    box(x,y,9,9,col);
    int light=mix(col,0xFFFF,120);
    box(x,y,9,2,light);box(x,y,2,9,light);box(x+2,y+7,7,2,mix(col,0,90));
  }
  void blocks()const{
    const int coats[7]={c.r,c.o,c.y,c.g,c.c,c.b,c.p},x0=60,floor=208;
    box(x0-3,20,2,floor-18,c.dim);box(x0+121,20,2,floor-18,c.dim);box(x0-3,floor,126,2,c.dim);
    for(int i=1;i<12;i++)for(int y=24;y<floor;y+=10)dot(x0+i*10-1,y,c.dim);
    int n=int(s/4);
    float u=fmodf(s,4),land=2.8f;
    for(int i=0;i<=n && i<15;i++){
      const uint8_t* piece=wells[(t.minute+t.hour*60)%12][i];
      int up=i==n && u<land?int(ceilf((land-u)*8))*10:0;
      bool flash=(i==n && u>land && u<land+0.12f) || (s>59.2f && (int(s*10)&1));
      for(int q=1;q<5;q++){
        int y=floor-(5-(piece[q]>>4))*10-up;
        if(y>0)brick(x0+(piece[q]&15)*10,y,flash?c.ink:coats[piece[0]]);
      }
    }
    // Each numeral is made of blocks. New ones fall into place.
    static const char* const shape[10]={"111101101101111","010110010010111","111001111100111","111001111001111",
      "101101111001001","111100111001111","111100111101111","111001010010010","111101111101111","111101111001111"};
    static const int X[4]={44,79,127,162};
    const int ty=78,inks[4]={c.c,c.g,c.y,c.o};
    box(38,ty-6,164,61,c.bg);box(38,ty-6,164,1,c.dim);box(38,ty+55,164,1,c.dim);
    for(int i=0;i<4;i++){
      int d=i+(i>1);
      bool changing=t.hm[d]!=was[d] && s<2.2f,old=changing && s<0.5f;
      if(old && !(int(s*12)&1))continue;
      if(changing && s==0.5f)continue;
      const char* cells=shape[(old?was[d]:t.hm[d])-'0'];
      for(int q=0;q<15;q++)if(cells[q]=='1'){
        int x=X[i]+q%3*11,y=ty+q/3*10;
        if(changing && !old){
          float f=unit((s-0.5f-(4-q/3)*0.24f-q%3*0.05f)/0.35f);
          if(f<=0)continue;
          y=int(floorf(y-(1-f)*100+0.5f));
        }
        brick(x,y,old?c.ink:inks[i]);
      }
    }
    brick(116,ty+12,c.ink);brick(116,ty+32,c.ink);
    box(x0,46,120,13,c.bg);label(120,49,day,1,2,c.ink);
  }

  // The snake visits each free square once a minute. It grows with each apple, then starts again.
  static Point square(int i){int q=trail[(i%trailLen+trailLen)%trailLen];return {float((q&31)*8+4),float((q>>5)*8+4)};}
  void snake()const{
    int tile=mix(c.bg,c.dim,70);
    for(int i=0;i<trailLen;i++){int x=trail[i]&31,y=trail[i]>>5;if((x+y)&1)box(x*8,y*8,8,8,tile);}
    float pos=s/60*trailLen;
    int head=int(pos),len=s<1?int(floorf(72*(1-s)+10.5f)):10+int(s/5)*6;
    float part=pos-head,bob=sinf(s*5)*0.6f,bulge=fmodf(s,5)*14;
    Point apple=square(int((int(s/5)*5+5)/60.f*trailLen));
    blob(apple.x,apple.y+bob,4.2f,c.r);fbox(apple.x,apple.y-7+bob,2,3,c.g);
    blob(apple.x-1.5f,apple.y-1.5f+bob,1,0xFFFF);
    int dark=mix(c.g,c.bg,50);
    for(int i=len;i>=1;i--){
      Point a=square(head-i),b=square(head-i+1);
      float e=i==len?part:0;
      float r=(i<4?2.9f:2.6f)+(s>5 && fabsf(i-bulge)<1.5f?1.3f:0)-(i>len-4?(i-len+4)*0.35f:0);
      seg(a.x+(b.x-a.x)*e,a.y+(b.y-a.y)*e,b.x,b.y,r,(i>>2)&1?c.g:dark);
    }
    Point a=square(head),b=square(head+1);
    float x=a.x+(b.x-a.x)*part,y=a.y+(b.y-a.y)*part,dx=(b.x-a.x)/8,dy=(b.y-a.y)/8;
    if(int(s*2)%4==0)seg(x+dx*5,y+dy*5,x+dx*9,y+dy*9,0.6f,c.r);
    seg(a.x,a.y,x,y,3,c.g);blob(x,y,4.6f,c.g);
    for(int e=-1;e<=1;e+=2){
      blob(x+dx-dy*2.4f*e,y+dy+dx*2.4f*e,1.6f,0xFFFF);
      blob(x+dx*1.8f-dy*2.4f*e,y+dy*1.8f+dx*2.4f*e,0.8f,0);
    }
    score(5,88,c.ink);label(120,133,day,1,1,c.c);
  }

  // The ball breaks one brick each second. The thin outer ring shows the minutes.
  void bricks()const{
    const int row[6]={c.r,c.o,c.y,c.g,c.c,c.p};
    float show=s<1?s*60:60;
    for(int y=topY;y<topY+bandHeight;y++)for(int x=0;x<240;x++){
      float dx=x-119.5f,dy=y-119.5f,d2=dx*dx+dy*dy;
      bool outer=d2>=113*113 && d2<117*117;
      if(!outer && (d2<96*96 || d2>=110*110))continue;
      float d=sqrtf(d2),b=wrap(atan2f(dx,-dy)/tau+1,1)*60;
      int i=lo(59,int(b));
      float edge=fminf(b-i,1-b+i)*tau/60*d;
      if(outer){if(edge>0.8f)dot(x,y,i<t.minute?c.ink:c.dim);continue;}
      if(edge>0.9f && s-i-0.5f<0 && i<show){
        int col=row[i/10];
        dot(x,y,d>108 || (b-i)*tau/60*d<2.2f?mix(col,0xFFFF,100):d<98?mix(col,0,70):col);
      }
    }
    // The ball meets a brick at each half second and the paddle at each full second.
    // Both follow the second hand, so they never have to jump back.
    auto ball=[](float v){float q=v-floorf(v);return at(v/60,80.5f+12.5f*(1-fabsf(2*q-1)));};
    for(int i=6;i>0;i--){Point q=ball(s-i*0.045f);blob(q.x,q.y,2.7f-i*0.3f,mix(c.ink,c.bg,70+i*28));}
    Point q=ball(s);
    blob(q.x,q.y,3,c.ink);
    float f=s-floorf(s),r=75.5f-2.2f*expf(-f*9)*fminf(1,f*30),half=0.036f;
    Point e=at(s/60-half,r);
    for(int i=1;i<=8;i++){Point z=at(s/60-half+i*half/4,r);seg(e.x,e.y,z.x,z.y,2,i==1 || i==8?c.r:c.c);e=z;}
    // Pieces fly from the brick that just broke
    int k=int(floorf(s-0.5f));
    float u=s-0.5f-k;
    if(k>=0 && u<0.6f){
      Point p=at((k+0.5f)/60,103);
      for(int i=0;i<7;i++){
        unsigned h=noise(k*9+i);
        float w=h%628/100.f,v=(10+h%14)*u;
        fbox(p.x+cosf(w)*v,p.y+sinf(w)*v,3-u*3,3-u*3,row[k/10]);
      }
    }
    score(4,98,c.ink);label(120,138,day,1,1,c.c);
  }

  // The score is the time. The last ball of the minute is missed, and the score changes.
  static constexpr int leftX=26,rightX=213;
  int side(int k)const{return (k&1)==(t.minute==59?1:0)?rightX:leftX;}
  int hitY(int k)const{return 98+noise(t.minute*37+k+t.hour*999)%66;}
  static float bounce(float a,float b,float v,int how){
    if(!how)return a+(b-a)*v;
    float m=how==1?92:178,total=fabsf(m-a)+fabsf(m-b),f=fabsf(m-a)/(total>0?total:1);
    return v<f?a+(m-a)*v/f:m+(b-m)*(v-f)/(1-f);
  }
  float paddle(int which)const{
    int a=0,last=hitY(30),miss=last>130?last-38:last+38;
    for(int i=0;i<31;i++)if(side(i)==which && i*2-1<=s)a=i;
    if(a>=30)return miss;
    float from=a?hitY(a):135,to=a+2>=30 && which==side(30)?miss:hitY(a+2);
    float v=unit((s-(a?a*2-1:-1)-0.5f)/2.6f);
    return from+(to-from)*(v*v*(3-2*v));
  }
  void tennis()const{
    for(int y=22;y<222;y+=12)box(119,y,3,6,c.dim);
    for(int i=0;i<2;i++){
      const char *now=t.hm+i*3,*old=was+i*3;
      if(strncmp(now,old,2) && s<1.2f && (int(s*7)&1))continue;
      numeral(i?133:32,52,now[0],5,c.ink);numeral(i?173:72,52,now[1],5,c.ink);
    }
    int k=int((s+1)/2),how=noise(k+t.minute*7)%3;
    float u=(s+1)/2-k,x,y;
    if(k==0){
      float v=unit((s-0.3f)/0.7f);
      x=120+(side(1)-120)*v;y=135+(hitY(1)-135)*v;
    }else if(k==30){
      x=side(30)+(side(30)>120?1:-1)*u*60;y=hitY(30)+(noise(t.minute)&1?1:-1)*u*24;
    }else{
      x=side(k)+(side(k+1)-side(k))*u;y=bounce(hitY(k),hitY(k+1),u,how);
    }
    fbox(leftX-9,paddle(leftX)-13,5,27,c.c);fbox(rightX+5,paddle(rightX)-13,5,27,c.p);
    if(k && k<30)for(int i=3;i>0;i--){
      float z=fmaxf(0,u-i*0.02f);
      fbox(side(k)+(side(k+1)-side(k))*z-2,bounce(hitY(k),hitY(k+1),z,how)-2,5,5,mix(c.y,c.bg,70+i*50));
    }
    fbox(x-3,y-3,7,7,c.y);label(120,198,day,1,1,c.c);
  }

  // A road race. The sky follows the hour, and each minute ends under the finish gate.
  static float curve(float u){return sinf(u/7)*0.9f+sinf(u/3.1f)*0.35f;}
  void racer()const{
    const int hz=122;
    float run=t.minute*60+s,hour=t.hour+t.minute/60.f,bend=curve(run);
    bool dark=hour<6 || hour>=20,dusk=!dark && (hour<8 || hour>=17),real=c.real;
    auto pick=[&](int n,int d,int day){return dark?n:d?dusk?d:day:day;};
    int top=real?pick(rgb(10,10,44),rgb(74,34,120),rgb(50,130,230)):c.bg;
    int low=real?pick(rgb(70,40,130),rgb(255,130,90),rgb(170,224,250)):mix(c.bg,c.dim,140);
    for(int y=topY;y<lo(hz,topY+bandHeight);y++)box(0,y,240,1,mix(top,low,int(float(y)/hz*y/hz*255)));
    if(dark)for(int i=0;i<40;i++)dot(noise(i)%240,noise(i+50)%100,real?0xFFFF:c.ink);
    float sx=120-bend*12+(dusk?0:66);
    int sun=real?pick(rgb(240,240,220),rgb(255,214,90),rgb(255,244,170)):c.o;
    blob(sx,dusk?hz-8:46,dusk?26:11,sun,[&](float,float b){return !dusk || b<0 || int(b+60)%5>1;});
    int hills=real?pick(rgb(26,18,62),rgb(110,44,104),rgb(64,130,120)):c.p;
    if(topY<hz)for(int x=0;x<240;x++){
      float q=x+bend*34+400,h=9+7*sinf(q/17)+5*sinf(q/7.3f);
      fbox(x,hz-h,1,h,hills);
    }
    const int grass[2]={real?pick(rgb(14,50,50),0,rgb(50,150,70)):mix(c.bg,c.dim,120),
                        real?pick(rgb(18,62,58),0,rgb(66,172,80)):mix(c.bg,c.dim,200)};
    const int road[2]={real?pick(rgb(44,44,60),0,rgb(96,98,108)):mix(c.bg,c.ink,50),
                       real?pick(rgb(50,50,68),0,rgb(104,106,116)):mix(c.bg,c.ink,62)};
    auto middle=[&](float q){return 120+bend*(1-q)*(1-q)*56;};
    for(int y=hi(hz,topY);y<topY+bandHeight;y++){
      float q=(y-hz+1)/118.f,z=1/q,m=middle(q),w=8+q*120,e=fmaxf(1,q*11);
      int part=int((z*5+run*16)/5)&1;
      box(0,y,240,1,grass[part]);
      fbox(m-w-e,y,2*(w+e),1,part?c.ink:c.r);fbox(m-w,y,2*w,1,road[part]);
      if(part)for(int l=-1;l<=1;l+=2)fbox(m+l*w/3-fmaxf(0.5f,q*2.5f),y,fmaxf(1,q*5),1,real?0xFFFF:c.ink);
    }
    // Things beside the road. The farthest one is first.
    enum {Gate=7,Right,Left};
    struct Item{float z;int what;} items[10];
    int count=0;
    auto add=[&](float z,int what){
      int at=count++;
      for(;at>0 && items[at-1].z<z;at--)items[at]=items[at-1];
      items[at]={z,what};
    };
    for(int i=0;i<7;i++)add(wrap(i*4-run*5.2f,28)+0.75f,i);
    float gate=(60-s)*3+0.7f;
    if(gate<26)add(gate,Gate);
    for(int i=0;i<2;i++)add(24.8f-fmodf(run*(2.2f+i)+i*13,24),i?Left:Right);
    for(int n=0;n<count;n++){
      float q=1/items[n].z,m=middle(q),y=hz+q*118,w=8+q*120;
      int what=items[n].what;
      if(q>1.3f)continue;
      if(what<Gate){
        int sd=what&1?1:-1;
        float x=m+sd*(w*1.28f+6*q),h=q*88,r=fmaxf(0.6f,q*3),tx=x+sd*h*0.06f,L=h*0.36f;
        int leaf=real?pick(rgb(20,92,70),0,rgb(30,130,60)):c.g;
        seg(x,y,tx,y-h,r,real?rgb(120,74,40):c.p);
        for(int a=0;a<6;a++){
          float an=-2.9f+a*0.54f;
          seg(tx,y-h,tx+cosf(an)*L,y-h+sinf(an)*L*0.6f+L*0.35f,r,leaf);
        }
      }else if(what==Gate){
        float h=q*92,b=fmaxf(2,q*18);
        for(int sd=-1;sd<=1;sd+=2)fbox(m+sd*w*1.12f-q*3,y-h,fmaxf(1,q*6),h,c.ink);
        for(int i=0;i<16;i++)for(int j=0;j<2;j++)
          fbox(m-w*1.12f+i*w*0.14f,y-h+j*b/2,w*0.14f+1,b/2+1,(i+j)&1?c.ink:real?0:c.bg);
      }else{
        float x=m+(what==Left?-1:1)*w*0.62f,k=q*2.2f;
        int col=what==Left?c.y:c.c;
        fbox(x-9*k,y-8*k,18*k,7*k,col);fbox(x-6*k,y-12*k,12*k,4*k,mix(col,0,110));
        fbox(x-8*k,y-2*k,4*k,2*k,0);fbox(x+4*k,y-2*k,4*k,2*k,0);
        fbox(x-8*k,y-6*k,3*k,2*k,c.r);fbox(x+5*k,y-6*k,3*k,2*k,c.r);
      }
    }
    static const char* const car[9]={"....########....","...#wwwwwwww#...","..#wwwwwwwwww#..",".##############.",
      "################","#yy####kk####yy#","################","#kk##########kk#",".kkk........kkk."};
    float px=120-sinf(run/7+0.4f)*13;
    fbox(px-22,205,46,3,mix(road[0],0,120));
    sprite(car,9,px-24,180+(int(run*13)&1),3,[&](char ch){
      return ch=='#'?c.r:ch=='y'?c.y:ch=='w'?(real?int(rgb(60,70,110)):c.bg):real?int(rgb(12,12,16)):c.bg;
    });
    int inkc=real?0xFFFF:c.ink,shade=real?int(rgb(20,14,50)):c.bg;
    label(121,41,day,1,2,shade);label(120,40,day,1,2,inkc);
    score(5,56,inkc,shade);
  }

  // Drawn with bright lines. The ship goes around the time once a minute and clears the rocks.
  static void rock(float x,float y,float r,int seed,float spin,int col,int n=9){
    Point a={0,0};
    for(int i=0;i<=n;i++){
      float w=i%n*tau/n+spin,k=r*(0.72f+noise(seed*13+i%n)%40/100.f);
      Point b={x+cosf(w)*k,y+sinf(w)*k};
      if(i)seg(a.x,a.y,b.x,b.y,0.6f,col);
      a=b;
    }
  }
  void vector(char ch,int x,int y,int col,float apart)const{
    // Pairs of x and y in half steps. The first number is how many points there are.
    static const uint8_t lines[10][17]={{5,0,0,2,0,2,2,0,2,0,0},{2,1,0,1,2},{6,0,0,2,0,2,1,0,1,0,2,2,2},
      {7,0,0,2,0,2,2,0,2,2,2,2,1,0,1},{5,0,0,0,1,2,1,2,0,2,2},{6,2,0,0,0,0,1,2,1,2,2,0,2},
      {6,2,0,0,0,0,2,2,2,2,1,0,1},{3,0,0,2,0,2,2},{7,0,0,2,0,2,2,0,2,0,0,0,1,2,1},{5,2,2,2,0,0,0,0,1,2,1}};
    const uint8_t* v=lines[ch-'0'];
    for(int pass=0;pass<2;pass++)for(int i=0;i<v[0]-1;i++){
      const uint8_t* p=v+1+i*2;
      float w=noise(i*2+x)%628/100.f,ox=x+cosf(w)*apart,oy=y+sinf(w)*apart;
      seg(ox+p[0]*13.5f,oy+p[1]*24,ox+p[2]*13.5f,oy+p[3]*24,pass?1.1f:2.6f,mix(col,c.bg,pass?0:170));
    }
  }
  void rocks()const{
    for(int i=0;i<46;i++)dot(noise(i+3)%240,noise(i+77)%240,(noise(i)+int(s*2))%9?c.dim:c.ink);
    float run=t.minute*60+s;
    for(int i=0;i<5;i++){
      float v=5+i*2,a=i*2.1f;
      rock(wrap(i*67+run*v*cosf(a),290)-25,wrap(i*91+run*v*sinf(a),290)-25,
           8+i*2.4f,i+3,run*0.2f*(i&1?1:-1),mix(c.p,c.bg,110));
    }
    // A rock comes in each four seconds, and the ship breaks it
    int n=int(s/4);
    float u=fmodf(s,4),turn=(n*4+2.05f)/60,an=turn*tau;
    Point q=at(turn,109);
    if(u<2.4f){
      float f=(2.4f-u)*15;
      rock(q.x+sinf(an+0.5f)*f,q.y-cosf(an+0.5f)*f,11,n+t.minute*15,s*0.8f,c.ink);
    }else{
      float f=u-2.4f;
      if(f<1.3f)for(int i=0;i<3;i++){
        float w=an+(i-1)*1.2f;
        rock(q.x+sinf(w)*f*26,q.y-cosf(w)*f*26,5,n+i*5,s*2,mix(c.ink,c.bg,int(f*190)),7);
      }
      if(f<0.5f)for(int i=0;i<10;i++)blob(q.x+cosf(i*tau/10)*f*46,q.y+sinf(i*tau/10)*f*46,0.7f,c.o);
    }
    float fire=u-2.05f;
    if(fire>0 && fire<0.35f){Point b=at(turn,92+fire/0.35f*12);blob(b.x,b.y,1.5f,c.y);}
    Point ship=at(s/60,84);
    float ca=cosf(s/60*tau),sa=sinf(s/60*tau);
    auto stroke=[&](float f0,float r0,float f1,float r1,float w,int col){
      seg(ship.x+sa*f0+ca*r0,ship.y-ca*f0+sa*r0,ship.x+sa*f1+ca*r1,ship.y-ca*f1+sa*r1,w,col);
    };
    stroke(10,0,-6,6,0.8f,c.c);stroke(-6,6,-3,0,0.8f,c.c);stroke(-3,0,-6,-6,0.8f,c.c);stroke(-6,-6,10,0,0.8f,c.c);
    if(int(s*14)&1){stroke(-5,2,-11,0,0.6f,c.o);stroke(-5,-2,-11,0,0.6f,c.o);}
    static const int X[4]={44,83,130,169};
    for(int i=0;i<4;i++){
      int d=i+(i>1);
      bool changed=was[d]!=t.hm[d];
      if(changed && s<1)vector(was[d],X[i],92,mix(c.ink,c.bg,int(s*250)),s*34);
      if(!changed || s>0.8f)vector(t.hm[d],X[i],92,changed && s<1.4f?mix(c.bg,c.ink,int((s-0.8f)*420)):c.ink,0);
    }
    blob(120,108,2.2f,c.ink);blob(120,124,2.2f,c.ink);label(120,148,day,1,1,c.c);
  }
};
}

void drawArcade(const Moment& t){
  using namespace arcade;
  // Options: 0 to 7 is one game and 8 changes the game every five minutes. Add 9 for the old screen.
  const Pal& c=pals[t.theme%5];
  int game=t.opt%9;
  if(game==8)game=(t.hour*12+t.minute/5)*5%8;
  box(0,topY,240,bandHeight,c.bg);
  Scene scene(t,c);
  switch(game){
    case 0:scene.maze();break;
    case 1:scene.invaders();break;
    case 2:scene.blocks();break;
    case 3:scene.snake();break;
    case 4:scene.bricks();break;
    case 5:scene.tennis();break;
    case 6:scene.racer();break;
    default:scene.rocks();
  }
  // The old screen: each third row is darker
  if(t.opt/9&1)for(int y=(topY+2)/3*3;y<topY+bandHeight;y+=3)for(int x=0;x<240;x++)tint(x,y,0,70);
}
}

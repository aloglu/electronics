#pragma once
#include "Smooth.h"
namespace deck {

// Falling code writes the time. The digits are windows where the code stays lit.
// 5x7 characters, one byte for each row. Most are katakana, and the last three are 0, 2 and 7.
const uint8_t kana[][7]={
  {31,1,5,6,4,4,8},{1,2,4,12,20,4,4},{4,31,17,1,1,2,4},{0,31,4,4,4,4,31},{2,31,2,6,10,18,2},
  {8,31,9,9,9,9,18},{4,31,4,31,4,4,4},{0,15,9,17,1,2,12},{8,15,18,2,2,2,4},{0,31,1,1,1,1,31},
  {10,31,10,10,2,4,8},{0,24,1,25,1,2,28},{0,31,1,2,4,10,17},{8,31,9,10,8,8,7},{0,17,17,9,1,2,12},
  {0,15,9,21,3,2,12},{2,28,4,31,4,4,8},{0,21,21,21,1,2,4},{14,0,31,4,4,4,8},{8,8,8,12,10,8,8},
  {4,4,31,4,4,8,16},{0,14,0,0,0,0,31},{0,31,1,10,4,10,16},{4,31,2,4,14,21,4},{0,4,2,17,17,17,17},
  {16,16,31,16,16,16,15},{0,31,1,1,1,2,12},{4,31,4,4,21,21,4},{0,31,1,1,10,4,2},{0,4,8,16,17,31,1},
  {0,1,1,10,4,10,16},{0,31,8,31,8,8,7},{14,0,31,1,1,2,4},{18,18,18,18,2,4,8},{0,4,20,20,21,21,22},
  {0,16,16,17,18,20,24},{0,31,17,17,1,2,4},{0,24,0,1,1,2,28},{14,17,19,21,25,17,14},{14,17,1,2,4,8,31},
  {31,2,4,2,1,17,14}};
constexpr int kanaCount=sizeof kana/sizeof kana[0];

void drawMatrix(const Moment& t){
  // Themes: 0=Green, 1=Red, 2=Gold, 3=Cyan
  struct Pal{int bg,tail,mid,hot,head,fill,ink;};
  static const Pal pals[4]={
    {rgb(0,6,2),rgb(0,44,18),rgb(0,120,48),rgb(60,230,110),rgb(214,255,224),rgb(0,112,46),rgb(186,255,202)},
    {rgb(10,0,2),rgb(56,4,8),rgb(150,14,24),rgb(255,66,66),rgb(255,224,214),rgb(150,14,22),rgb(255,206,192)},
    {rgb(8,5,0),rgb(54,34,4),rgb(140,92,12),rgb(250,186,50),rgb(255,248,216),rgb(140,92,8),rgb(255,238,178)},
    {rgb(0,5,12),rgb(2,36,60),rgb(10,98,150),rgb(70,206,255),rgb(224,250,255),rgb(6,94,150),rgb(196,244,255)},
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  constexpr int top=74,cellW=6,cellH=8;
  // Without motion the code moves one step each minute
  unsigned now=t.motion?t.dayMs():(t.hour*60+t.minute)*1000;
  float since=t.motion?t.seconds():99;
  char date[14],hour[3]={t.hm[0],t.hm[1],0},hourOld[3]={t.previous[0],t.previous[1],0};
  t.dateLine(date);
  const Line lines[4]={{codeType,hour,65,0,46},{codeType,t.hm+3,175,0,46},
                       {codeType,hourOld,65,0,46},{codeType,t.previous+3,175,0,46}};

  // How each column falls
  struct Fall{int head,len;float hit;bool on;} falls[40];
  for(int c=0;c<40;c++){
    int speed=5+noise(c+17)%9,len=12+noise(c+53)%14,loop=26+len+noise(c+7)%8;
    // Opt 0 = dense, Opt 1 = sparse
    falls[c]={int((now*speed/1000+noise(c+91)%997)%loop),len,0.15f+noise(c*7+3)%80/100.f,!(t.opt&1) || (noise(c+400)&1)};
  }

  for(int r=topY/cellH;r<(topY+bandHeight)/cellH;r++){
    // How much each pixel belongs to a digit, for the new time and the old time
    auto cover=reinterpret_cast<uint8_t(*)[cellH][240]>(scratch.b);
    bool digits=r*cellH+cellH>top && r*cellH<top+codeType.h;
    if(digits){
      memset(cover,0,2*cellH*240);
      for(int j=0;j<cellH;j++){
        int y=r*cellH+j;
        for(int k=0;k<4;k++)lines[k].row(y-top,[&](int x,int a){if(unsigned(x)<240)cover[k>>1][j][x]=a;});
        if((y>=98 && y<106) || (y>=126 && y<134))for(int k=0;k<2;k++)memset(cover[k][j]+116,255,8);
      }
    }
    const char* word=r==22?date:r==24?t.sec:nullptr;
    int wordAt=word?20-int(strlen(word))/2:0,wordLen=word?int(strlen(word)):0;

    for(int c=0;c<40;c++){
      int k=c-wordAt;
      if(word && k>=-1 && k<=wordLen){
        // The date and the seconds are part of the code
        if(k>=0 && k<wordLen)for(int j=0;j<7;j++)for(int i=0;i<5;i++)
          if(ink(word[k],i,j))dot(c*cellW+i,r*cellH+j,r==24?p.hot:p.ink);
        continue;
      }
      int len=falls[c].len,dist=falls[c].head-r;
      bool live=falls[c].on && dist>=0 && dist<len;
      // A new minute is written from the top down, a little later in some columns
      float hit=falls[c].hit+(r-9)*0.055f;
      bool old=since<hit,fresh=!old && since<hit+0.22f;
      if(!live && !digits)continue;
      unsigned start=c*37+r*131;
      // These numbers fit in 32 bits for the whole day
      unsigned changes=live && dist<2?now*12/1000:(now*45/100+(noise(start)%50)*1000)/1000;
      const uint8_t* shape=kana[noise(start+changes)%kanaCount];
      int col=dist==0?p.head:dist<3?p.hot:dist<len-4?mix(p.mid,p.tail,(dist-3)*255/(len-6)):p.tail;
      // The code is darker between the digits, so they stay easy to read
      int dimCol=mix(p.bg,col,r>8 && r<21 && c>2 && c<38?130:255);
      int fill=fresh?p.hot:p.fill,lit=fresh || (live && dist<2)?p.head:p.ink;
      if(!digits){
        for(int j=0;j<7;j++){
          uint16_t* row=pixels+(r*cellH+j-topY)*240+c*cellW;
          for(int i=0,bits=shape[j];bits;i++,bits>>=1)if(bits&1)row[i]=dimCol;
        }
        continue;
      }
      for(int j=0;j<cellH;j++)for(int i=0;i<cellW;i++){
        int x=c*cellW+i,y=r*cellH+j,a=cover[old][j][x];
        bool bit=i<5 && j<7 && ((shape[j]>>i)&1);
        if(bit && live)dot(x,y,a?col:dimCol);
        if(a)tint(x,y,bit?lit:fill,a);
      }
    }
  }
}
}

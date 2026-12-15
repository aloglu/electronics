#pragma once
#include "../Paint.h"
namespace deck {

// Letter rows cut to the circle, so every letter stays on the round screen.
void drawWordClock(const Moment& t){
  // Themes: 0=Amber, 1=White, 2=Mint, 3=Vermilion
  static const int lits[4]={rgb(255,184,90),rgb(255,255,255),rgb(140,255,170),rgb(255,90,60)};
  static const int bgs[4]={rgb(10,10,12),rgb(8,9,12),rgb(4,12,8),rgb(16,6,6)};
  int lit=lits[t.theme&3],bg=bgs[t.theme&3],off=mix(bg,lit,34);
  // Opt 0=Glow, 1=Flat, 2=Words only
  int style=t.opt%3;
  box(0,topY,240,bandHeight,bg);

  static const char* const words[11][3]={
    {"IT","IS"},{"HALF","TEN"},{"QUARTER","TWENTY"},{"FIVE","PAST","TO"},
    {"ONE","TWO","THREE"},{"FOUR","FIVE","SIX"},{"SEVEN","EIGHT"},{"NINE","TEN"},
    {"ELEVEN"},{"TWELVE"},{"OCLOCK"}};
  // word[r][i] is 1, 2 or 3 for a letter of that word, and 0 for a filler letter
  static char text[11][18];
  static uint8_t word[11][18],count[11];
  static bool ready=false;
  if(!ready){
    unsigned seed=7;
    for(int r=0;r<11;r++){
      int dy=22+r*18+7-120,core=0,n=0;
      int size=int(2*(sqrtf(14400-dy*dy)-10)/14);
      for(int k=0;k<3 && words[r][k];k++)core+=strlen(words[r][k])+(k>0);
      auto filler=[&]{word[r][n]=0;text[r][n++]="ABCDEFGHJKLMNPRSUVWXYZ"[noise(seed++)%22];};
      for(int i=(size-core)/2;i>0;i--)filler();
      for(int k=0;k<3 && words[r][k];k++){
        if(k)filler();
        for(const char* c=words[r][k];*c;c++){word[r][n]=k+1;text[r][n++]=*c;}
      }
      while(n<size)filler();
      count[r]=n;
    }
    ready=true;
  }

  // One bit for each lit word in a row
  uint8_t on[11]={3};
  int five=t.minute/5,h=(t.hour+(five>=7))%12;
  if(five==0)on[10]=1;
  else{
    on[3]|=five<=6?2:4;                        // PAST or TO
    int m=five<=6?five:12-five;
    if(m==1 || m==5)on[3]|=1;                  // FIVE
    if(m==2)on[1]|=2;                          // TEN
    if(m==3)on[2]|=1;                          // QUARTER
    if(m==4 || m==5)on[2]|=2;                  // TWENTY
    if(m==6)on[1]|=1;                          // HALF
  }
  static const uint8_t hours[12][2]={{9,1},{4,1},{4,2},{4,4},{5,1},{5,2},{5,4},{6,1},{6,2},{7,1},{7,2},{8,1}};
  on[hours[h][0]]|=hours[h][1];

  for(int r=0;r<11;r++){
    int y=22+r*18,x0=120-(count[r]*14-4)/2;
    if(y+17<topY || y-3>=topY+bandHeight)continue;
    for(int i=0;i<count[r];i++){
      int w=word[r][i];
      if(style==2 && !w)continue;
      bool bright=w && ((on[r]>>(w-1))&1);
      if(bright && style==0)glow(x0+i*14+5,y+7,9,lit,40);
      char g[2]={text[r][i],0};
      label(x0+i*14+5,y,g,2,0,bright?lit:off);
    }
  }
  // Minutes after the last five
  for(int i=0;i<4;i++)disc(99+i*14,226,2,i<t.minute%5?lit:off);
}
}

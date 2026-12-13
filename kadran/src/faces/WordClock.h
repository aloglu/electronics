#pragma once
#include "../Paint.h"
namespace deck {

void drawWordClock(const Moment& t){
  // Themes: 0=Warm Amber, 1=Pure White, 2=Mint, 3=Vermilion
  struct Pal{int bg,lit,dimC,dotC;};
  static const Pal pals[4]={
    {0x0841,0xFDA5,0x2945,0xFE25}, // Warm Amber
    {0x0841,0xFFFF,0x2966,0x86F9}, // Pure White
    {0x0041,0x8FF2,0x19C3,0x3FE9}, // Mint
    {0x1021,0xF244,0x3925,0xFDA5}, // Vermilion
  };
  const Pal& p=pals[t.theme&3];
  box(0,topY,240,bandHeight,p.bg);

  static const char* grid[10]={
    "ITLISASTIME",
    "ACQUARTERDC",
    "TWENTYFIVEX",
    "HALFBTENFTO",
    "PASTERUNINE",
    "ONESIXTHREE",
    "FOURFIVETWO",
    "EIGHTELEVEN",
    "SEVENTWELVE",
    "TENSEOCLOCK"
  };

  uint16_t mask[10]={};
  auto litWord=[&](int r,int c0,int c1){
    for(int c=c0;c<=c1;c++) mask[r]|=(1U<<c);
  };

  // Always light "IT IS"
  litWord(0,0,1); litWord(0,3,4);

  int m5=(t.minute/5)*5;
  int rem=t.minute%5;
  int h12=t.hour%12;
  if(m5>=35) h12=(h12+1)%12;

  switch(m5){
    case 0:  litWord(9,5,10); break;                         // OCLOCK
    case 5:  litWord(2,6,9); litWord(4,0,3); break;          // FIVE PAST
    case 10: litWord(3,5,7); litWord(4,0,3); break;          // TEN PAST
    case 15: litWord(1,0,0); litWord(1,2,8); litWord(4,0,3); break; // A QUARTER PAST
    case 20: litWord(2,0,5); litWord(4,0,3); break;          // TWENTY PAST
    case 25: litWord(2,0,9); litWord(4,0,3); break;          // TWENTY FIVE PAST
    case 30: litWord(3,0,3); litWord(4,0,3); break;          // HALF PAST
    case 35: litWord(2,0,9); litWord(3,9,10); break;         // TWENTY FIVE TO
    case 40: litWord(2,0,5); litWord(3,9,10); break;         // TWENTY TO
    case 45: litWord(1,0,0); litWord(1,2,8); litWord(3,9,10); break; // A QUARTER TO
    case 50: litWord(3,5,7); litWord(3,9,10); break;         // TEN TO
    case 55: litWord(2,6,9); litWord(3,9,10); break;         // FIVE TO
  }

  switch(h12){
    case 0:  litWord(8,5,10); break; // TWELVE
    case 1:  litWord(5,0,2);  break; // ONE
    case 2:  litWord(6,8,10); break; // TWO
    case 3:  litWord(5,6,10); break; // THREE
    case 4:  litWord(6,0,3);  break; // FOUR
    case 5:  litWord(6,4,7);  break; // FIVE
    case 6:  litWord(5,3,5);  break; // SIX
    case 7:  litWord(8,0,4);  break; // SEVEN
    case 8:  litWord(7,0,4);  break; // EIGHT
    case 9:  litWord(4,7,10); break; // NINE
    case 10: litWord(9,0,2);  break; // TEN
    case 11: litWord(7,5,10); break; // ELEVEN
  }

  // Draw 11x10 letter grid centered in the 240x240 round screen
  int startX=35, startY=39, stepX=17, stepY=16;
  for(int r=0;r<10;r++){
    int y=startY+r*stepY;
    if(y+14<topY || y>topY+bandHeight)continue;
    for(int c=0;c<11;c++){
      int x=startX+c*stepX;
      bool on=(mask[r]>>c)&1U;
      char g[2]={grid[r][c],0};
      label(x,y,g,2,0,on?p.lit:p.dimC);
    }
  }

  // Opt 0: show 4 subtle minute dots at bottom (+1..+4 mins)
  if((t.opt&1)==0){
    for(int i=0;i<4;i++){
      disc(96+i*16,208,3,(i<rem)?p.dotC:p.dimC);
    }
  }
}
}

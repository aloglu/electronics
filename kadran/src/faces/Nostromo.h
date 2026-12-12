#pragma once
#include "../Paint.h"
namespace deck {
// Mechanical service clock. The moving traces are decorative.
void drawNostromo(const Moment& t){
  const int paper=0xeed6, brass=0xb526, gray=0x5b28;
  label(120,22,"NOSTROMO",2,3,paper);
  for(int x=38;x<200;x+=7)for(int j=0;j<4;j++)line(x+j,53,x+j+5,44,brass);
  label(120,62,t.date,2,2,brass);
  box(15,86,210,59,paper);
  label(120,95,t.hm,6,2,0x1081);
  for(int j=0;j<4;j++){
    int x=j%2?217:21,y=j/2?139:91;
    disc(x,y,3,gray);line(x-1,y+1,x+1,y-1,paper);
  }
  label(68,157,"CH 01",1,2,paper);
  label(171,157,"T +",1,2,paper);
  for(int i=0;i<60;i++){
    int n=(i+t.phase(6000)/100)%60;
    int a=(n==20?-9:n==21?10:n==22?-14:n==23?7:n==24?-3:int(noise(n)%3)-1);
    line(40+i,183,40+i,183+a,brass);
  }
  box(113,155,1,42,gray);
  label(164,172,t.sec,3,2,paper);
  label(120,208,"SYS / LOCAL",1,1,brass);
}
}

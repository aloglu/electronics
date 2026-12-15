#pragma once
#include <time.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

namespace deck {
// USB dates are wall times, Wi-Fi sets UTC. Use one system clock for both.
bool parseTime(const char* digits,time_t& result){
  if(strlen(digits)!=14 || strspn(digits,"0123456789")!=14)return false;
  int year,m,d,h,n,s;
  if(sscanf(digits,"%4d%2d%2d%2d%2d%2d",&year,&m,&d,&h,&n,&s)!=6 || year<2000 || year>2099)return false;
  tm v={};v.tm_year=year-1900;v.tm_mon=m-1;v.tm_mday=d;
  v.tm_hour=h;v.tm_min=n;v.tm_sec=s;v.tm_isdst=-1;
  time_t candidate=mktime(&v);
  if(candidate==-1 || v.tm_year!=year-1900 || v.tm_mon!=m-1 ||
     v.tm_mday!=d || v.tm_hour!=h || v.tm_min!=n || v.tm_sec!=s)return false;
  result=candidate;
  return true;
}
bool setLocal(const char* digits){
  time_t instant;
  if(!parseTime(digits,instant))return false;
  timeval tv={instant,0};
  return settimeofday(&tv,nullptr)==0;
}
void compileTime(){
  char mon[4],digits[24];
  int d,y;
  const char* months="JanFebMarAprMayJunJulAugSepOctNovDec";
  if(sscanf(__DATE__,"%3s %d %d",mon,&d,&y)!=3)return;
  const char* where=strstr(months,mon);
  if(!where)return;
  snprintf(digits,sizeof digits,"%04d%02d%02d%.2s%.2s%.2s",y,int((where-months)/3+1),d,__TIME__,&__TIME__[3],&__TIME__[6]);
  setLocal(digits);
}
struct Schedule {
  bool armed=false;
  uint32_t due=0;
  bool ready(uint32_t now)const{return !armed || int32_t(now-due)>=0;}
  int fails=0;
  // After a success wait six hours, or a day with SAVER on. After a failure wait 5, 10, 20, 40, then 60 minutes,
  // so the clock does not search for a network all day when it is away from home.
  void after(uint32_t now,bool ok,bool saver=false){
    fails=ok?0:fails<5?fails+1:5;
    due=now+(ok?(saver?24UL:6UL)*3600000:fails==5?3600000UL:300000UL<<(fails-1));
    armed=true;
  }
};
}

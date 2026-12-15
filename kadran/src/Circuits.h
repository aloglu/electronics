#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
namespace deck {
// The dates and names on the TIME CIRCUITS face. The Hub can change them.
// An empty date switches its row off. An empty name removes the name.
struct Circuits {
  static constexpr int nameSize=19;
  char to[17]="1955-11-05T06:00", from[17]="1985-10-26T01:20";
  char names[3][nameSize]={"DESTINATION TIME","PRESENT TIME","LAST TIME DEPARTED"};
  struct Stamp{int year,month,day,hour,minute;};
  static bool parse(const char* text,Stamp& out){
    if(strlen(text)!=16)return false;
    const char* shape="dddd-dd-ddTdd:dd";
    for(int i=0;i<16;i++)if(shape[i]=='d'?!isdigit((unsigned char)text[i]):text[i]!=shape[i])return false;
    Stamp v;
    if(sscanf(text,"%4d-%2d-%2dT%2d:%2d",&v.year,&v.month,&v.day,&v.hour,&v.minute)!=5)return false;
    if(v.month<1 || v.month>12 || v.hour>23 || v.minute>59)return false;
    static const uint8_t days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap=v.year%4==0 && (v.year%100 || v.year%400==0);
    if(v.day<1 || v.day>days[v.month-1]+(v.month==2 && leap))return false;
    out=v;return true;
  }
  static bool setDate(char (&slot)[17],const char* text){
    Stamp v;
    if(text[0] && !parse(text,v))return false;
    strcpy(slot,text);return true;
  }
  void setName(int i,const char* text){
    char* out=names[i];
    int n=0;
    for(;*text && n<nameSize-1;++text){
      char c=toupper((unsigned char)*text);
      if(c>=32 && c<=126 && c!='"' && c!='\\')out[n++]=c;
    }
    out[n]=0;
  }
};
inline Circuits circuits;
}

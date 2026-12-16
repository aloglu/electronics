#pragma once
#include <ctype.h>
#include <string.h>
namespace deck {
// What she calls you on the LICHTENSTEIN face. The Hub can change it.
struct Caption {
  char who[17]="BRAD DARLING";
  void set(const char* text){
    int n=0;
    for(const char* p=text;*p && n<16;++p)
      if(*p>=32 && *p<=126 && *p!='"' && *p!='\\' && (n || *p!=' '))who[n++]=char(toupper((unsigned char)*p));
    while(n && who[n-1]==' ')--n;
    memset(who+n,0,sizeof who-n);
  }
};
inline Caption caption;
}

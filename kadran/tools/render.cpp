// Draws one face on Linux and writes 240x240 RGB565 pixels to stdout.
// tools/preview.py builds and runs this program. Use that script instead.
#include "../src/Faces.h"
#include <cstdlib>
#include <cstdio>
#include <cstring>
using namespace deck;

int main(int argc,char** argv){
  if(argc==2 && !strcmp(argv[1],"--list")){
    for(int i=0;i<faceCount;i++)printf("%s\t%d\n",faces[i].name,faces[i].themes);
    return 0;
  }
  if(argc!=15){
    fprintf(stderr,"usage: render face theme opt twelve motion Y M D h m s ms zone lat,lon|-\n");
    return 2;
  }
  int a[12];
  for(int i=0;i<12;i++)a[i]=atoi(argv[i+1]);
  if(a[0]<0 || a[0]>=faceCount){fprintf(stderr,"bad face index\n");return 2;}
  setenv("TZ",argv[13],1);tzset();

  tm v={};
  v.tm_year=a[5]-1900;v.tm_mon=a[6]-1;v.tm_mday=a[7];
  v.tm_hour=a[8];v.tm_min=a[9];v.tm_sec=a[10];v.tm_isdst=-1;
  time_t when=mktime(&v);
  tm local;localtime_r(&when,&local);
  float lat,lon;
  if(sscanf(argv[14],"%f,%f",&lat,&lon)==2 && !sky.place(lat,lon)){fprintf(stderr,"bad location\n");return 2;}
  sky.update(when);


  State st;
  st.face=a[0];
  st.twelve=a[3];
  st.motion=a[4];
  st.faceTheme[st.face]=uint8_t(a[1]%faces[st.face].themes);
  st.faceOpt[st.face]=uint8_t(a[2]%faces[st.face].opts);
  Moment t(local,a[11],st.twelve,st.motion,st.faceTheme[st.face],st.faceOpt[st.face],st.metroCode,st.dialText);
  for(int band=0;band<3;band++){
    paintBand(st,t,band,"USB","USB TIME");
    fwrite(pixels,sizeof pixels,1,stdout);
  }
  return 0;
}

#pragma once
#include "../Paint.h"
#include "NixieGlow.h"
namespace deck {

// Glass tubes on a wooden base. Wire numerals glow behind a mesh, in front of the unlit ones.
void drawNixie(const Moment& t){
  // Themes: 0=Neon, 1=Argon, 2=Mercury, 3=Night (dimmed)
  // How strongly the gas glows in red, green and blue, then the brightness
  static const float gases[4][4]={{1,.36f,.06f,1},{.7f,.22f,1,1},{.12f,.5f,1,1},{1,.32f,.05f,.55f}};
  const float* gas=gases[t.theme&3];
  float power=gas[3];
  if(t.motion)power*=0.94f+0.06f*(noise(t.dayMs()/42)%100)/100;

  // Light level to added colour. Levels are stored on a square-root scale.
  static uint8_t table[256][3];
  static float tablePower=-1;
  static int tableTheme=-1;
  if(tablePower!=power || tableTheme!=(t.theme&3)){
    tablePower=power;tableTheme=t.theme&3;
    for(int i=0;i<256;i++){
      float L=i*i*nixFull/65025*power;
      table[i][0]=255*(1-expf(-L*2.4f*gas[0]));
      table[i][1]=255*(1-expf(-L*1.25f*gas[1]));
      table[i][2]=255*(1-expf(-L*1.25f*gas[2]));
    }
  }
  auto shine=[&](int x,int y,int level){
    if(level<=0 || unsigned(x)>=240 || !visible(y))return;
    const uint8_t* add=table[lo(level,255)];
    uint16_t& px=pixels[(y-topY)*240+x];
    px=rgb(lo(255,(px>>11)*255/31+add[0]),lo(255,((px>>5)&63)*255/63+add[1]),lo(255,(px&31)*255/31+add[2]));
  };
  // Glow around a point, by squared distance up to 9 pixels away
  static float fall[82];
  if(fall[0]==0)
    for(int i=0;i<82;i++)fall[i]=1.1f*expf(-i/0.8f)+0.2f*expf(-i/7.f)+0.05f*expf(-i/40.f);
  auto spark=[&](int x,int y,float strength){
    for(int j=-9;j<=9;j++){
      if(!visible(y+j))continue;
      for(int i=-9;i<=9;i++)if(i*i+j*j<82)
        shine(x+i,y+j,int(255*sqrtf(strength*fall[i*i+j*j]/nixFull)));
    }
  };

  // Warm dark room
  box(0,topY,240,bandHeight,rgb(9,6,5));
  for(int r=105;r>0;r-=15)disc(120,110,r,mix(rgb(26,16,12),rgb(9,6,5),r*255/120));
  // Wooden base
  for(int y=hi(166,topY);y<lo(196,topY+bandHeight);y++){
    float wave=0;
    for(int x=0;x<240;x++){
      if(y<168){dot(x,y,rgb(120,76,44));continue;}
      if(x%8==0)wave=sinf(y*0.7f+x*0.02f)*2.2f;
      dot(x,y,mix(rgb(78,44,24),rgb(58,32,18),int((sinf(x*0.09f+wave)+1)*80)+(y-168)*3));
    }
  }

  static const int xs[4]={20,62,140,182};
  constexpr int tw=38,rr=tw/2,top=58,bot=166;
  // New minute: the tubes that change run through the numerals first
  bool spin=t.motion && t.s==0 && t.ms<700;
  for(int k=0;k<4;k++){
    int x0=xs[k],idx=k+(k>1);
    for(int y=hi(top,topY);y<lo(bot,topY+bandHeight);y++){
      float w=rr;
      if(y<top+rr){float d=y-top-rr;w=sqrtf(rr*rr-d*d);}
      for(int x=int(x0+rr-w);x<x0+rr+w;x++)tint(x,y,rgb(14,10,10),200);
    }
    for(int y=0;y<48;y++)if(visible(90+y))
      for(int x=0;x<26;x++)if((nixWire[y]>>x)&1)dot(x0+7+x,90+y,rgb(62,52,46));
    for(int y=top+20;y<bot-8;y+=3)
      for(int x=x0+4+((y/3)&1);x<x0+tw-3;x+=3)dot(x,y,rgb(36,30,27));
    int digit=clamp(t.hm[idx]-'0',0,9);
    if(spin && t.hm[idx]!=t.previous[idx])digit=(t.ms/45+k*3)%10;
    for(int y=0;y<nixH;y++){
      int Y=90+nixY+y;
      if(!visible(Y))continue;
      const uint8_t* row=nixGlow[digit]+y*nixW;
      for(int x=0;x<nixW;x++)shine(x0+7+nixX+x,Y,row[x]);
    }
  }

  // Opt 0 = seconds bar, 1 = seconds dots, 2 = no seconds
  int style=t.opt%3;
  for(int y=100;y<=128;y+=28){
    box(116,y-6,8,12,rgb(20,14,12));
    if(style==1 || !t.motion || t.ms<500)spark(120,y,1.4f);
  }
  if(style==0){
    box(58,182,124,5,rgb(30,18,12));
    int w=int(t.seconds()*2);
    for(int j=-9;j<=9;j++){
      if(!visible(184+j))continue;
      // A row of sparks added together, worked out once for each line
      float sum=0;
      for(int i=-9;i<=9;i++)if(i*i+j*j<82)sum+=fall[i*i+j*j];
      for(int x=-8;x<w+8;x++){
        float end=fminf(1,fminf((x+9)/14.f,(w+9-x)/14.f));
        if(end>0)shine(60+x,184+j,int(255*sqrtf(0.107f*sum*end/nixFull)));
      }
    }
  }else if(style==1){
    for(int i=0;i<12;i++){
      disc(65+i*10,184,1,rgb(40,26,18));
      if(i<=t.s/5)spark(65+i*10,184,0.5f);
    }
  }

  // Light on the glass, in front of the glow
  for(int k=0;k<4;k++){
    int x0=xs[k],c=x0+rr;
    for(int y=hi(top+rr,topY);y<lo(bot,topY+bandHeight);y++){
      tint(x0,y,rgb(90,80,74),120);tint(x0+tw-1,y,rgb(90,80,74),120);
      tint(x0+6,y,rgb(200,190,180),y<bot-30?70:30);
    }
    for(int a=180;a<=360;a+=2)
      tint(int(c+(rr-0.5f)*cosf(a*tau/360)),int(top+rr+(rr-0.5f)*sinf(a*tau/360)),rgb(110,100,94),140);
    box(c-1,top-3,3,4,rgb(70,62,58));
    box(x0+3,bot-3,tw-6,5,rgb(40,34,30));
  }
  char text[14];
  t.dateLine(text);label(120,172,text,1,2,rgb(214,170,110));
}
}

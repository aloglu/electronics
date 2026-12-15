#pragma once
#include "Smooth.h"
namespace deck {

// Wax warms at the bottom, rises, joins other blobs, cools at the top, then sinks.
void drawLavaLamp(const Moment& t){
  // Themes: 0=Sunset, 1=Acid, 2=Ocean, 3=Violet
  // Liquid top and bottom, wax from cool to hot, the numerals, and the dark edge
  struct Pal{int l0,l1,w0,w1,w2,ink,edge;};
  static const Pal pals[4]={
    {rgb(40,8,40),rgb(150,30,50),rgb(170,20,40),rgb(250,92,24),rgb(255,196,70),rgb(255,246,222),rgb(50,4,30)},
    {rgb(4,26,34),rgb(10,80,70),rgb(26,120,50),rgb(110,196,30),rgb(226,246,90),rgb(250,255,232),rgb(2,30,26)},
    {rgb(4,10,44),rgb(14,60,130),rgb(14,70,170),rgb(30,150,220),rgb(130,240,250),rgb(240,252,255),rgb(2,14,56)},
    {rgb(20,8,50),rgb(80,30,120),rgb(130,24,130),rgb(230,60,150),rgb(255,170,190),rgb(255,242,250),rgb(30,4,50)},
  };
  const Pal& p=pals[t.theme&3];
  // Option bits: 1 = boil, 2 = hide the date
  bool hideDate=t.opt&2;
  // Without motion the wax takes one step each minute
  float T=(t.motion?t.dayMs()/1000.f:(t.hour*60+t.minute)*7.f)*((t.opt&1)?2.6f:1.f);

  struct Blob{float x,y,r2,r3,sx,sy;} blobs[7];
  static const float periods[7]={38,38,47,47,59,59,71},starts[7]={0.4f,3.5f,2,5.1f,0.9f,4,2.6f};
  static const float homes[7]={-50,46,-4,78,-82,24,-28},sizes[7]={30,27,34,22,21,25,19};
  for(int k=0;k<7;k++){
    float a=T/periods[k]*tau+starts[k],c=cosf(a),r=sizes[k]*(1.02f+0.1f*c);
    // Moving wax is tall and thin
    float thin=1-0.24f*fabsf(sinf(a));
    blobs[k]={120+homes[k]+11*sinf(T/9+k*1.7f),122+c*(1.35f-0.35f*c*c)*112,r*r,r*r*r,1/thin,thin};
  }

  // How much wax is near each point, on a 4-pixel grid around this band
  constexpr int cols=62,rows=bandHeight/4+3;
  auto wax=reinterpret_cast<float(*)[cols]>(scratch.f);
  int gridY=topY-4;
  float pool[cols],cap[cols],across[7][cols];
  for(int i=0;i<cols;i++){
    int x=i*4;
    pool[i]=236+5*sinf(x*0.03f+T*0.35f);cap[i]=3+4*sinf(x*0.035f-T*0.28f);
    for(int k=0;k<7;k++){float dx=(x-blobs[k].x)*blobs[k].sx;across[k][i]=dx*dx+20;}
  }
  for(int j=0;j<rows;j++){
    int y=gridY+j*4;
    float* out=wax[j];
    // Leave out the corners, because the screen is round.
    float close=fmaxf(0,fabsf(y-119.5f)-6),reach=sqrtf(fmaxf(0,14520-close*close))+8;
    int first=hi(0,int(120-reach)>>2),last=lo(cols-1,(int(120+reach)>>2)+1);
    for(int i=first;i<=last;i++){
      float low=pool[i]-y,high=y-cap[i];
      out[i]=(low>0?150*over(low*low+110):150/110.f)+(high>0?70*over(high*high+110):70/110.f);
    }
    for(int k=0;k<7;k++){
      const Blob& b=blobs[k];
      const float* wide=across[k];
      float dy=(y-b.y)*b.sy,dy2=dy*dy,r3=b.r3,limit=b.r2*50-dy2;
      // Far blobs add almost nothing
      for(int i=first;i<=last;i++)if(wide[i]<limit){float u=root(wide[i]+dy2);out[i]+=r3*u*u*u;}
    }
  }

  // Rows of the wax picture. The edge of the wax needs two rows above and two below,
  // so keep five rows, and two grid rows spread over the full width.
  auto spread=reinterpret_cast<float(*)[240]>(scratch.f+rows*cols);
  auto field=spread+2;
  static_assert(rows*cols+7*240<=sizeof scratch/sizeof(float),"The work space is too small");
  int have[2]={-1,-1};
  auto wide=[&](int j)->const float*{
    float* out=spread[j&1];
    if(have[j&1]!=j){
      have[j&1]=j;
      for(int i=0;i<60;i++){
        float a=wax[j][i],b=wax[j][i+1];
        out[i*4]=a;out[i*4+1]=a*0.75f+b*0.25f;out[i*4+2]=a*0.5f+b*0.5f;out[i*4+3]=a*0.25f+b*0.75f;
      }
    }
    return out;
  };
  auto fill=[&](int y){
    float* out=field[(y+5)%5];
    int j=(y-gridY)>>2;
    float v=((y-gridY)&3)*0.25f;
    const float *a=wide(j),*b=wide(j+1);
    for(int x=0;x<240;x++)out[x]=a[x]*(1-v)+b[x]*v;
  };
  for(int y=topY-2;y<topY+2;y++)fill(y);

  // Colours of the wax from cool to hot, and of the liquid near the wax
  static uint16_t warm[511],near[81];
  static int warmTheme=-1;
  if(warmTheme!=(t.theme&3)){
    warmTheme=t.theme&3;
    for(int q=0;q<=510;q++)warm[q]=q<255?mix(p.w0,p.w1,q):mix(p.w1,p.w2,q-255);
  }
  int nearOf=-1;
  for(int y=topY;y<topY+bandHeight;y++){
    fill(y+2);
    const float *f0=field[(y+5)%5],*above=field[(y+3)%5],*below=field[(y+7)%5];
    float heat=y/239.f,dy=y-119.5f;
    int liquid=mix(p.l0,p.l1,int(heat*heat*255));
    if(liquid!=nearOf){nearOf=liquid;for(int i=0;i<=80;i++)near[i]=mix(liquid,p.w1,i);}
    float base=(0.2f+heat*0.62f)*510;
    int deep=warm[clamp(int(base),0,510)];
    int half=lo(120,int(sqrtf(fmaxf(0,14520-dy*dy)))+1);
    uint16_t* row=pixels+(y-topY)*240;
    // The glass is darker near the rim
    float rim=0.72f*14400-dy*dy;
    for(int x=120-half;x<120+half;x++){
      float f=f0[x];
      int c;
      if(f>=1.9f)c=deep;
      else{
        c=f<=0.35f || f>=1.06f?liquid:near[lo(int((f-0.35f)*110),80)];
        if(f>0.94f){
          // The lamp is below, so the underside of the wax is bright and the top is darker
          float gx=f0[lo(239,x+2)]-f0[hi(0,x-2)],gy=below[x]-above[x],g2=gx*gx+gy*gy;
          // n is 1/(length+0.02)
          float n=0;
          if(g2>1e-9f)n=over(g2*root(g2)+0.02f);
          float under=-gy*n*(1.9f-f<1?1.9f-f:1);
          int w=warm[clamp(int(base+under*(0.42f*510)),0,510)];
          if(f>1.12f && f<1.5f){
            float shine=(gy*0.75f+gx*0.6f)*n-0.8f;
            if(shine>0)w=mix(w,0xFFFF,int(shine*420*(1-fabsf(f-1.3f)*5)));
          }
          c=f>1.0615f?w:mix(c,w,int((f-0.94f)*2100));
        }
      }
      float dx=x-119.5f;
      if(dx*dx>rim)c=mix(c,p.edge,int((dx*dx-rim)*(640/14400.f)));
      row[x]=c;
    }
  }
  // Light on the glass
  if(topY<bandHeight)for(int a=200;a<252;a++){
    float c=cosf(a*tau/360),d=sinf(a*tau/360);
    int strength=int(70*sinf((a-200)*tau/104));
    for(int r=109;r<112;r++)tint(int(120+r*c),int(120+r*d),0xFFFF,strength);
  }

  // A soft dark edge under the text keeps it clear of the wax
  char hour[3]={t.hm[0],t.hm[1],0},date[14];
  int y=hideDate?93:84;
  t.dateLine(date);
  for(int pass=0;pass<2;pass++){
    const Type &big=pass?waxType:waxHalo,&small=pass?waxSmall:waxSmallHalo;
    int color=pass?p.ink:p.edge,up=pass?0:3;
    smooth(Line(big,hour,68,-1),y-up,color);
    smooth(Line(big,t.hm+3,172,-1),y-up,color);
    smooth(Line(big,":",120,-1),y-up,color);
    if(!hideDate)smooth(Line(small,date,120,1),154-up,color);
  }
}
}

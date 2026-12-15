#pragma once
#include <math.h>
#include <time.h>
#include <stdio.h>

// Sunrise, sunset and moon phase, calculated on the board with no network.
// Sun: NOAA solar equations, good to about one minute away from the poles.
// Moon: mean synodic month, good to about half a day. Enough for a clock face.
namespace deck {
struct Sky {
  // Location in degrees. North and east are positive.
  bool located=false;
  float lat=0, lon=0;

  // Sun times for the current local day, in minutes after local midnight.
  // polar: 0 = normal day, 1 = the sun does not set, -1 = the sun does not rise.
  int rise=-1, set=-1, polar=0;
  // Moon: age in days since the new moon, lit part 0..1, waxing until full.
  float moonAge=0, moonLit=0;
  bool waxing=true;

  // Point on the earth with the sun overhead, in degrees
  float sunLat=0, sunLon=0, zoneLon=0;

  long dayKey=-1;  // local day that the sun times are for

  time_t minuteKey=-1;

  bool place(float la,float lo){
    if(!(la>=-90 && la<=90 && lo>=-180 && lo<=180))return false;
    lat=la;lon=lo;located=true;dayKey=-1;
    return true;
  }
  void forget(){located=false;dayKey=-1;rise=set=-1;polar=0;}

  static double julian(time_t utc){return utc/86400.0+2440587.5;}

  void moon(time_t utc){
    const double month=29.530588853;
    double cycles=(julian(utc)-2451550.1)/month;  // 2000-01-06 new moon
    double frac=cycles-floor(cycles);
    moonAge=float(frac*month);
    moonLit=float((1-cos(frac*6.283185307179586))/2);
    waxing=frac<0.5;
  }

  // Declination (radians) and equation of time (minutes)
  static void solar(time_t utc,double& decl,double& eq){
    const double r=3.141592653589793/180;
    double jc=(julian(utc)-2451545)/36525;
    double L0=fmod(280.46646+jc*(36000.76983+jc*0.0003032),360);
    double M=357.52911+jc*(35999.05029-0.0001537*jc);
    double e=0.016708634-jc*(0.000042037+0.0000001267*jc);
    double C=sin(M*r)*(1.914602-jc*(0.004817+0.000014*jc))+sin(2*M*r)*(0.019993-0.000101*jc)+sin(3*M*r)*0.000289;
    double omega=125.04-1934.136*jc;
    double app=L0+C-0.00569-0.00478*sin(omega*r);
    double obliq=23+(26+(21.448-jc*(46.815+jc*(0.00059-jc*0.001813)))/60)/60+0.00256*cos(omega*r);
    decl=asin(sin(obliq*r)*sin(app*r));
    double y=tan(obliq*r/2);y*=y;
    eq=4/r*(y*sin(2*L0*r)-2*e*sin(M*r)+4*e*y*sin(M*r)*cos(2*L0*r)
            -0.5*y*y*sin(4*L0*r)-1.25*e*e*sin(2*M*r));
  }
  // Where the sun is overhead now, and the longitude to show without a saved location.
  void overhead(time_t utc){
    double decl,eq;
    solar(utc,decl,eq);
    int minutes=int(((utc%86400)+86400)%86400/60);
    sunLat=float(decl*57.29577951308232);
    sunLon=float(-(minutes+eq-720)/4);
    tm v;localtime_r(&utc,&v);
    int ahead=v.tm_hour*60+v.tm_min-minutes;
    if(ahead>840)ahead-=1440;
    if(ahead<-720)ahead+=1440;
    zoneLon=ahead/4.f;
  }
  float viewLat()const{return located?lat:30;}
  float viewLon()const{return located?lon:zoneLon;}

  // Sun times for the local day that contains utc.
  void sun(time_t utc){
    tm day;localtime_r(&utc,&day);
    day.tm_hour=12;day.tm_min=0;day.tm_sec=0;day.tm_isdst=-1;
    time_t noon=mktime(&day);
    const double r=3.141592653589793/180;
    double decl,eq;
    solar(noon,decl,eq);
    double cosH=cos(90.833*r)/(cos(lat*r)*cos(decl))-tan(lat*r)*tan(decl);
    rise=set=-1;
    if(cosH>1){polar=-1;return;}
    if(cosH<-1){polar=1;return;}
    polar=0;
    double half=4*acos(cosH)/r;               // minutes from noon to sunrise
    double solarNoon=720-4*lon-eq;            // minutes after UTC midnight
    time_t midnight=noon-((noon%86400)+86400)%86400;
    rise=localMinutes(midnight+time_t((solarNoon-half)*60));
    set=localMinutes(midnight+time_t((solarNoon+half)*60));
  }
  static int localMinutes(time_t utc){
    tm v;localtime_r(&utc,&v);
    return v.tm_hour*60+v.tm_min;
  }

  // Call often. The moon and overhead sun change each minute, the sun times each local day.
  void update(time_t utc){
    if(utc/60!=minuteKey || dayKey<0){moon(utc);overhead(utc);minuteKey=utc/60;}
    tm v;localtime_r(&utc,&v);
    long key=v.tm_year*400L+v.tm_yday;
    if(key!=dayKey){if(located)sun(utc);dayKey=key;}
  }

  // Writes "07:12", or "--:--" when there is no time. out needs 6 chars.
  // twelve gives 12-hour digits without AM/PM.
  static void clock(char* out,int minutes,bool twelve){
    if(minutes<0 || minutes>=1440){snprintf(out,6,"--:--");return;}
    int h=minutes/60,m=minutes%60;
    if(twelve)h=(h+11)%12+1;
    out[0]=char('0'+h/10);out[1]=char('0'+h%10);out[2]=':';
    out[3]=char('0'+m/10);out[4]=char('0'+m%10);out[5]=0;
  }
};
static Sky sky;
}

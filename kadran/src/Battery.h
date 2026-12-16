#pragma once
namespace deck {
// The charge of a 3.7 V lithium battery, from its voltage. This is an estimate in steps of 10 percent.
// While the battery charges, the voltage is higher, so the result is too high.
// Returns -1 if no battery can have this voltage: look at the wire on D5.
inline int batteryLevel(int mv){
  if(mv<2500 || mv>4500)return -1;
  const int step[11]={3400,3690,3730,3770,3800,3840,3870,3950,4020,4110,4180};
  int k=0;
  while(k<10 && mv>=(step[k]+step[k+1])/2)k++;
  return k*10;
}
}

#pragma once
#include <Arduino.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <driver/gpio.h>
#include "tusb.h"

namespace deck {
// Light sleep between pictures. The screen keeps its picture, the memory stays on,
// and a timer or the button wakes the board.
// USB cannot answer during sleep, so the clock stays awake while a computer uses it,
// after a start, and after a button press.
struct Nap {
  // Sleep is off. With sleep on, the time stopped on the real clock, and the cause is not known yet.
  static constexpr bool enabled=false;
  static constexpr int shortest=6;      // ms; a shorter rest is not worth the wake-up time
  gpio_num_t button=GPIO_NUM_NC;
  uint32_t awakeUntil=0;
  int64_t slept=0, since=0;             // microseconds
  int before=-1;                        // percent asleep before the Hub started, or -1

  void begin(int buttonPin,const int* screenPins,int count){
    button=gpio_num_t(buttonPin);
    // Keep the pins as they are during sleep. Without this, the screen could reset.
    for(int i=0;i<count;i++)gpio_sleep_sel_dis(gpio_num_t(screenPins[i]));
    gpio_sleep_sel_dis(button);
    gpio_wakeup_enable(button,GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    since=esp_timer_get_time();
    stayAwake(15000);
  }
  void stayAwake(uint32_t ms){
    uint32_t until=millis()+ms;
    if(int32_t(until-awakeUntil)>0)awakeUntil=until;
  }
  static bool computer(){
#if ARDUINO_USB_MODE
    return HWCDC::isPlugged();
#else
    return tud_mounted() && !tud_suspended();
#endif
  }
  // After a button press, join the USB line again. A computer that gave up then tries once more.
  void pressed(){
#if !ARDUINO_USB_MODE
    if(enabled && !computer() && int32_t(millis()-awakeUntil)>=0){
      tud_disconnect();delay(10);tud_connect();
    }
#endif
    stayAwake(5000);
  }
  bool allowed()const{
    return enabled && int32_t(millis()-awakeUntil)>=0 && !computer();
  }
  void rest(int ms){
    if(ms<shortest || !allowed()){delay(2);return;}
    // Wake a little early, so the next picture is on time
    esp_sleep_enable_timer_wakeup(uint64_t(ms)*1000-500);
    int64_t start=esp_timer_get_time();
    if(esp_light_sleep_start()==ESP_OK)slept+=esp_timer_get_time()-start;
    else delay(2);
  }
  // Measure from one use of the Hub to the next
  void report(){
    int64_t total=esp_timer_get_time()-since;
    before=enabled && total>60000000?int(slept*100/total):-1;
  }
  void restart(){slept=0;since=esp_timer_get_time();}
};
inline Nap nap;
}

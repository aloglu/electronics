#pragma once
#include <Arduino.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <driver/gpio.h>
#if ARDUINO_USB_MODE
#include "soc/usb_serial_jtag_struct.h"
#else
#include "tusb.h"
#endif

namespace deck {
// Light sleep between pictures. The screen keeps its picture, the memory stays on,
// and a timer or the button wakes the board.
// USB cannot answer during sleep, so the clock stays awake while a computer uses it,
// after a start, and after a button press.
// Before sleep the clock leaves the USB line. Without this, the computer sees a broken device
// and stops trying, and only a new connection of the cable helps. A button press joins the line again.
struct Nap {
  static constexpr bool enabled=true;   // set to false to keep the board awake all the time
  static constexpr int shortest=6;      // ms; a shorter rest is not worth the wake-up time
  gpio_num_t button=GPIO_NUM_NC;
  uint32_t awakeUntil=0;
  bool joined=true;                     // on the USB line
  int64_t slept=0, since=0;             // microseconds
  int before=-1;                        // percent asleep before the Hub started, or -1

  void begin(int buttonPin,const int* screenPins,int count){
    button=gpio_num_t(buttonPin);
    joined=false;join(true);            // a restart during sleep can leave the line off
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
  void join(bool on){
    if(joined==on)return;
    joined=on;
#if ARDUINO_USB_MODE
    // The computer sees a device when the board pulls the D+ line up
    USB_SERIAL_JTAG.conf0.dp_pullup=on;
    USB_SERIAL_JTAG.conf0.pad_pull_override=!on;
#else
    if(on)tud_connect();else tud_disconnect();
#endif
  }
  // After a button press, join the USB line again and give the computer time to answer
  void pressed(){
    if(joined)stayAwake(5000);
    else{join(true);stayAwake(10000);}
  }
  bool allowed(){
    if(!enabled)return false;
    // The USB check can say "no computer" for a moment, so wait until it is sure
    if(computer())stayAwake(3000);
    return int32_t(millis()-awakeUntil)>=0;
  }
  void rest(int ms){
    if(!allowed() || ms<shortest){delay(2);return;}
    if(joined){join(false);delay(20);}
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

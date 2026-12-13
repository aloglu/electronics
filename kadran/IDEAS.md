# kadran — Future Ideas & Roadmap

A parking lot for ideas we brainstormed for future iterations of `kadran` (Seeed Studio XIAO ESP32S3 + 1.28" 240×240 GC9A01).

---

## 1. Smartphone & BLE Companion
* **BLE Notifications & Caller Alerts (zero Wi-Fi):**
  * Use **ANCS** (Apple Notification Center Service) on iOS (works natively with no custom app) or **Gadgetbridge** / a lightweight Android companion.
  * Show incoming alerts as brief themed toasts matching the active watch face, dismissible with a button tap.
* **BLE Current Time Service (CTS):** Sync time and timezone automatically over Bluetooth when away from Wi-Fi or USB.
* **Now Playing & Media Controls:** Display current track/artist (Apple Media Service on iOS or MediaSession on Android), with `Tap` to play/pause and `DoubleTap` to skip.
* **Phone Automations (iOS Shortcuts / Android Tasker):** Automatically switch faces or modes (e.g., switch to a dim face when Sleep Focus activates, or trigger a Pomodoro timer).
* **QR Code on Hub Screen:** Render a scannable Wi-Fi / URL QR code directly on the 240×240 screen when `HUB` starts.

---

## 2. Software-Only Expansions (Current Hardware)
* **Glanceable Wi-Fi Widgets:** Piggyback small JSON fetches onto the existing periodic Wi-Fi wake window:
  * **Weather & Forecast Ring:** Current temperature + a 12-hour rain/temp arc around the outer bezel.
  * **Next Calendar Event / Countdown:** Minimal complication showing time until the next meeting.
  * **World Clock / Dual Timezone:** Second timezone ring or sub-dial.
* **Smart Display & Power:**
  * **Night / Dimming Schedule:** Auto-dim colors (via software scaling or hardware PWM if backlight pin is wired) during sleeping hours.
  * **Auto-Cycle Faces:** Optional hourly face rotation among non-hidden faces.
  * **OTA Firmware Updates:** Upload compiled `.bin` firmware directly from the Phone Hub without plugging in USB.
* **USB Desk Companion Mode:**
  * Extend the `NEONDECK/1` serial protocol in `sync.py` to push live PC stats (CPU/RAM, build/CI status, unread counts).
  * Optional USB HID mode so the physical button doubles as a mic-mute or media key when plugged into a computer.
* **Emoji / Rich Ping Notes:** Render Ping Notes on the phone as a compact RGB565 banner strip so full-color emojis work in Ping alerts too (not just ASCII).

---

## 3. More Watch Face Ideas
* **Cassette Tape:** Spinning dual tape reels synced to seconds inside a mini cassette shell with a mechanical `HH:MM:SS` tape counter.
* **Binary / BCD Matrix:** Tactile glowing LED dots in Braun/hardware style.
* **Analog Chronograph:** Multi-subdial watch with stopwatch integration.

---

## 4. Hardware Upgrades (Portable & Tactile)
* **LiPo Battery (Portable Build):** Use the XIAO ESP32S3's onboard LiPo charging pads + deep-sleep/wake-on-button to turn `kadran` into a pocket, wrist, or untethered bedside watch.
* **Rotary Encoder (EC11 with push switch):** Turn a physical dial to scroll faces, set timers, adjust brightness, and navigate menus.
* **Piezo Buzzer or Tiny Haptic Motor (LRA/ERM):** Audible or tactile feedback for Pocket Timers, alarms, and phone notifications.
* **Environment Sensor (BME280 / SHT40):** Live room temperature & humidity woven into faces like *Terminal*, *Metro*, or *Swiss Rail*.
* **Ambient Light Sensor (BH1750 / LDR) or IMU (MPU6050 / BMA400):** Auto-brightness for the room, or raise-to-wake / tap-to-wake / flip-to-snooze.

# kadran

kadran is a USB desk clock. Use one button to change the display and settings.
You can set the time from a Linux computer or use Wi-Fi.

## What you need

- A Seeed Studio XIAO ESP32S3 board and a USB data cable.
- A round 1.28-inch GC9A01 screen with 240 × 240 pixels and seven pins.
- A breadboard, jumper wires, and a push button that connects two contacts when you press it.
- A multimeter to check the wires.
- Linux with Arduino CLI. The build used version 1.6.0.
- Python 3 for the USB time tool. It needs no extra packages.

## Prepare the software

If you already have the board and libraries, skip this step.
Run these commands in a terminal to install the tested versions.

```bash
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.12 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "Adafruit BusIO@1.17.4" "Adafruit GFX Library@1.13.0" "Adafruit GC9A01A@1.2.0"
```

## Check the wiring

Unplug USB. Leave all batteries disconnected. Use the pin labels on the board.
See the [XIAO pin diagram](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/).
This guide covers the seven-pin display used for this project. Check your display's
supply voltage before you use a different module.

Connect the wires in this order. GND is the common return path for the current.

| XIAO | Other end | Use |
| --- | --- | --- |
| GND | Screen GND | Ground |
| GND | One button contact | Ground |
| D8 | Screen SCL | Clock signal |
| D10 | Screen SDA | Picture data |
| D1 | Screen DC | Select data or commands |
| D3 | Screen CS | Select the screen |
| D0 | Screen RST | Reset the screen |
| D4 | Other button contact | Read the button |
| 3V3 | Screen VCC | Supply 3.3 volts |

With power off, set the meter to continuity mode. Touch the probes together to check for a beep.
Check each wire from end to end. Each wire should give a steady beep.
The two button contacts should give a steady beep only when you press the button.
Check for loose wires and solder between pins. Check 3V3 and GND with the meter.
If you hear a steady beep between them, stop. Find the short circuit before you connect USB.
Keep VCC away from the 5 V pin. Connect USB last.

## Run the clock

Open a terminal in this folder. Close any serial monitor.
Run the commands below one at a time. Use the port from the first command.
Upload only if the build succeeds. Upload replaces the program on the board.

```bash
arduino-cli board list
arduino-cli compile -b esp32:esp32:XIAO_ESP32S3 .
arduino-cli upload -p /dev/ttyACM0 -b esp32:esp32:XIAO_ESP32S3 .
```

Wait for the clock face to appear. Run `python3 sync.py` to copy the computer's time
and time zone. If the port changed, use the new port, for example
`python3 sync.py --port /dev/ttyACM1`.

To save power, the board sleeps between pictures. It stays awake while a computer uses it.
During sleep, a computer cannot see the clock. If you connect a clock that already runs,
or if the computer itself was asleep, press the button once. The clock then joins USB again.
To keep the board awake all the time, set `enabled` to `false` in `src/Nap.h`.

After each restart, the clock starts at the time you compiled the sketch.
Set the time again or wait for Wi-Fi to set it.

## Use the button

- Tap once to go forward. Tap twice quickly to go back.
- Hold until SETUP opens. This takes less than a second.

In SETUP:

- Tap to move the knob. Hold to change the setting. A ring shows how long to hold.
- Tap twice quickly to return to the clock. SETUP also closes by itself after 20 seconds.
- Wait at least two seconds before you unplug the clock. It saves your changes during this time.

SETUP has four items. The Hub has these settings too, and all the others.

- **HUB** starts or stops the phone web app.
- **SAVER** makes the battery last longer. See the next section.
- **ROTATE** turns the picture. Keep holding to turn it again and again.
- **CLOCK** changes between 12 and 24 hours. The small line shows where the time came from.

## Save the battery

With SAVER on:

- Faces do not move. They change only when the time changes, so the board sleeps more.
- The Hub stops after 3 minutes with no use, not 10.
- On your home network, the radio rests between requests. The Hub can be a little slower.
- The clock gets the time over Wi-Fi once a day, not every six hours.

SAVER does not turn the screen off. The light of the screen stays on all the time.

## Phone Hub & Touch Canvas

Hold on **HUB** inside **SETUP** to start the phone web app. The radio stays off during normal use. The Hub stops after 10 minutes with no use, or 3 minutes with SAVER on.

Tap to see the clock while the Hub runs. A small amber light at the bottom, or an amber AM or PM, shows that the Hub is on. To stop the Hub, hold to open SETUP, release, then hold again on **HUB**.

- **At home:** If Wi-Fi is configured, kadran joins your network. Scan the code on the screen with your phone, or open `http://kadran.local`. The screen also shows the IP address. Your phone must be on the same network.
- **Portable / away from home:** If no Wi-Fi is saved or reachable after 7 seconds, kadran opens a direct `KADRAN-HUB` hotspot with no password. Scan the first code to join it. The screen then shows a second code that opens the Hub (`http://192.168.4.1`).
- **Studio:** Draw live on the 240×240 circular canvas (pen, marker, neon, spray, pixel, fill, eraser, 4×/8× symmetry), import photos, animated GIFs, or short videos, toggle the optional digital clock overlay, and save directly to the watch's flash (`CUSTOM` face).
- **Faces & Desk:** Switch watch faces, sync your phone's time and timezone, send short ping notes, or start a radial bezel timer.
- **Editing the web UI:** Edit `web/index.html` (which also works standalone in any browser in Demo Mode) and run `python3 tools/pack_web.py` before compiling.

## Sunrise, sunset and moon

The clock calculates the sun and moon itself. It does not need the internet.
The moon phase works at once. ORBITAL and DAY ARC show the real phase,
and TERMINAL shows how much of the moon is lit.
Without a location, ORBITAL uses your time zone to choose the side of the globe.

For sunrise and sunset, save your location once. Get the latitude and longitude
from any map app. North and east are positive numbers. For example:

```bash
python3 sync.py --location 41.01,28.98
```

You can also use **SKY & LOCATION** on the Hub Desk page.
Run `python3 sync.py --no-location` to remove the location.
Sync the time zone first, because the clock shows the sun times in local time.

## Optional Wi-Fi time

Wi-Fi is off at first. Unplug USB before you fit the antenna.
Follow the [Seeed instructions](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/).
Check the wires again before you reconnect USB.

Run `python3 sync.py --wifi` in a private terminal. Enter your 2.4 GHz network name
and password when the tool asks. The board saves the password without encryption.
Use a board you control. Keep the password out of the source files.

You can also save the network on the Hub Desk page.

The clock gets the time from pool.ntp.org, then turns the radio off. It checks again after six hours,
or after a day with SAVER on. If it cannot get the time, it tries again after 5 minutes,
then waits longer each time, up to one hour. It does not check while the Hub runs.
Open SETUP and go to CLOCK. The small line shows NETWORK TIME after a successful check.

**TIME SYNC** on the Hub Desk page turns this off and keeps the details for later.
It also shows if the last check worked.
Run `python3 sync.py --forget` to remove them from the settings.
This does not securely erase the board's memory.

See the [source guide](src/README.md) or [test instructions](tests/README.md).

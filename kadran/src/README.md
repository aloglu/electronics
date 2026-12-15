# Clock code

The Arduino sketch uses these files to read the button, keep time, and draw the screen.

- `Clock.h` checks dates and sets the time.
- `Controls.h` reads button presses and stores the menu choices.
- `Sync.h` saves settings and gets the time from USB or Wi-Fi.
- `Circuits.h` stores the dates and names for the TIME CIRCUITS face.
- `Paint.h` draws text and shapes.
- `Canvas.h` stores the custom 240×240 canvas, animated clip state, clock overlay, timer, and ping banner.
- `Nap.h` can put the board to sleep between pictures and measure how long it sleeps. It is off for now.
- `Hub.h` runs the on-demand Wi-Fi Hub (LAN or portable AP) and HTTP API.
- `WebApp.h` holds the gzipped phone web app generated from `web/index.html`.
- `Faces.h` lists the [clock faces](faces/README.md) and draws the menu.

Use the board and libraries in the [project guide](../README.md).
Compile the whole sketch from the project folder. These files cannot run alone.

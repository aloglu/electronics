# Clock code

The Arduino sketch uses these files to read the button, keep time, and draw the screen.

- `Clock.h` checks dates and sets the time.
- `Controls.h` reads button presses and stores the menu choices.
- `Sync.h` saves settings and gets the time from USB or Wi-Fi.
- `Circuits.h` stores the dates and names for the TIME CIRCUITS face.
- `Caption.h` stores the name on the LICHTENSTEIN face.
- `Plan.h` keeps the reminders and the faces that change through the day.
- `Paint.h` draws text and shapes.
- `Canvas.h` stores the custom 240×240 canvas, animated clip state, clock overlay, timer, and ping banner.
- `Nap.h` puts the board to sleep between pictures and measures how long it sleeps.
- `Hub.h` runs the on-demand Wi-Fi Hub (LAN or portable AP) and HTTP API.
- `WebApp.h` holds the gzipped phone web app generated from `web/index.html`.
- `WebFaces.h` holds the faces for the phone, made by `tools/pack_faces.py`.
- `Menu.h` draws SETUP and the Hub screen, and makes the QR codes.
- `Faces.h` lists the [clock faces](faces/README.md).

Use the board and libraries in the [project guide](../README.md).
Compile the whole sketch from the project folder. These files cannot run alone.

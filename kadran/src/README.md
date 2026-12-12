# Clock code

The Arduino sketch uses these files to read the button, keep time, and draw the screen.

- `Clock.h` checks dates and sets the time.
- `Controls.h` reads button presses and stores the menu choices.
- `Sync.h` saves settings and gets the time from USB or Wi-Fi.
- `Paint.h` draws text and shapes.
- `Faces.h` lists the [clock faces](faces/README.md) and draws the menu.

Use the board and libraries in the [project guide](../README.md).
Compile the whole sketch from the project folder. These files cannot run alone.

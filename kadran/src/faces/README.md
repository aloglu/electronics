# Clock faces

Each file draws one clock face. For example, `Orbital.h` draws a globe.
The globe shows where it is day and night now, and the moon shows its real phase.
The radar targets, train times, and seismograph traces are for decoration.

Use the parts and tools in the [project guide](../../README.md).
Compile and upload the whole sketch. Tap the button to see the next face.

To add a face, copy one file and give the file and its drawing function new names.
Include the new file in [Faces.h](../Faces.h). Add the new entry at the end of the list.
This keeps the saved numbers for the other faces. CUSTOM must stay at number 11. The list can hold 24 faces.
Add its name, themes, and options to `web/index.html`, then run `python3 tools/pack_web.py`.

`NixieGlow.h` holds the glow of each Nixie numeral. To change it, edit and run `tools/make_nixie.py`.

`GlobeMaps.h` holds the planet maps for ORBITAL. They come from NASA, JPL and USGS pictures.
To change a map, read the notes at the top of `tools/make_globe.py` and run it.

To see a face without the board, run `python3 tools/preview.py orbital --themes`.
The tool saves `build/preview.png`. See the [test instructions](../../tests/README.md).

A face can show the sun and moon. Include `../Sky.h` and read `sky`:
`sky.moonLit` (0 to 1), `sky.waxing`, and `sky.rise` and `sky.set` in minutes after midnight.
Use the sun times only when `sky.located` is true.
`moonDisc()` in `Paint.h` draws a moon with the real phase.

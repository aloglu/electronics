# Clock faces

Each file draws one clock face. For example, `Orbital.h` draws a globe.
The globe shows where it is day and night now, and the moon shows its real phase.
The radar targets, seismograph traces, and the small trains, people and cats on METRO are for decoration.
On METRO, the inner train shows the minute and the outer train shows the second.

Use the parts and tools in the [project guide](../../README.md).
Compile and upload the whole sketch. Tap the button to see the next face.

To add a face, copy one file and give the file and its drawing function new names.
Include the new file in [Faces.h](../Faces.h). Add the new entry at the end of the list.
This keeps the saved numbers for the other faces. CUSTOM must stay at number 11. The list can hold 24 faces.
Add its name, themes, and options to `web/index.html`.
After each change to a face, run `python3 tools/pack_faces.py` and then `python3 tools/pack_web.py`.
The phone then shows the same picture as the clock.

`NixieGlow.h` holds the glow of each Nixie numeral. To change it, edit and run `tools/make_nixie.py`.

`GlobeMaps.h` holds the planet maps for ORBITAL. They come from NASA, JPL and USGS pictures.
To change a map, read the notes at the top of `tools/make_globe.py` and run it.

`Type.h` holds large smooth numerals and letters. `Smooth.h` draws them.
To add a size or a letter, read the notes at the top of `tools/make_type.py` and run it.
ARCADE has eight games in `Arcade.h`. Its option number is the game (0 to 8) plus 9 for the old screen.
Game 8 is SHUFFLE, which changes the game every five minutes.
TIME CIRCUITS reads its dates and names from [Circuits.h](../Circuits.h). You can change them in the Hub.

`Artists.h` draws five faces from paintings: LICHTENSTEIN, VAN GOGH, MAGRITTE, MONET and HOKUSAI.
`Art.h` holds the pictures and the painted letters. They come from the files in `tools/art`.
To change them, edit and run `tools/make_art.py`. It needs Pillow and NumPy.
The works of Lichtenstein and Magritte have copyright. The rights stay with their owners.
The paintings of Van Gogh, Monet and Hokusai are in the public domain.
The brush numerals on HOKUSAI come from the Yuji Boku font (SIL Open Font License).
LICHTENSTEIN reads the name in the speech bubble from [Caption.h](../Caption.h). You can change it in the Hub.
It always says the hour from one to twelve. The other four follow the 12-hour or 24-hour setting.
On MONET, the reflection moves. SAVER stops it.

`MetroMap.h` holds the METRO map. To change it, edit and run `tools/make_metro.py`.

In `Faces.h`, each face has a time between pictures in milliseconds. It can also have a theme count and a count of option values.
The clock rests between pictures. If a face often stays still, give it a rest function in `Faces.h`.
The function returns the time in milliseconds until the picture can change. The tests check it.
The sketch sends only the parts of the screen that changed, so small movements can be smooth.

To see a face without the board, run `python3 tools/preview.py orbital --themes`.
The tool saves `build/preview.png`. See the [test instructions](../../tests/README.md).

A face can show the sun and moon. Include `../Sky.h` and read `sky`:
`sky.moonLit` (0 to 1), `sky.waxing`, and `sky.rise` and `sky.set` in minutes after midnight.
Use the sun times only when `sky.located` is true.
`moonDisc()` in `Paint.h` draws a moon with the real phase.

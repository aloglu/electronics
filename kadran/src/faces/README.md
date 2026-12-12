# Clock faces

Each file draws one clock face. For example, `Orbital.h` draws a globe.
The moon moves around the globe once each minute.
The radar targets, train times, and signal traces are for decoration.

Use the parts and tools in the [project guide](../../README.md).
Compile and upload the whole sketch. Tap the button to see the next face.

To add a face, copy one file and give the file and its drawing function new names.
Include the new file in [Faces.h](../Faces.h). Add the new entry at the end of the list.
This keeps the saved numbers for the other faces. The list can hold 16 faces.

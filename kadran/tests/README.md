# Test the clock on Linux

You do not need a board for these tests. Open a terminal in the project folder above this folder.

## USB tool

Use Python 3. Run `python3 tests/test_sync.py`.
The test uses a simulated USB port and fake network details.
It checks the messages for the time, Wi-Fi setup, and removal of the network.
It also checks that the tool stops if the board gives the wrong reply.

## Clock and display

Use Bash and a C++17 compiler that supports checks for undefined behavior.
These checks catch errors such as invalid arithmetic.
Install Adafruit GFX as shown in the [project guide](../README.md).

Run `bash tests/test.sh`. Look for `Clock tests passed.`
The tests check button presses, dates, saved settings, reminders, and retry times.
They also check that the phone has the newest faces. If not, run `python3 tools/pack_faces.py`.
They also draw each face in memory. Check the actual screen and Wi-Fi on the board.

The script looks for the GFX library in `~/Arduino/libraries/Adafruit_GFX_Library`.
If you use another folder, set `GFX_DIR` to the folder that contains `glcdfont.c`.
The script uses `c++` by default. To use Zig instead, run `CXX=zig bash tests/test.sh`.

## See the faces

Run `python3 tools/preview.py` to save all faces as one picture in `build/preview.png`.
Name a face to see only that face. Add `--themes` to see all its themes.
Use `--date`, `--time`, `--twelve` and `--still` to choose what the face shows.
Add `--location 41.01,28.98 --zone '<+03>-3'` to see the sun times.
Run `python3 tools/preview.py --help` for all the options.

The tool uses the same C++ compiler and `GFX_DIR` as the tests.
The picture shows the drawing code only. Colors on the real screen can look different.

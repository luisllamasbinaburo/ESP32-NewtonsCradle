# NewtonsCradle desktop simulator

Build from the root with CMake 3.16 or later and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/scene_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/scene_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the configure command.

The optional directory argument selects the output folder. The simulator writes 160 numbered PPM frames at 50 ms intervals and four named stills. Matching files are overwritten. It applies a scripted tilt, simulates a tap on A at 2.5 seconds and captures the three palettes at 6.5 seconds. The desktop demo is silent.

On Windows, run ./tools/simulator/make_images.ps1 in PowerShell with ImageMagick 7 on PATH to generate the GIF and PNGs in docs/images.

The tests compare fixed steps across two frame intervals, check the action and pause controls, cycle the palettes and verify byte order, partial strips and buffer guards at both resolutions.

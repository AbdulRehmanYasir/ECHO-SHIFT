# ECHO//SHIFT - milestone 1

Open this folder in Visual Studio 2022 (Desktop development with C++, CMake tools), or run:

    cmake -B build
    cmake --build build --config Release
    build\Release\EchoShift.exe

The first configure downloads SFML 3.0.2 (needs Git and internet).

Levels: hold the plate with your Echo. In levels 2-3 also press E on the switch. Level 3 has timed lasers. N = next level.
Tests: ctest --test-dir build -C Release
